// SPDX-License-Identifier: GPL-2.0-or-later
#include "video.hpp"
#define API extern "C" __declspec(dllexport)
static std::map<void *, std::unique_ptr<Output>> outputs;
// The output owns the callback and OBS reference. Each encoder owns its
// complete queue, source headers, fallback slate and health information.
static std::vector<std::pair<void *, Output *>> tracks() {
    std::vector<std::pair<void *, Output *>> v;
    for (auto &[p, o] : outputs)
        for (auto *t : o->renditions())
            v.emplace_back(p, t);
    return v;
}
static UINT_PTR timer = 0;
static size_t keys[2]{};
static int wanted = 0, saved = 60;
static bool finishing = false, busy = false;
static bool collect(void *data, void *p) {
    if ((obs_output_get_flags(p) & 8) && obs_output_active(p)) {
        auto ref = obs_output_get_ref(p);
        if (ref)
            static_cast<std::vector<void *> *>(data)->push_back(ref);
    }
    return true;
}
static void scan() {
    std::vector<void *> list;
    obs_enum_outputs(collect, &list);
    for (auto it = outputs.begin(); it != outputs.end();) {
        if (std::find(list.begin(), list.end(), it->first) == list.end()) {
            if (wanted)
                message = "Output stopped. Check the remaining destinations.";
            it = outputs.erase(it);
        } else
            ++it;
    }
    for (auto p : list) {
        auto it = outputs.find(p);
        // OBS can recreate the encoders while keeping the same output object.
        // Drop only that callback and re-inspect metadata before re-arming it.
        if (it != outputs.end() && it->second->attached && !obs_output_reconnecting(p)) {
            bool replace = false;
            {
                for (auto *lane : it->second->renditions()) {
                    auto *encoder = obs_output_get_video_encoder2(p, lane->index);
                    if (encoder && lane->videoEncoder != encoder)
                        replace = true;
                }
            }
            if (replace) {
                outputs.erase(it);
                it = outputs.end();
                if (wanted)
                    message = "Rebuilding delay after an encoder change.";
            }
        }
        if (it != outputs.end() && (it->second->problem.empty() || it->second->problem == "Group blocked" ||
                                    it->second->problem.rfind("Missing ", 0) == 0)) {
            auto &old = *it->second;
            bool disconnected = obs_output_reconnecting(p);
            if (old.attached && (disconnected || old.reconnectSeen)) {
                if (disconnected != old.reconnectSeen) {
                    old.reconnectSeen = disconnected;
                    for (auto *lane : old.renditions()) {
                        std::lock_guard<std::mutex> guard(lane->lock);
                        lane->after = -1;
                        lane->lastDts = -1;
                        if (lane->engine)
                            lane->engine->interrupt();
                        lane->lastAudio = lane->lastVideo = 0;
                    }
                    if (wanted)
                        message = disconnected
                                      ? "Connection lost. Keep your scene safe."
                                      : "Connection restored. Check each destination before resuming play.";
                }
            }
            obs_output_release(p);
            continue;
        }
        auto o = std::make_unique<Output>(p);
        if (auto name = obs_output_get_name(p)) {
            for (; *name && o->name.size() < 48; ++name) {
                if (*name >= 32 && *name < 127 && *name != 34 && *name != 92)
                    o->name += *name;
            }
        }
        if (preparing())
            o->problem = "Waiting for video";
        else if (obs_output_reconnecting(p))
            o->problem = "Reconnecting";
        else
            o->inspect();
        if (o->problem.empty()) {
            auto group = o->renditions();
            try {
                for (auto *t : group) {
                    if (!t->problem.empty())
                        continue;
                    const auto key = t->mediaKey();
                    t->fallback = custom() && !selected.reels.count(key);
                    auto clip = getClip(key);
                    if (!clip) {
                        t->problem = "Missing " + t->format + (t->hevc ? " HEVC" : " AVC");
                        continue;
                    }
                    t->engine = std::make_unique<Engine>(clip, 1024ull << 20);
                    t->protect(clip->front());
                    t->engine->useClock(defaults.at(key).countdown);
                    if (custom() && !t->fallback)
                        t->engine->useReel(selected.reels.at(key), selected.overlay);
                    if (t->fallback)
                        message = "Clip format unavailable. Using the countdown on unmatched outputs.";
                }
                // Audio and all qualities on the same RTMP output must agree.
                if (std::any_of(group.begin(), group.end(), [](auto *t) { return t->fallback; })) {
                    for (auto *t : group)
                        if (t->engine) {
                            t->fallback = true;
                            t->engine->useReel(nullptr);
                        }
                }
                // Refuse the complete output when any rendition is missing.
                for (auto *t : group)
                    if (!t->engine && o->problem.empty())
                        o->problem = t->problem.rfind("Waiting", 0) == 0
                                         ? "Waiting for track headers"
                                         : "Missing support on track " + std::to_string(t->index + 1);
                if (o->problem.empty()) {
                    for (auto *t : group) {
                        t->late = wanted > 0;
                        if (wanted) {
                            t->engine->set(wanted);
                            if (finishing)
                                t->engine->finish(true, true);
                        }
                    }
                    obs_output_add_packet_callback(p, Output::packet, o.get());
                    o->attached = true;
                    if (wanted)
                        message = "New output detected. Its first frames may have been live.";
                }
            } catch (...) {
                o->problem = "Cannot load hold video";
            }
            if (!o->attached)
                for (auto *t : group) {
                    t->engine.reset();
                    if (t->problem.empty())
                        t->problem = "Group blocked";
                }
        }
        outputs[p] = std::move(o);
    }
    if (outputs.empty() && wanted && !finishing)
        message = "Outputs stopped. Delay still armed. Press End Delay before restarting.";
}
#include "operations.hpp"
static void apply(int cmd) {
    if (!cmd)
        return;
    if (cmd <= -2001 && cmd >= -2600) {
        if (outputs.empty() && !wanted && !preparing())
            startDemo(-cmd - 2000);
        return;
    }
    if (demo && (cmd == -1 || cmd == -2)) {
        demo.reset();
        message = "Offline test stopped.";
        return;
    }
    if (cmd == -6)
        cmd = saved;
    if (cmd > 1000 && cmd <= 1600) {
        saved = cmd - 1000;
        std::ofstream(local / "seconds") << saved;
        return;
    }
    if (cmd == -7) {
        if (preparing() && !loading)
            cancelled = true;
        return;
    }
    if (cmd == -2 && wanted) {
        for (auto [p, o] : tracks()) {
            std::lock_guard<std::mutex> guard(o->lock);
            if (o->engine)
                o->engine->finish(false, true);
        }
        finishing = true;
        message = "Emergency return requested. Queued footage skipped.";
        return;
    }
    if (cmd <= -3) {
        if (!outputs.empty() || wanted || preparing()) {
            message = "Stop all streams before changing video.";
            return;
        }
        if (cmd == -8)
            previewVideo();
        else if (cmd <= -10000)
            prepareVideo(unpackImport(-cmd));
        else if (cmd == -4)
            resetMedia();
        else if (cmd <= -101)
            choose(cmd <= -300 ? -cmd - 300 : -cmd - 100, cmd <= -300);
        return;
    }
    if (cmd > 0) {
        if (cmd > 600 || preparing() || finishing) {
            message = "Wait for the current operation.";
            return;
        }
        if (outputs.empty()) {
            message = "Start streaming in OBS and wait for the output to appear.";
            return;
        }
        for (auto [p, o] : tracks())
            if (obs_output_reconnecting(p)) {
                message = "Wait for all outputs to reconnect.";
                return;
            }
    } else if (cmd != -1 || !wanted)
        return;

    // A repeated normal End never discards a healthy queue. Only the
    // separately confirmed emergency command is allowed to force a skip.
    if (cmd == -1 && finishing)
        return;
    {
        // Lock in map order. No OBS, filesystem or network calls under these locks.
        std::vector<std::unique_lock<std::mutex>> locks;
        for (auto [p, o] : tracks())
            locks.emplace_back(o->lock);
        size_t active = 0;
        for (auto [p, o] : tracks()) {
            auto e = o->engine.get();
            if (cmd > 0) {
                if (!e || o->unexpected || !o->fresh() || e->mode == Mode::Fault ||
                    e->mode == Mode::Returning || e->mode == Mode::Ready || e->mode == Mode::Finishing) {
                    message = "Delay unchanged. Wait for healthy audio and video on every output.";
                    return;
                }
                if (cmd > wanted && o->bps && (o->bps + 18000) * cmd > (990ull << 20)) {
                    message = "Estimated queue exceeds 1 GiB per feed. Try a shorter delay or lower bitrate.";
                    return;
                }
            }
            if (e && e->mode != Mode::Live) {
                ++active;
            }
        }
        if (cmd > 0 && !wanted) {
            for (auto &[p, group] : outputs)
                if (group->multitrack) {
                    Tick limit = -1;
                    for (auto *t : group->renditions())
                        limit = std::max(limit, t->lastDts);
                    for (auto *t : group->renditions())
                        t->after = limit + 100000;
                }
        }
        if (cmd > 0) {
            saved = wanted = cmd;
        } else
            finishing = true;
        for (auto [p, o] : tracks()) {
            if (!o->engine)
                continue;
            if (cmd > 0)
                o->engine->set(cmd);
            else
                o->engine->finish(active > 1, !o->engine->canDrain());
        }
    }
    message.clear();
    if (cmd > 0)
        std::ofstream(local / "seconds") << saved;
}
static void coordinate() {
    if (!finishing)
        return;
    std::vector<std::unique_lock<std::mutex>> locks;
    for (auto [p, o] : tracks())
        locks.emplace_back(o->lock);
    for (auto [p, o] : tracks()) {
        if (!o->engine)
            continue;
        auto m = o->engine->mode;
        if (m == Mode::Finishing || m == Mode::Fault || m == Mode::Filling || m == Mode::Playing ||
            m == Mode::Armed)
            return;
    }
    for (auto &[p, group] : outputs)
        if (group->multitrack && group->engine && group->engine->mode == Mode::Ready) {
            Tick limit = -1;
            for (auto *t : group->renditions())
                limit = std::max(limit, t->lastDts);
            for (auto *t : group->renditions())
                t->after = limit + 100000;
        }
    for (auto [p, o] : tracks())
        if (o->engine)
            o->engine->release();
}
static void publish() {
    coordinate();
    advanceDemo();
    std::ostringstream out;
    out << "{\"outputs\":[";
    bool first = true, allLive = true, late = false;
    Tick youngest = 601 * second, oldest = 0;
    for (auto [p, o] : tracks()) {
        bool reconnect = obs_output_reconnecting(p);
        std::lock_guard<std::mutex> l(o->lock);
        if (!first)
            out << ",";
        first = false;
        auto e = o->engine.get();
        bool fresh = o->fresh();
        bool warn = !e || o->unexpected || !fresh || reconnect || (e && e->mode == Mode::Fault);
        const char *status = o->unexpected            ? "Track changed"
                             : reconnect              ? "Reconnecting"
                             : !e                     ? o->problem.c_str()
                             : e->mode == Mode::Fault ? "Hold only"
                             : !fresh ? (!o->lastVideo || !o->lastAudio ? "Waiting for A/V" : "Stale A/V")
                             : e->pending() ? "Changing delay"
                                            : label(e->mode);
        if (e && e->mode != Mode::Live)
            allLive = false;
        if (e && e->mode == Mode::Playing) {
            youngest = std::min(youngest, e->delay());
            oldest = std::max(oldest, e->delay());
        }
        late |= o->late;
        out << "{\"name\":\"" << o->name << "\",\"codec\":\"" << (o->hevc ? "HEVC" : "H.264")
            << "\",\"index\":" << o->index << ",\"multi\":" << o->multitrack << ",\"format\":\"" << o->format
            << "\",\"status\":\"" << status << "\",\"warning\":" << warn << ",\"fallback\":"
            << (o->fallback || (e && e->hasReel() && selected.overlay &&
                                (wanted ? !e->usingOverlay() : saved != selected.overlay)))
            << ",\"drain\":" << (e && e->canDrain()) << ",\"clock\":" << (e && e->hasClock())
            << ",\"ms\":" << (e ? e->delay() / 1000 : 0)
            << ",\"left\":" << (e ? (e->remaining() + 999999) / second : 0)
            << ",\"mb\":" << (e ? e->used / 1048576 : 0) << "}";
    }
    if (finishing && allLive) {
        wanted = 0;
        finishing = false;
        message = outputs.empty() ? "Delay cleared." : "Back live.";
        for (auto [p, o] : tracks())
            o->late = false;
    }
    out << "],\"seconds\":" << saved << ",\"target\":" << wanted << ",\"finishing\":" << finishing
        << ",\"late\":" << (wanted && late) << ",\"spread\":" << (std::max<Tick>(0, oldest - youngest) / 1000)
        << ",\"message\":\"" << jsonText(message) << "\"";
    mediaStatus(out);
    extraStatus(out);
    out << "}";
    std::lock_guard<std::mutex> lock(accessLock);
    state = out.str();
}
static void CALLBACK tick(HWND, UINT, UINT_PTR id, DWORD) {
    if (busy || !timer || id != timer)
        return;
    busy = true;
    try {
        static int64_t nextScan = 0, nextUI = 0;
        auto now = Output::millis();
        if (now >= nextScan || request.load()) {
            scan();
            nextScan = now + (wanted ? 50 : 250);
        }
        if (now >= nextUI) {
            checkPrep(!outputs.empty());
            nextUI = now + 250;
        }
        apply(saveSeconds.exchange(0));
        apply(request.exchange(0));
        publish();
    } catch (...) {
        message = "Operation failed. Check files and available memory.";
        try {
            publish();
        } catch (...) {
        }
    }
    busy = false;
}
static void hot(void *id, size_t, void *, bool pressed) {
    if (pressed) {
        int code = int(reinterpret_cast<intptr_t>(id));
        int idle = 0;
        if (code == -1)
            request = -1;
        else
            request.compare_exchange_strong(idle, code);
    }
}
static void stop() {
    if (timer) {
        KillTimer(nullptr, timer);
        timer = 0;
    }
    stopPrep();
    outputs.clear();
    selected = {};
    defaults.clear();
    if (running.exchange(false)) {
        closesocket(listener);
        if (web.joinable())
            web.join();
        WSACleanup();
    }

    for (auto &k : keys)
        if (k != SIZE_MAX) {
            obs_hotkey_unregister(k);
            k = SIZE_MAX;
        }
}
// OBS 33.0.3 frontend/api/obs-frontend-api.h (zero-based).
enum FrontEvent { Exiting = 17 };
static void event(int e, void *) {
    if (e == Exiting)
        stop();
}
API void obs_module_set_pointer(void *) {}
// The OBS loader compares major and minor, ignoring patch versions.
API uint32_t obs_module_ver() {
    return (33u << 24) | 3u;
}
API const char *obs_module_name() {
    return "DelayShift";
}
API const char *obs_module_description() {
    return "DelayShift 0.7.0 for OBS 33. Add or end stream delay while live.";
}
API const char *obs_module_author() {
    return "DelayShift";
}
using LogFunction = void (*)(int, const char *, ...);
static LogFunction obsLog = nullptr;
static bool failed(const char *step, const char *detail = "") {
    if (obsLog)
        obsLog(100, "[DelayShift] 0.7.0 could not start. %s %s", step, detail);
    return false;
}
API bool obs_module_load() {
    auto core = GetModuleHandleW(L"obs.dll"), front = GetModuleHandleW(L"obs-frontend-api.dll");
    if (!core)
        return false;
    obsLog = reinterpret_cast<LogFunction>(GetProcAddress(core, "blog"));
    if (!front)
        return failed("OBS frontend API is unavailable.");
#define CORE(r, n, a)                                                                                        \
    n = reinterpret_cast<decltype(n)>(GetProcAddress(core, #n));                                             \
    if (!n)                                                                                                  \
        return failed("Missing OBS function", #n);
#define UI(r, n, a)                                                                                          \
    n = reinterpret_cast<decltype(n)>(GetProcAddress(front, #n));                                            \
    if (!n)                                                                                                  \
        return failed("Missing frontend function", #n);
    OBS_SYMBOLS(CORE)
    FRONT_SYMBOLS(UI)
    const auto version = obs_get_version();
    if (obsLog)
        obsLog(300, "[DelayShift] 0.7.0 starting on OBS %u.%u.%u", version >> 24, (version >> 16) & 255,
               version & 65535);
    if ((version >> 16) != (33u << 8))
        return failed("This build targets OBS Studio 33.0.x.");
    for (auto &k : keys)
        k = SIZE_MAX;
    const char *stage = "Finding plugin folder";
    try {
        HMODULE self{};
        wchar_t buf[32768]{};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&obs_module_load), &self) ||
            !GetModuleFileNameW(self, buf, 32768))
            return failed(stage);
        const auto parent = fs::path(buf).parent_path();
        home = parent / "data";
        if (!fs::exists(home / "dock.html") &&
            fs::exists(parent.parent_path().parent_path() / "data" / "dock.html"))
            home = parent.parent_path().parent_path() / "data";
        stage = "Opening local settings";
        auto chars = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, 32768);
        if (!chars || chars >= 32768)
            return failed("LOCALAPPDATA unavailable.");
        local = fs::path(buf) / "DelayShift" / "Public";
        fs::create_directories(local);

        int v = atoi(readfile(local / "seconds", 4).c_str());
        if (v >= 1 && v <= 600)
            saved = v;
        stage = "Loading media";
        loadSelection();
        stage = "Creating timer";
        timer = SetTimer(nullptr, 0, 50, tick);
        if (!timer) {
            stop();
            return failed(stage);
        }
        stage = "Starting local controls";
        if (!startWeb() && obsLog)
            obsLog(200, "[DelayShift] Controls unavailable. Check dock.html and port 17843.");
        stage = "Registering controls";
        keys[0] = obs_hotkey_register_frontend("DelayShift.Enable", "DelayShift: Start Delay", hot,
                                               (void *)(intptr_t)-6);
        keys[1] = obs_hotkey_register_frontend("DelayShift.Finish", "DelayShift: End Delay", hot,
                                               (void *)(intptr_t)-1);
        obs_frontend_add_tools_menu_item("DelayShift - Open controls", openPanel, nullptr);
        obs_frontend_add_tools_menu_item("DelayShift - Copy dock URL", openPanel, (void *)1);
        obs_frontend_add_event_callback(event, nullptr);
        if (obsLog)
            obsLog(300, "[DelayShift] Tools menu registration complete. Local controls %s.",
                   running.load() ? "ready" : "unavailable");
        return true;
    } catch (...) {
        stop();
        return failed(stage);
    }
}
API void obs_module_unload() {
    if (timer) {
        obs_frontend_remove_event_callback(event, nullptr);
        stop();
    }
}
