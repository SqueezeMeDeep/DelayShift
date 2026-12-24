// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "detection.hpp"

namespace ds {
// An automatic conversion only reads the original, validated preset files. Never ingest
// a new user path on startup or cascade re-encodes through previously added qualities.
inline Format masterFormat(const CustomSet &base) {
    auto source = profile(base.preset);
    return *std::max_element(source.begin(), source.end(), [](Format a, Format b) {
        return a.width * a.height * a.fps < b.width * b.height * b.fps;
    });
}
inline Args resizeOptions(Format f, const CustomSet &base) {
    auto args = conversion(f);
    // Leave CPU headroom for OBS during live corrections.
    for (auto i = args.begin(); i != args.end(); ++i) {
        if (*i == "-threads")
            *++i = "2";
        if (auto pos = i->find("pools=4"); pos != std::string::npos)
            i->replace(pos, 7, "pools=2");
    }
    // Timer is already drawn. Match the source's exact duration, including partial seconds.
    const auto len = base.reels.at(masterFormat(base).key())->video.size();
    int fps = masterFormat(base).fps;
    auto frames = std::max<size_t>(1, (len * f.fps + fps / 2) / fps);
    auto iter = std::find(args.begin(), args.end(), "-vf");
    if (iter == args.end())
        throw std::logic_error("Missing resize filter");
    *++iter += ",tpad=stop_mode=clone:stop_duration=1";
    args.insert(args.begin(), {"-frames:v", std::to_string(frames)});
    return args;
}
inline std::shared_ptr<const Reel> readVariant(const fs::path &file, Format f, const CustomSet &base) {
    auto frames = readClip(mediaBytes(file, 700ull << 20), f.hevc);
    if (std::abs(int(frames.size() * 1000 / f.fps) - base.milliseconds) > 50)
        throw std::runtime_error("Wrong length for converted track");
    return std::make_shared<Reel>(std::move(frames), base.reels.at(masterFormat(base).key())->audio, f.fps);
}
// Only a fully written and validated variant gets a size marker. Missing and interrupted
// additions never invalidate the base clip. A fresh import clears markers in the inactive slot.
inline fs::path marker(const fs::path &dir, Format f) {
    return dir / (f.key() + ".ready");
}
inline void clearVariants(const fs::path &dir) {
    for (auto f : formats) {
        fs::remove(marker(dir, f));
        fs::remove(dir / (f.filename() + ".partial"));
    }
}
inline bool loadVariant(const fs::path &dir, CustomSet &clip, Format f) {
    if (clip.reels.count(f.key()))
        return true;
    auto file = dir / f.filename();
    try {
        if (fs::is_symlink(dir) || fs::is_symlink(marker(dir, f)))
            return false;
        std::ifstream in(marker(dir, f));
        uintmax_t n = 0;
        if ((in >> n) && n && fs::is_regular_file(file) && !fs::is_symlink(file) &&
            fs::file_size(file) == n) {
            clip.reels.emplace(f.key(), readVariant(file, f, clip));
            return true;
        }
    } catch (const std::exception &) {
        // A missing or corrupt extra can be regenerated from the base clip.
    }
    return false;
}
template <class Convert, class Stop>
inline CustomSet addVariants(const fs::path &dir, CustomSet base, const FormatSet &needed, Convert convert,
                             Stop stop) {
    auto src = masterFormat(base);
    auto source = dir / src.filename();
    if (fs::is_symlink(dir) || fs::is_symlink(source) || !fs::is_regular_file(source))
        throw std::runtime_error("Missing cached source");
    for (int id : missingFormats(base, needed)) {
        Format f = formats[id - 1];
        auto file = dir / f.filename(), temp = dir / (f.filename() + ".partial");
        auto tag = marker(dir, f);
        fs::remove(tag);
        fs::remove(temp);
        try {
            if (stop() || !convert(source, temp, resizeOptions(f, base), src.fps) || stop())
                throw std::runtime_error("Conversion stopped");
            auto reel = readVariant(temp, f, base);
            if (stop())
                throw std::runtime_error("Conversion stopped");
            fs::remove(file);
            fs::rename(temp, file);
            std::ofstream out(tag, std::ios::binary);
            out << fs::file_size(file) << "\n";
            out.close();
            if (!out)
                throw std::runtime_error("Cannot save converted track");
            base.reels.emplace(f.key(), std::move(reel));
        } catch (...) {
            std::error_code ec;
            fs::remove(temp, ec);
            throw;
        }
    }
    return base;
}
} // namespace ds
