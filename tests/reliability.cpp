// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/engine.hpp"
#include <cassert>
#include <iostream>
using namespace ds;
static auto hold = std::make_shared<Clip>(Clip{Frame{{0xAC}, -1, 0, true}});
static Frame video(int i) {
    return Frame{{0xAA}, i * second / 60, 0, i % 120 == 0};
}
int main() {
    for (int stride : {1, 2, 60}) {
        Engine q(hold);
        q.set(30);
        int j = 0;
        for (int i = 0; i <= 94 * 60; ++i) {
            if (i >= 30 * 60 || i % stride == 0) {
                auto r = q.picture(video(i));
                assert(r.change);
                if (r.frame.bytes[0] == 0xAA)
                    assert(video(i).at - r.frame.at >= 30 * second);
            }
            while (j * 1024 * second / 48000 < video(i + 1).at) {
                Tick at = j++ * 1024 * second / 48000;
                for (int track = 0; track < 6; ++track) {
                    auto a = q.audio(Frame{{0xAB}, at}, track);
                    assert(a.change);
                    if (a.frame.bytes[0] == 0xAB)
                        assert(at - a.frame.at >= 30 * second);
                }
            }
        }
        assert(q.mode == Mode::Playing && q.delay() == 30 * second);
    }
    for (int click : {390, 480}) {
        Engine q(hold);
        q.set(5);
        int back = -1;
        for (int i = 0; i < 1600; ++i) {
            if (i == 375)
                q.set(10);
            if (i == click)
                q.finish();
            auto r = q.picture(video(i));
            if (i >= click && back < 0) {
                assert(r.frame.bytes[0] != 0xAC);
                if (q.mode == Mode::Live)
                    back = i;
                else
                    assert(video(i).at - r.frame.at >= 5 * second);
            }
        }
        assert(back >= click + 300 && back <= click + 600);
    }
    Engine q(hold);
    q.set(5);
    for (int i = 1; i < 120; i++) {
        assert(q.picture(video(i)).frame.bytes[0] == 0xAC);
        auto a = q.audio(Frame{{0xAB}, video(i).at}, 0);
        assert(a.change && a.frame.bytes[0] != 0xAB);
    }
    assert(q.picture(video(120)).frame.bytes[0] == 0xAC);
    std::cout << "PASS 30-second minimum with missing frames, 6 AAC tracks, early hold, End during a pending "
                 "and active increase\n";
}
