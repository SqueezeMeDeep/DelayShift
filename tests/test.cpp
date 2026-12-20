// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/bridge.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
#include <cstdlib>
using namespace ds;
static Bytes read(const std::string &p) {
    std::ifstream f(p, std::ios::binary);
    assert(f);
    return Bytes(std::istreambuf_iterator<char>(f), {});
}
static std::shared_ptr<Clip> tiny = std::make_shared<Clip>(Clip{Frame{{99}, 0, 0, true}});
static Frame frame(int i, int fps = 30, int interval = 30) {
    return {{uint8_t(i % 93)}, i * second / fps, 0, i % interval == 0};
}
static void tests() {
    for (int n : {0, -1, 601}) {
        Engine e(tiny);
        bool rejected = false;
        try {
            e.set(n);
        } catch (...) {
            rejected = true;
        }
        assert(rejected);
    }
    for (int fps : {30, 60})
        for (int n : {1, 7, 600}) {
            Engine e(tiny);
            e.set(n);
            for (int i = 0; i < n * fps + fps; ++i) {
                auto r = e.picture(frame(i, fps, fps));
                assert(r.change);
                if (i < n * fps) {
                    assert(r.frame.bytes[0] == 99);
                    assert(e.mode == Mode::Filling);
                } else {
                    assert(r.frame.at == (i - n * fps) * second / fps);
                    assert(e.mode == Mode::Playing);
                }
            }
            e.live();
            assert(e.picture(frame((n + 1) * fps, fps, fps)).restore);
            assert(e.mode == Mode::Live && e.used == 0);
        }
    Engine a(tiny), b(tiny);
    a.set(2);
    b.set(2);
    for (int i = 0; i < 300; i++) {
        if (i == 75) {
            a.set(4);
            b.set(4);
        }
        if (i == 220) {
            a.set(1);
            b.set(1);
        }
        auto x = a.picture(frame(i)), y = b.picture(frame(i));
        assert(x.frame.at == y.frame.at);
        if (i == 180)
            assert(x.frame.at == 2 * second);
        if (i == 290)
            assert(x.frame.at == frame(260).at);
    }
    Engine smart(tiny);
    smart.set(3);
    for (int i = 0; i < 270; ++i) {
        if (i == 121)
            smart.finish();
        auto r = smart.picture(frame(i));
        if (i == 210)
            assert(r.frame.at == 4 * second);
        if (i < 226)
            assert(smart.mode != Mode::Live);
        if (i >= 240)
            assert(smart.mode == Mode::Live);
    }
    Engine av(tiny);
    av.set(2);
    int j = 0;
    for (int i = 0; i < 360; i++) {
        av.picture(frame(i));
        while (j * 1024 * second / 48000 < (i + 1) * second / 30) {
            Tick t = j * 1024 * second / 48000;
            for (int track : {0, 1}) {
                auto r = av.audio(Frame{{uint8_t(track + 4)}, t}, track);
                if (t < 2 * second)
                    assert(r.frame.bytes.size() == 6);
                else {
                    assert(r.frame.bytes[0] == track + 4);
                    assert(std::abs(t - r.frame.at - 2 * second) < 22000);
                }
            }
            ++j;
        }
    }
    Engine fail(tiny, 250);
    fail.set(10);
    for (int i = 0; i < 100; ++i)
        assert(fail.picture(frame(i)).frame.bytes[0] == 99);
    assert(fail.mode == Mode::Fault);
    fail.live();
    fail.picture(frame(120));
    assert(fail.mode == Mode::Live);
    Engine cancel(tiny);
    cancel.set(600);
    cancel.picture(frame(0));
    cancel.finish();
    assert(cancel.mode == Mode::Returning);
    for (int i = 1; i <= 30; i++)
        cancel.picture(frame(i));
    assert(cancel.mode == Mode::Live && cancel.used == 0);
    Engine armed(tiny);
    armed.set(5);
    armed.finish();
    assert(armed.mode == Mode::Live);
    Engine jump(tiny);
    jump.set(2);
    jump.picture(frame(0));
    jump.picture(frame(1));
    jump.picture(frame(0));
    assert(jump.mode == Mode::Filling);
    jump.finish();
    jump.picture(frame(30));
    assert(jump.mode == Mode::Live);
    std::cout << "PASS: delay bounds, 30/60 fps, 600 seconds, two outputs, resize, smart return, audio, "
                 "memory and clock faults\n";
}
static void run(const char *game, const char *hold, const char *dest) {
    auto g = readClip(read(game));
    auto h = std::make_shared<Clip>(readClip(read(hold)));
    std::ofstream file(dest, std::ios::binary);
    // Run the real callback with the OBS allocation and release routines replaced by test equivalents.
    bmalloc = std::malloc;
    obs_encoder_packet_release = [](Packet *p) { std::free(reinterpret_cast<long *>(p->data) - 1); };
    obs_output_release = [](void *) {};
    Output o(nullptr);
    o.engine = std::make_unique<Engine>(h);
    int n = 0;
    for (auto &f : g) {
        if (n == 30)
            o.engine->set(3);
        if (n == 180)
            o.engine->finish();
        auto b = (long *)bmalloc(f.bytes.size() + sizeof(long));
        *b = 1;
        auto p = reinterpret_cast<uint8_t *>(b + 1);
        memcpy(p, f.bytes.data(), f.bytes.size());
        Packet pkt{p, f.bytes.size(), n, n, 1, 30, 1, f.key, n * second / 30, n * second / 30, 3, 3,
                   0, nullptr};
        Output::packet(nullptr, &pkt, nullptr, &o);
        assert(pkt.dts == n && pkt.pts == n);
        file.write((const char *)pkt.data, pkt.size);
        obs_encoder_packet_release(&pkt);
        ++n;
    }
    assert(n == 360 && o.engine->mode == Mode::Live);
    std::cout << "PASS: 360 frame packet callback with custom hold, end marker and live return\n";
}
int main(int argc, char **argv) {
    tests();
    if (argc == 4)
        run(argv[1], argv[2], argv[3]);
}
