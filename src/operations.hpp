// SPDX-License-Identifier: GPL-2.0-or-later
// Included after OBS discovery. The demo owns no OBS references or callbacks.
struct Demo {
    Engine engine;
    int64_t start;
    int frames = 0;
    int seconds;
    explicit Demo(int requested)
        : engine(std::make_shared<Clip>(Clip{Frame{{1}, 0, 0, true}})), start(Output::millis()),
          seconds(requested) {
        engine.set(requested);
    }
};
static std::unique_ptr<Demo> demo;
static void startDemo(int requested) {
    demo = std::make_unique<Demo>(requested);
    message.clear();
}
static void advanceDemo() {
    if (!demo)
        return;
    if (!outputs.empty() || preparing() || wanted) {
        demo.reset();
        message = "Offline test stopped.";
        return;
    }
    auto &sim = *demo;
    auto elapsed = (Output::millis() - sim.start) * 30 / 1000;
    // At most one second of work per UI tick, even after sleep.
    auto stop = std::min<int64_t>(elapsed, sim.frames + 29);
    while (sim.frames <= stop) {
        auto i = sim.frames++;
        if (i == (sim.seconds + 4) * 30)
            sim.engine.finish();
        auto r = sim.engine.picture(Frame{{2}, i * second / 30, 0, i % 30 == 0});
        if (i >= sim.seconds * 30 && i < (sim.seconds + 4) * 30 &&
            (!r.change || r.frame.at != (i - sim.seconds * 30) * second / 30)) {
            demo.reset();
            message = "Offline test failed. Check the delay engine.";
            return;
        }
        if (sim.engine.mode == Mode::Live) {
            demo.reset();
            message = "Offline test passed. Delay and live return verified on the test clock.";
            return;
        }
    }
}
static int detectFormat() {
    VideoInfo info{};
    if (!obs_get_video_info(&info) || !info.den)
        return 0;
    const double fps = double(info.num) / info.den;
    int base = 0;
    for (int i = 0; i < int(std::size(formats)); ++i) {
        auto f = formats[i];
        if (!f.hevc && unsigned(f.width) == info.outputWidth && unsigned(f.height) == info.outputHeight &&
            std::abs(fps - f.fps) <= .1)
            base = i + 1;
    }
    static int lastBase = -1, observed = 0;
    if (base != lastBase) {
        observed = 0;
        lastBase = base;
    }
    if (outputs.size() == 1) {
        auto &o = *outputs.begin()->second;
        if (o.engine) {
            if (o.multitrack)
                observed = o.hevc ? 102 : 101;
            else
                for (int i = 0; i < int(std::size(formats)); ++i)
                    if (formats[i].key() == o.mediaKey())
                        observed = i + 1;
        }
    }
    return observed ? observed : base;
}
static void extraStatus(std::ostringstream &out) {
    out << ",\"detected\":" << detectFormat() << ",\"demo\":" << bool(demo);
    if (demo) {
        auto &sim = *demo;
        out << ",\"demoState\":\"" << label(sim.engine.mode) << "\",\"demoSeconds\":" << sim.seconds
            << ",\"demoTime\":" << (sim.frames - 1) / 30
            << ",\"demoLeft\":" << (sim.engine.remaining() + second - 1) / second;
    }
}
