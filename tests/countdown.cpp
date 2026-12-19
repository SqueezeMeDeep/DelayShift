// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/engine.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ds;
static Frame input(int i, int fps) {
    return Frame{{0xaa}, i * second / fps, 0, i % fps == 0};
}
auto fallback = std::make_shared<Clip>(Clip{Frame{{0xbb}, 0, 0, true}});
static auto sample(int fps) {
    Clip c;
    for (int i = 0; i < 600 * fps; i++)
        c.push_back(Frame{{uint8_t(i & 255)}, i, 0, i % fps == 0});
    return std::make_shared<Countdown>(std::move(c), fps);
}
static void timecheck(int fps, int sec, const std::shared_ptr<Countdown> &timer) {
    Engine e(fallback);
    e.useClock(timer);
    e.set(sec);
    for (int i = 0; i < sec * fps; i++) {
        Result r = e.picture(input(i, fps));
        assert(r.change && r.frame.at == (600 - sec) * fps + i);
        assert(r.frame.key == (i % fps == 0));
    }
    auto r = e.picture(input(sec * fps, fps));
    assert(r.change && r.frame.at == 0 && r.restore && e.mode == Mode::Playing);
}
int main(int argc, char **argv) {
    for (int fps : {30, 60}) {
        auto clk = sample(fps);
        for (int n : {1, 5, 12, 30, 59, 60, 61, 90, 180, 192, 600})
            timecheck(fps, n, clk);
        Engine e(fallback);
        e.useClock(clk);
        e.set(30);
        for (int i = 0; i < 31 * fps; i++)
            e.picture(input(i, fps));
        e.set(45);
        for (int i = 31 * fps; i < 46 * fps; i++) {
            auto p = e.picture(input(i, fps));
            assert(p.frame.at == (600 - 15) * fps + (i - 31 * fps));
        }
        assert(e.picture(input(46 * fps, fps)).restore);
        Engine b(fallback);
        b.useClock(clk);
        b.set(600);
        for (int i = 0; i < fps * 3; i++)
            b.picture(input(i, fps));
        b.set(10);
        auto r = b.picture(input(fps * 3, fps));
        assert(r.frame.at == (600 - 7) * fps && r.frame.key);
        b.set(20);
        r = b.picture(input(fps * 3 + 1, fps));
        assert(r.frame.at == (600 - 17) * fps && r.frame.key);
        b.fault();
        assert(b.picture(input(4 * fps, fps)).frame.bytes[0] == 0xbb);
        Engine x(fallback);
        x.useClock(clk);
        x.set(2);
        for (int i = 0; i < fps * 2; i++) {
            Frame f = input(i, fps);
            f.at = f.at * 1001 / 1000;
            auto q = x.picture(f);
            assert(q.frame.at == (600 - 2) * fps + i);
        }
        assert(x.picture(input(fps * 2, fps)).restore);
        auto bad = clk->track;
        bad[fps].key = false;
        bool rejected = false;
        try {
            Countdown broken(std::move(bad), fps);
        } catch (...) {
            rejected = true;
        }
        assert(rejected);
    }
    std::cout << "PASS: 30/60 fps, 1..600 s, 30-to-45 adds 15, mid-fill edits, fractional cadence, fallback, "
                 "invalid keyframes, resume\n";
    if (argc == 4) {
        std::ifstream data(argv[1], std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(data)), {});
        auto clk = std::make_shared<Countdown>(readClip(bytes), 60);
        int sec = atoi(argv[2]);
        Engine x(fallback);
        x.useClock(clk);
        x.set(sec);
        std::ofstream out(argv[3], std::ios::binary);
        for (int i = 0; i < sec * 60; ++i) {
            auto f = x.picture(input(i, 60)).frame;
            assert(f.key == (i % 60 == 0));
            out.write((const char *)f.bytes.data(), f.bytes.size());
        }
        assert(x.picture(input(sec * 60, 60)).restore);
        std::cout << "PASS: native track, " << sec << " s\n";
    }
}
