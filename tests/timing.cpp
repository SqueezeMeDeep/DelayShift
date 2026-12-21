// SPDX-License-Identifier: GPL-2.0-or-later
#include "engine.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
using namespace ds;
std::shared_ptr<Clip> slate = std::make_shared<Clip>(Clip{Frame{{0xff}, -1, 0, true}});
void clips(int start, int rounding) {
    Engine e(slate);
    auto a = std::make_shared<Audio>();
    for (int i = 0; i < 500; i++)
        a->push_back(Bytes{uint8_t(i % 256), uint8_t(i / 256)});
    Clip reel;
    for (int i = 0; i < 600; i++)
        reel.push_back(Frame{{0xcc}, 0, 0, i % 60 == 0});
    e.useReel(std::make_shared<Reel>(std::move(reel), a, 60));
    e.set(10);
    int shown = 0, last = -1, dupes = 0, skips = 0;
    std::cout << "Clip started at " << start << "s rounding " << rounding << " first 12 packet IDs:";
    for (int i = start * 60, j = (start * 48000 + 1023) / 1024; i < (start + 10) * 60 && shown < 375; i++) {
        auto v = e.picture(Frame{{9}, i * second / 60, 0, i % 120 == 0});
        assert(v.frame.bytes[0] == 0xcc);
        while ((j * 1024 * second + rounding) / 48000 < (i + 1) * second / 60 && shown < 375) {
            auto t = (j++ * 1024 * second + rounding) / 48000;
            auto r = e.audio(Frame{{0xdd}, t}, 0);
            assert(r.frame.bytes.size() == 2);
            int id = r.frame.bytes[0] + 256 * r.frame.bytes[1];
            if (shown < 12)
                std::cout << " " << id;
            if (id == last)
                dupes++;
            else if (id > last + 1)
                skips += id - last - 1;
            last = id;
            shown++;
        }
    }
    assert(!dupes && !skips);
    std::cout << " | " << shown << " packets sent, " << dupes << " adjacent duplicates and " << skips
              << " skipped IDs\n";
}
// Drop each possible non-keyframe during the original fill. Request End
// at the first, middle and final frame of the later recovery.
void missing(int fps, int seconds, bool fractional) {
    auto at = [&](int i) { return (i * second * (fractional ? 1001 : 1000)) / (fps * 1000); };
    for (int slot = 1; slot < fps * 2; ++slot) {
        int begin = -1, end = -1;
        for (int trial = 0; trial < 4; trial++) {
            Engine e(slate);
            e.set(seconds);
            const int omit = fps * 2 + slot;
            const int click = trial == 0 ? -1 : trial == 1 ? begin : trial == 2 ? (begin + end) / 2 : end;
            Tick last = -1;
            bool complete = false;
            for (int i = 0; i < (2 * seconds + 13) * fps; ++i) {
                if (i == omit)
                    continue;
                auto r = e.picture(Frame{{0xaa}, at(i), 0, i % (fps * 2) == 0});
                if (e.mode == Mode::Live) {
                    assert(trial && last >= at(click) && at(i) - at(click) >= seconds * second);
                    complete = true;
                    break;
                }
                if (r.frame.bytes[0] == 0xaa) {
                    last = r.frame.at;
                    assert(at(i) - last >= seconds * second);
                }
                if (e.recovering()) {
                    assert(e.canDrain());
                    if (!trial) {
                        if (begin < 0)
                            begin = i;
                        end = i;
                    }
                } else if (!trial && begin >= 0) {
                    assert(e.mode == Mode::Playing);
                    complete = true;
                    break;
                }
                if (i == click) {
                    assert(e.recovering() && e.canDrain());
                    e.finish(false, !e.canDrain());
                    assert(e.mode == Mode::Finishing);
                }
            }
            assert(complete);
        }
    }
    std::cout << "PASS " << (fps * 2 - 1) * 3 << " End clicks during recovery, fps=" << fps
              << " fractional=" << fractional << " delay=" << seconds << "s\n";
}
int realAudio();
int main() {
    realAudio();
    for (int t : {0, 2, 4, 6, 8})
        clips(t, 0);
    clips(8, 24000);
    for (int fps : {30, 60})
        for (int delay : {30, 120, 180})
            for (bool frac : {false, true})
                missing(fps, delay, frac);
}

// Verify the released reel lookup on real prepared AAC, one outgoing packet per 1024 samples.
#include "media.hpp"
#include <cassert>
#include <iostream>
#include <set>
using namespace ds;
int realAudio() {
    auto data = mediaBytes("tone.aac", 32u << 20);
    auto a = std::make_shared<Audio>(readAudio(data));
    assert(a->size() >= 470);
    std::set<Bytes> ids(a->begin(), a->begin() + 375);
    assert(ids.size() == 375);
    for (int start : {2, 8}) {
        auto standby = std::make_shared<Clip>(Clip{Frame{{0xff}, -1, 0, true}});
        Engine e(standby);
        Clip reel;
        for (int i = 0; i < 600; i++)
            reel.push_back(Frame{{0xcc}, 0, 0, i % 60 == 0});
        e.useReel(std::make_shared<Reel>(std::move(reel), a, 60));
        e.set(10);
        int shown = 0, dupes = 0;
        std::set<Bytes> used;
        Bytes previous;
        std::cout << "AAC test, start " << start << "s. First 12 IDs";
        for (int i = start * 60, j = (start * 48000 + 1023) / 1024; i < (start + 10) * 60 && shown < 375;
             i++) {
            auto v = e.picture(Frame{{9}, i * second / 60, 0, i % 120 == 0});
            assert(v.frame.bytes[0] == 0xcc);
            while (j * 1024 * second / 48000 < (i + 1) * second / 60 && shown < 375) {
                auto t = j++ * 1024 * second / 48000;
                auto r = e.audio(Frame{{0xdd}, t}, 0);
                auto &bytes = r.frame.bytes;
                assert(bytes == a->at(shown));
                if (shown < 12)
                    std::cout << " " << (std::find(a->begin(), a->end(), bytes) - a->begin());
                if (bytes == previous)
                    dupes++;
                previous = bytes;
                used.insert(bytes);
                shown++;
            }
        }
        std::cout << ". Out of " << shown << " packets, " << dupes << " adjacent duplicates and "
                  << used.size() << " distinct payloads.\n";
        assert(shown == 375);
        assert(dupes == 0 && used.size() == 375);
    }
    return 0;
}
