// SPDX-License-Identifier: GPL-2.0-or-later
// Compiled after the mock OBS declarations in group.py.
static Engine &lane(Endpoint &e = A) {
    return *outputs.at(&e)->engine;
}
int tick, audio;
static void start(int length = 120, bool dual = false) {
    resetTest();
    B.active = dual;
    scan();
    tick = audio = 0;
    stamp(A, tick, true);
    stamp(A, audio, false);
    if (dual) {
        stamp(B, tick, true);
        stamp(B, audio, false);
    }
    ++tick;
    ++audio;
    apply(length);
    assert(wanted == length);
}
static Tick frame(int skip = -1, bool stall = false) {
    Tick o = -1;
    if (tick != skip)
        o = stamp(A, tick, true);
    if (B.active && !stall)
        stamp(B, tick, true);
    while (1024 * audio * second / 48000 < (tick + 1) * second / 60) {
        stamp(A, audio, false);
        if (B.active && !stall)
            stamp(B, audio, false);
        audio++;
    }
    if (tick % 3 == 0) {
        scan();
        publish();
    }
    ++tick;
    return o;
}
static void drop(int missing, bool click) {
    start();
    Tick last = -1, clickTime = -1;
    for (; tick <= 260 * 60;) {
        auto now = tick * second / 60;
        auto out = frame(missing);
        if (lane().mode == Mode::Live && clickTime >= 0) {
            assert(now - clickTime >= 120 * second && now - clickTime < 124 * second);
            assert(last >= clickTime && last <= clickTime + 3 * second);
            std::cout << "PASS normal End at " << clickTime / 1e6 << "s, missing frame " << missing
                      << ", back live after " << (now - clickTime) / 1e6 << "s, played through click\n";
            return;
        }
        if (out >= 0)
            last = out;
        if (click && tick == 123 * 60 + 6) {
            clickTime = now;
            assert(lane().canDrain());
            if (missing > 0)
                assert(lane().recovering());
            auto bytes = lane().used;
            apply(-1);
            assert(lane().mode == Mode::Finishing && bytes > 0 && bytes == lane().used);
        }
        if (!click && tick == 130 * 60) {
            assert(lane().mode == Mode::Playing && lane().delay() == 120 * second);
            return;
        }
    }
    assert(false);
}
static void stalled(bool emergency, bool restart) {
    start(5, true);
    while (tick < 10 * 60)
        frame();
    apply(-1);
    auto &peer = *outputs.at(&B);
    peer.lastVideo -= 4000;
    peer.audioSeen[0] -= 4000;
    while (tick < 75 * 60)
        frame(-1, true);
    assert(lane().mode == Mode::Ready && lane(B).mode == Mode::Finishing && finishing);
    publish();
    assert(state.find("\"separate\":1") != string::npos);
    apply(-1);
    assert(lane(B).mode == Mode::Finishing);
    apply(actionFor(emergency ? "/emergency/confirm" : "/finish-ready/confirm"));
    publish();
    while (tick < 80 * 60)
        frame(-1, true);
    assert(lane().mode == Mode::Live && !finishing && !wanted && peer.parked);
    apply(releaseHeld);
    assert(peer.parked);
    if (restart) {
        B.active = false;
        scan();
        B.active = true;
        scan();
        assert(outputs.at(&B)->parked && B.proc);
    }
    B.reconnect = true;
    scan();
    B.reconnect = false;
    scan();
    for (int i = 0; i < 200; ++i) {
        assert(stamp(B, i, true) == -1);
        assert(stamp(B, i, false) == -1);
    }
    publish();
    assert(lane(B).mode == Mode::Ready && state.find("\"canRelease\":1") != string::npos);
    if (restart)
        apply(5);
    else
        apply(actionFor("/release-held/confirm"));
    assert(!outputs.at(&B)->parked);
    while (tick < 90 * 60)
        frame();
    assert(!finishing && wanted == (restart ? 5 : 0));
    for (auto *e : {&A, &B})
        assert(lane(*e).mode == (restart ? Mode::Playing : Mode::Live));
    std::cout << "PASS isolated stalled peer, emergency=" << emergency << " restart=" << restart << "\n";
}
static void hotkey() {
    start(180);
    while (tick <= 190 * 60)
        frame();
    apply(actionFor("/save/30"));
    assert(saved == 180);
    apply(-6);
    apply(actionFor("/delay/30"));
    apply(actionFor("/reduce/120/30"));
    assert(!actionFor("/reduce/600/0") && !actionFor("/reduce/601/5") && !actionFor("/reduce/6/8"));
    while (tick <= 194 * 60)
        frame();
    assert(lane().delay() == 180 * second && wanted == 180 && saved == 180);
    apply(actionFor("/reduce/180/30"));
    while (tick <= 198 * 60)
        frame();
    assert(lane().delay() == 30 * second && wanted == 30 && saved == 30);
    std::cout << "PASS active autosave, hotkey, stale confirmations and confirmed 180 to 30\n";
}
static void missingAudio(int absent) {
    resetTest();
    B.active = false;
    obs_output_get_audio_encoder = [](void *, size_t i) -> void * {
        return i < 2 ? static_cast<void *>(&A.proc) : nullptr;
    };
    scan();
    auto audioPacket = [&](int n) {
        Packet f{};
        f.data = Output::allocate(6);
        f.size = 6;
        f.track = n;
        const uint8_t silent[] = {0x21, 0x10, 0x04, 0x60, 0x8c, 0x1c};
        memcpy(f.data, silent, 6);
        A.proc(&A, &f, nullptr, A.user);
        obs_encoder_packet_release(&f);
    };
    stamp(A, 0, true);
    audioPacket(1 - absent);
    apply(5);
    publish();
    assert(!wanted &&
           state.find(absent ? "Waiting for audio track 2" : "Waiting for primary audio") != string::npos);
    audioPacket(absent);
    apply(5);
    publish();
    assert(wanted == 5);
    outputs.at(&A)->audioSeen[absent] -= 4000;
    audioPacket(1 - absent);
    publish();
    assert(state.find(absent ? "Stale audio track 2" : "Stale primary audio") != string::npos);
    assert(state.find("\"warning\":1") != string::npos);
    audioPacket(absent);
    publish();
    assert(state.find("\"warning\":0") != string::npos);
    std::cout << "PASS missing, silent and stale AAC track " << absent + 1 << "\n";
}
static void blocked(bool reconnect) {
    start(5);
    while (tick <= 10 * 60)
        frame();
    B.active = true;
    obs_encoder_get_width = [](void *v) -> uint32_t { return v == &B ? 1600 : 1920; };
    obs_encoder_get_height = [](void *v) -> uint32_t { return v == &B ? 900 : 1080; };
    scan();
    publish();
    assert(state.find("\"unprotected\":1") != string::npos);
    assert(!B.proc);
    obs_encoder_get_height = [](void *) -> uint32_t { return 1080; };
    obs_output_get_video_encoder2 = [](void *o, size_t i) -> void * {
        return i ? nullptr : (o == &A ? (void *)&A : (void *)&B.proc);
    };
    obs_encoder_get_width = [](void *) -> uint32_t { return 1920; };
    if (reconnect)
        B.reconnect = true;
    scan();
    B.reconnect = false;
    scan();
    int live = 0;
    for (int i = 0; i < 600; ++i) {
        if (i % 3 == 0)
            scan();
        auto expected = (tick * second / 60 - 5 * second);
        assert(stamp(A, tick, true) == expected);
        assert(B.proc);
        auto received = stamp(B, i, true);
        if (received >= 0) {
            assert((i * second / 60 - received) >= 5 * second);
            if (received == i * second / 60)
                ++live;
        }
        stamp(B, i, false);
        ++tick;
    }
    std::cout << "B after reconnect now 1080p, callback=" << bool(B.proc) << " live frames=" << live
              << "/600\n";
    assert(B.proc && !live && lane(B).mode == Mode::Playing);
    publish();
    assert(state.find("\"unprotected\":1") == string::npos);
    B.active = false;
    scan();
    B.active = true;
    scan();
    assert(B.proc && outputs.at(&B)->format == "1920x1080-60");
    std::cout << "Control, removed then added back. Attached=" << bool(B.proc) << "\n";
}
int main() {
    drop(-1, true);
    drop(185, true);
    drop(185, false);
    stalled(false, false);
    stalled(false, true);
    stalled(true, false);
    hotkey();
    missingAudio(0);
    missingAudio(1);
    blocked(true);
    blocked(false);
    outputs.clear();
}
