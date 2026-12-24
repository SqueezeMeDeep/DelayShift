// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "obs.hpp"
#include "media.hpp"
#include <cctype>
#include <set>
#include <cstdio>

namespace ds {
using FormatSet = std::set<int>;
inline int formatId(const std::string &key) {
    for (int i = 0; i < int(std::size(formats)); ++i)
        if (formats[i].key() == key)
            return i + 1;
    return 0;
}
inline int findFormat(unsigned w, unsigned h, double hz, bool hevc) {
    for (int i = 0; i < int(std::size(formats)); ++i) {
        auto f = formats[i];
        if (unsigned(f.width) == w && unsigned(f.height) == h && f.hevc == hevc && std::abs(hz - f.fps) <= .1)
            return i + 1;
    }
    return 0;
}
inline FormatSet coverage(int preset) {
    FormatSet keys;
    if (preset)
        for (auto f : profile(preset))
            keys.insert(formatId(f.key()));
    return keys;
}
inline std::string describe(int id) {
    if (id == 101 || id == 102)
        return id == 102 ? "Enhanced up to 1440p60 HEVC" : "Enhanced up to 1080p60";
    if (id < 1 || id > int(std::size(formats)))
        return "Unknown output";
    const auto f = formats[id - 1];
    return std::to_string(f.width) + "x" + std::to_string(f.height) + " at " + std::to_string(f.fps) +
           (f.hevc ? " fps HEVC" : " fps H.264");
}
struct Prediction {
    int preset = 0;
    std::string issue;
};
// Read OBS on the frontend thread only. Never retain a borrowed profile or config string.
inline Prediction configuredFormat() {
    VideoInfo v{};
    if (!obs_get_video_info || !obs_get_video_info(&v) || !v.num || !v.den)
        return {0, "Waiting for OBS video settings."};
    auto w = v.outputWidth, h = v.outputHeight;
    const double hz = double(v.num) / v.den;
    auto cfg = obs_frontend_get_profile_config ? obs_frontend_get_profile_config() : nullptr;
    auto setting = [cfg](const char *section, const char *name) {
        const auto s = cfg && config_get_string ? config_get_string(cfg, section, name) : nullptr;
        std::string value = s ? s : "";
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        return value;
    };
    // Enhanced renditions are negotiated separately from the standard encoder.
    if (cfg && config_get_bool && config_get_bool(cfg, "Stream1", "EnableMultitrackVideo"))
        return {w >= 2560 || h >= 1440 ? 102 : 101, {}};
    const bool advanced = setting("Output", "Mode") == "advanced";
    if (advanced && config_get_int && config_get_int(cfg, "AdvOut", "RescaleFilter") != 0) {
        unsigned x = 0, y = 0;
        const auto size = setting("AdvOut", "RescaleRes");
        if (std::sscanf(size.c_str(), "%ux%u", &x, &y) == 2 && x && y) {
            w = x;
            h = y;
        }
    }
    auto encoder = advanced ? setting("AdvOut", "Encoder") : setting("SimpleOutput", "StreamEncoder");
    // Advanced mode stores a real encoder ID. Simple mode stores aliases like nvenc_hevc.
    if (advanced && !encoder.empty() && obs_get_encoder_codec)
        if (auto codec = obs_get_encoder_codec(encoder.c_str()); codec && *codec)
            encoder = codec;
    auto has = [&](const char *s) { return encoder.find(s) != std::string::npos; };
    bool hevc = has("hevc") || has("h265") || has("h.265");
    if (has("av1"))
        return {0, "AV1 is unsupported. Use H.264 or 1440p60 HEVC in OBS."};
    int id = findFormat(w, h, hz, hevc);
    if (!id)
        return {0, "Unsupported OBS output " + std::to_string(w) + "x" + std::to_string(h) + " at " +
                       std::to_string(int(std::round(hz))) +
                       (hevc ? " fps HEVC. Use 1440p60 HEVC or H.264."
                             : " fps H.264. Check Output and Video in OBS.")};
    return {id, {}};
}
inline FormatSet missingFormats(const CustomSet &clip, const FormatSet &needed) {
    FormatSet missing;
    for (auto id : needed)
        if (id > 0 && id <= int(std::size(formats)) && !clip.reels.count(formats[id - 1].key()))
            missing.insert(id);
    return missing;
}
inline std::string listFormats(const FormatSet &ids) {
    std::string text;
    for (int id : ids) {
        if (!text.empty())
            text += ", ";
        text += describe(id);
    }
    return text;
}
} // namespace ds
