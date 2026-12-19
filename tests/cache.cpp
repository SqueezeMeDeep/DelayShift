// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/media.hpp"
#include "../src/commands.hpp"
#include <cassert>
#include <iostream>
using namespace ds;

int main(int argc, char **argv) {
    std::string action = argv[1];
    if (action == "args") {
        int id = std::stoi(argv[2]);
        auto opts = id ? conversion(profile(id).front()) : soundtrack();
        for (auto &opt : opts)
            std::cout << opt << '\n';
        return 0;
    }
    if (action == "clocks") {
        for (auto f : formats) {
            auto media = loadClock("media", f);
            assert(media.standby->size() == size_t(f.fps * 2));
            assert(media.standby->at(0).key && media.standby->at(f.fps).key);
            Engine e(media.standby);
            e.useClock(media.countdown);
            e.set(600);
            std::ofstream output(fs::path(argv[2]) / f.filename(), std::ios::binary);
            for (int i = 0; i < 600 * f.fps; ++i) {
                auto r = e.picture(Frame{{1}, i * second / f.fps, 0, i % f.fps == 0});
                assert(r.change && r.frame.bytes == media.countdown->track[i].bytes);
                if (i / f.fps == 0 || i / f.fps == 540 || i / f.fps == 599)
                    output.write((char *)r.frame.bytes.data(), r.frame.bytes.size());
            }
            std::cout << "PASS 600 s countdown " << f.key() << std::endl;
        }
        return 0;
    }
    int id = std::stoi(argv[2]);
    bool sound = std::stoi(argv[3]);
    fs::path dir = argv[4];
    saveInfo(dir, id, sound, "My video & intro.mp4");
    auto set = loadSet(dir);
    assert(set.preset == id && set.sound == sound && set.name == "My video & intro.mp4");
    assert(set.reels.size() == profile(id).size());
    if (id == 7)
        assert(set.milliseconds > 60000);
    for (auto &[key, r] : set.reels) {
        assert(!r->video.empty() && r->video.front().key);
        if (sound)
            assert(r->soundAt(0) && *r->soundAt(0) == r->audio->front());
        else
            assert(!r->soundAt(0));
        auto dur = (Tick(r->video.size()) * second + r->fps / 2) / r->fps;
        if (sound)
            assert(r->soundAt(99 * dur) == r->soundAt(0));
        auto backup = std::make_shared<Clip>(Clip{Frame{{42}, 0, 0, true}});
        Engine e(backup);
        e.useReel(r);
        e.set(200);
        assert(e.hasReel() && !e.hasClock());
        for (size_t n = 0; n < r->video.size() * 2 + 3; ++n) {
            Tick t = Tick(n) * second / r->fps;
            auto result = e.picture(Frame{{10}, t, 0, n % r->fps == 0});
            assert(result.frame.bytes == r->video[n % r->video.size()].bytes);
            if (n == 0)
                for (size_t track = 0; track < 6; ++track) {
                    auto a = e.audio(Frame{{7}, t}, track);
                    assert(a.change && a.frame.bytes.size() != 1);
                    if (sound)
                        assert(a.frame.bytes == r->audio->front());
                    else
                        assert(a.frame.bytes.size() == 6);
                }
        }
    }
    assert(actionFor("/delay/600") == 600 && actionFor("/delay/0") == 0);
    assert(actionFor("/choose/audio/102") == -402 && actionFor("/choose/mute/2") == -102);
    for (int i = 1; i <= int(std::size(formats)); ++i) {
        assert(actionFor("/choose/audio/" + std::to_string(i)) == -300 - i);
        assert(actionFor("/choose/mute/" + std::to_string(i)) == -100 - i);
    }
    assert(actionFor("/choose/audio/" + std::to_string(std::size(formats) + 1)) == 0 &&
           actionFor("/save/5x") == 0 && actionFor("/delay/601") == 0);
    assert(actionFor("/cancel") == -7 && actionFor("/reset") == -4 && actionFor("/end") == -1);
    assert(jsonText("hello\n\"x\"") == "hello\\\"x\\\"");
    std::cout << "PASS prepared " << set.reels.size() << " tracks, " << set.milliseconds
              << " ms, audio=" << sound << "\n";
    if (id == 102 || (id >= 16 && sound))
        return 0;
    auto file = dir / profile(id).front().filename();
    fs::resize_file(file, 32);
    bool rejected = false;
    try {
        loadSet(dir);
    } catch (...) {
        rejected = true;
    }
    assert(rejected);
}
