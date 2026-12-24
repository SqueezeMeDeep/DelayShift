// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "media.hpp"
#include <string>
#include <algorithm>
#include <string_view>
namespace ds {
constexpr int reductionBase = 10000;
constexpr int finishHealthy = -9, releaseHeld = -10;
inline int actionFor(std::string_view path) {
    if (path == "/finish-ready/confirm")
        return finishHealthy;
    if (path == "/release-held/confirm")
        return releaseHeld;
    // Encode both values in the same atomic command. Reject stale confirmations.
    if (path.substr(0, 8) == "/reduce/") {
        path.remove_prefix(8);
        auto split = path.find('/');
        if (split == std::string_view::npos)
            return 0;
        auto number = [](std::string_view s) {
            if (s.empty() || s.size() > 3 || s.front() == '0' ||
                s.find_first_not_of("0123456789") != std::string_view::npos)
                return 0;
            int n = 0;
            for (auto c : s)
                n = n * 10 + c - '0';
            return n <= 600 ? n : 0;
        };
        int from = number(path.substr(0, split)), to = number(path.substr(split + 1));
        return to && to < from ? reductionBase + from * 601 + to : 0;
    }
    if (path == "/emergency/confirm")
        return -2;
    if (path == "/preview")
        return -8;
    if (path.substr(0, 9) == "/prepare/")
        return parseImport(path.substr(9), int(std::size(formats)));
    if (path == "/end")
        return -1;
    if (path == "/reset")
        return -4;
    if (path == "/retry-video")
        return -11;
    if (path == "/cancel")
        return -7;
    for (std::string_view prefix : {"/test/", "/save/", "/delay/", "/choose/mute/", "/choose/audio/"}) {
        if (path.substr(0, prefix.size()) != prefix)
            continue;
        auto n = path.substr(prefix.size());
        if (n.empty() || n.size() > 3 || n[0] == '0' ||
            n.find_first_not_of("0123456789") != std::string_view::npos)
            return 0;
        int value = 0;
        for (auto d : n)
            value = value * 10 + d - '0';
        if (value > 600)
            return 0;
        if (prefix == "/test/")
            return -2000 - value;
        if (prefix == "/delay/")
            return value;
        if (prefix == "/save/")
            return 1000 + value;
        if (value > int(std::size(formats)) && value != 101 && value != 102)
            return 0;
        return (prefix == "/choose/audio/" ? -300 : -100) - value;
    }
    return 0;
}
inline std::string jsonText(std::string_view in) {
    std::string out;
    for (unsigned char c : in) {
        if (c < 32)
            continue;
        if (c == '"' || c == '\\')
            out += '\\';
        out += char(c);
    }
    return out;
}
} // namespace ds
