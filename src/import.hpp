// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <string_view>
#include <string>
#include <algorithm>
#include <cmath>
namespace ds {
struct Import {
    int preset = 1, volume = 0, corner = 0, color = 0, duration = 0;
};
// Five strictly bounded numeric options fit in the existing atomic command.
// Zero volume omits audio. The timer is rendered ahead of time, never in OBS.
inline int packImport(Import v) {
    return 10000 + ((((v.preset * 101 + v.volume) * 5 + v.corner) * 4 + v.color) * 601 + v.duration);
}
inline Import unpackImport(int code) {
    code -= 10000;
    Import v;
    v.duration = code % 601;
    code /= 601;
    v.color = code % 4;
    code /= 4;
    v.corner = code % 5;
    code /= 5;
    v.volume = code % 101;
    v.preset = code / 101;
    return v;
}
inline int parseImport(std::string_view s, int count) {
    std::array<int, 5> a{};
    for (int i = 0; i < 5; i++) {
        auto n = s.find('/');
        if ((i == 4) != (n == std::string_view::npos))
            return 0;
        auto part = s.substr(0, n);
        if (part.empty() || part.size() > 3 || part.find_first_not_of("0123456789") != std::string_view::npos)
            return 0;
        for (char c : part)
            a[i] = a[i] * 10 + c - '0';
        if (i < 4)
            s.remove_prefix(n + 1);
    }
    Import v{a[0], a[1], a[2], a[3], a[4]};
    if (v.preset < 1 || (v.preset > count && v.preset != 101 && v.preset != 102) || v.volume > 100 ||
        v.corner > 4 || v.color > 3 || v.duration > 600 || bool(v.duration) != bool(v.corner))
        return 0;
    return -packImport(v);
}
inline std::string drawTimer(Import v, int w, int h, int fps, const std::string &font) {
    static constexpr const char *colors[] = {"ffffff", "79e4cd", "ffd76a", "ffabc1"};
    const auto t = std::to_string(v.duration) + "-floor(n/" + std::to_string(fps) + ")";
    const auto size = std::max(12, std::min(w, h) / 20);
    auto pad = std::to_string(size);
    auto x = v.corner % 2 ? pad : "w-text_w-" + pad;
    auto y = v.corner <= 2 ? pad : "h-text_h-" + pad;
    return ",drawtext=fontfile='" + font + "':fontcolor=0x" + colors[v.color] + ":fontsize=" + pad +
           ":box=1:boxcolor=black@0.72:boxborderw=" + std::to_string(size / 3) + ":x=" + x + ":y=" + y +
           ":text='%{eif\\:floor((" + t + ")/60)\\:d\\:2}\\:%{eif\\:mod(" + t + ",60)\\:d\\:2}'";
}
} // namespace ds
