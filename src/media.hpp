// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "engine.hpp"
#include "import.hpp"
#include <filesystem>
#include <sstream>
#include <map>
#include <fstream>
#include <iterator>

namespace ds {
namespace fs = std::filesystem;
struct Format {
    int width, height, fps;
    bool hevc;
    int rate;
    std::string key() const {
        return std::to_string(width) + "x" + std::to_string(height) + "-" + std::to_string(fps) +
               (hevc ? "-hevc" : "");
    }
    std::string filename() const { return key() + (hevc ? ".hevc" : ".h264"); }
};
constexpr Format formats[] = {
#include "formats.inc"
};
inline std::vector<Format> profile(int id) {
    // Singles use 1-based IDs. Enhanced presets include both common 480p widths.
    if (id >= 1 && id <= int(std::size(formats)))
        return {formats[id - 1]};
    if (id == 101 || id == 102) {
        std::vector<Format> v;
        for (int i = 0; i < 7; i++)
            if (i != 2 || id == 102)
                v.push_back(formats[i]);
        return v;
    }
    throw std::invalid_argument("Unknown import profile");
}
using Args = std::vector<std::string>;
inline Args conversion(Format f, Import edit = {}, std::string font = {}) {
    auto w = std::to_string(f.width), h = std::to_string(f.height), fps = std::to_string(f.fps);
    auto rate = std::to_string(f.rate) + "k";
    // Fit the entire image on a square-pixel canvas. The input is a local file.
    auto vf = "fps=" + fps + ",scale=" + w + ":" + h +
              ":force_original_aspect_ratio=decrease:force_divisible_by=2,pad=" + w + ":" + h +
              ":(ow-iw)/2:(oh-ih)/2:black,setsar=1";
    if (edit.corner)
        vf += drawTimer(edit, f.width, f.height, f.fps, font);
    std::string codec = f.hevc ? "x265" : "x264";
    std::string params = "aud=1:repeat-headers=1:scenecut=0:open-gop=0:bframes=0";
    if (f.hevc)
        params += ":pools=4:frame-threads=2:log-level=error:info=0";
    return {"-map",
            "0:V:0",
            "-an",
            "-sn",
            "-dn",
            "-t",
            std::to_string(edit.duration ? edit.duration : 600),
            "-vf",
            vf,
            "-pix_fmt",
            "yuv420p",
            "-c:v",
            "lib" + codec,
            "-threads",
            "4",
            "-preset",
            f.hevc ? "ultrafast" : "veryfast",
            "-crf",
            "21",
            "-maxrate",
            rate,
            "-bufsize",
            rate,
            "-bf",
            "0",
            "-g",
            fps,
            "-" + codec + "-params",
            params,
            "-f",
            f.hevc ? "hevc" : "h264"};
}
inline Args soundtrack(int volume = 100, int duration = 0) {
    return {"-map",
            "0:a:0",
            "-vn",
            "-sn",
            "-dn",
            "-t",
            std::to_string(duration ? duration : 600),
            "-af",
            "aresample=48000:async=1:first_pts=0,volume=" + std::to_string(volume) + "/100",
            "-ar",
            "48000",
            "-ac",
            "2",
            "-c:a",
            "aac",
            "-profile:a",
            "aac_low",
            "-b:a",
            "160k",
            "-f",
            "adts"};
}
inline std::string mediaBytes(const fs::path &file, size_t limit) {
    std::ifstream in(file, std::ios::binary | std::ios::ate);
    if (!in || in.tellg() <= 0 || size_t(in.tellg()) > limit)
        throw std::runtime_error("Missing or oversized media");
    std::string data(size_t(in.tellg()), '\0');
    in.seekg(0);
    if (!in.read(data.data(), data.size()))
        throw std::runtime_error("Incomplete media");
    return data;
}
struct CustomSet {
    int preset = 0;
    std::string name;
    bool sound = false;
    int milliseconds = 0, overlay = 0, volume = 0;
    std::map<std::string, std::shared_ptr<const Reel>> reels;
};
inline CustomSet loadSet(const fs::path &folder) {
    CustomSet loaded;
    std::ifstream meta(folder / "clip.txt", std::ios::binary);
    if (!(meta >> loaded.preset >> loaded.sound))
        throw std::runtime_error("Missing clip info");
    meta.ignore(1);
    if (!std::getline(meta, loaded.name) || loaded.name.empty() || loaded.name.size() > 1024)
        throw std::runtime_error("Missing clip name");
    auto audio = std::make_shared<Audio>();
    if (loaded.sound)
        *audio = readAudio(mediaBytes(folder / "audio.aac", 32u << 20));
    auto check = [&](const fs::path &path) {
        uintmax_t expected = 0;
        if (!(meta >> expected) || !expected || fs::file_size(path) != expected)
            throw std::runtime_error("Media size changed");
    };
    if (loaded.sound)
        check(folder / "audio.aac");
    for (auto f : profile(loaded.preset)) {
        auto file = folder / f.filename();
        check(file);
        auto frames = readClip(mediaBytes(file, 700ull << 20), f.hevc);
        auto ms = int(frames.size() * 1000 / f.fps);
        if (loaded.milliseconds && std::abs(ms - loaded.milliseconds) > 50)
            throw std::runtime_error("Track duration mismatch");
        if (!loaded.milliseconds)
            loaded.milliseconds = ms;
        loaded.reels.emplace(f.key(), std::make_shared<Reel>(std::move(frames), audio, f.fps));
    }
    loaded.volume = loaded.sound ? 100 : 0;
    int overlay, volume;
    if (meta >> overlay >> volume) {
        if (overlay < 0 || overlay > 600 || volume < 0 || volume > 100 ||
            (overlay && std::abs(loaded.milliseconds - 1000 * overlay) > 50))
            throw std::runtime_error("Invalid timer or volume");
        loaded.overlay = overlay;
        loaded.volume = volume;
    }
    return loaded;
}
inline void saveInfo(const fs::path &dir, int preset, bool sound, const std::string &name, int overlay = 0,
                     int volume = 100) {
    std::ofstream meta(dir / "clip.txt", std::ios::binary);
    meta << preset << " " << sound << "\n" << name << "\n";
    if (sound)
        meta << fs::file_size(dir / "audio.aac") << "\n";
    for (auto f : profile(preset))
        meta << fs::file_size(dir / f.filename()) << "\n";
    meta << overlay << " " << (sound ? volume : 0) << "\n";
    meta.close();
    if (!meta)
        throw std::runtime_error("Cannot save metadata");
}
inline Args previewOptions(Format f, bool audio) {
    Args options = {"-r", std::to_string(f.fps), "-i", f.filename()};
    if (audio)
        options.insert(options.end(), {"-i", "audio.aac", "-c:a", "copy"});
    options.insert(options.end(),
                   {"-t", "30", "-vf", "scale=640:-2", "-threads", "3", "-c:v", "libx264", "-preset",
                    "veryfast", "-pix_fmt", "yuv420p", "-movflags", "+faststart", "preview.mp4"});
    return options;
}
struct DefaultSet {
    std::shared_ptr<const Clip> standby;
    std::shared_ptr<const Countdown> countdown;
};
inline DefaultSet loadClock(const fs::path &dir, Format f) {
    auto frames = readClip(mediaBytes(dir / (f.key() + ".clock"), 96ull << 20), f.hevc);
    if (frames.size() != size_t(602 * f.fps))
        throw std::runtime_error("Incomplete countdown");
    auto split = frames.begin() + 2 * f.fps;
    auto hold =
        std::make_shared<Clip>(std::make_move_iterator(frames.begin()), std::make_move_iterator(split));
    frames.erase(frames.begin(), split);
    return {hold, std::make_shared<Countdown>(std::move(frames), f.fps)};
}
} // namespace ds
