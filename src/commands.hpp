// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "media.hpp"
#include <string>
#include <algorithm>
#include <string_view>
namespace ds {
inline int actionFor(std::string_view path) {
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
