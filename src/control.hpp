// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>
#include <commdlg.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <filesystem>
#include <atomic>
#include <fstream>
#include <sstream>
#include <thread>
#include "bridge.hpp"
#include "commands.hpp"
namespace fs = std::filesystem;
static fs::path home, local;
static std::string secret, html, state = "{}", message;
static std::mutex accessLock;
static std::atomic<int> request{0};
static std::atomic<int> saveSeconds{0};
static SOCKET listener = INVALID_SOCKET;
static std::atomic<bool> running{false};
static std::thread web;
constexpr int PORT = 17843;
static std::string readfile(const fs::path &path, size_t max) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f || f.tellg() < 1 || static_cast<size_t>(f.tellg()) > max)
        return {};
    std::string s(static_cast<size_t>(f.tellg()), '\0');
    f.seekg(0);
    if (!f.read(s.data(), s.size()))
        return {};
    return s;
}
static void serve(SOCKET s) {
    DWORD timeout = 400;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof timeout);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout, sizeof timeout);
    std::string h;
    char buf[2048];
    while (h.size() < 8192 && h.find("\r\n\r\n") == std::string::npos) {
        int n = recv(s, buf, sizeof buf, 0);
        if (n <= 0)
            return;
        h.append(buf, n);
    }
    auto end = h.find("\r\n\r\n");
    if (end == std::string::npos)
        return;
    h.resize(end + 2);
    std::istringstream line(h);
    std::string method, path, proto;
    line >> method >> path >> proto;
    std::transform(h.begin(), h.end(), h.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    if (h.find("\r\nhost: 127.0.0.1:17843\r\n") == std::string::npos)
        return;
    if (h.find("\r\norigin:") != std::string::npos &&
        h.find("\r\norigin: http://127.0.0.1:17843\r\n") == std::string::npos)
        return;
    std::string body, type = "application/json";
    if (path == "/" && method == "GET") {
        body = html;
        type = "text/html; charset=utf-8";
    } else if (h.find("\r\nx-delayshift: " + secret + "\r\n") != std::string::npos) {
        if (path == "/state" && method == "GET") {
            std::lock_guard<std::mutex> l(accessLock);
            body = state;
        } else if (method == "POST") {
            int action = actionFor(path);
            int idle = 0;
            if (action == -1 || action == -2) {
                request = action;
                body = "{\"accepted\":true}";
            } else if (action > 1000 && action <= 1600) {
                saveSeconds = action;
                body = "{\"accepted\":true}";
            } else
                body = action && request.compare_exchange_strong(idle, action) ? "{\"accepted\":true}"
                                                                               : "{\"accepted\":false}";
        } else
            return;
    } else
        return;
    auto out = "HTTP/1.1 200 OK\r\nCache-Control: no-store\r\nX-Frame-Options: DENY\r\nReferrer-Policy: "
               "no-referrer\r\nContent-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; "
               "style-src 'unsafe-inline'; connect-src 'self' https://api.github.com; frame-ancestors "
               "'none'\r\nContent-Type: " +
               type + "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" +
               body;
    for (size_t i = 0; i < out.size();) {
        int n = send(s, out.data() + i, int(out.size() - i), 0);
        if (n <= 0)
            return;
        i += n;
    }
}
static bool startWeb() {
    html = readfile(home / "dock.html", 250000);
    if (html.empty())
        return false;
    secret = readfile(local / "dock.key", 32);
    if (secret.size() != 32 || secret.find_first_not_of("0123456789abcdef") != std::string::npos) {
        uint8_t key[16];
        if (BCryptGenRandom(nullptr, key, sizeof key, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0)
            return false;
        secret.clear();
        const char *hex = "0123456789abcdef";
        for (auto c : key) {
            secret += hex[c >> 4];
            secret += hex[c & 15];
        }
        std::ofstream file(local / "dock.key");
        if (!(file << secret))
            return false;
    }
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data))
        return false;
    listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (char *)&yes, sizeof yes);
    if (bind(listener, (sockaddr *)&a, sizeof a) || listen(listener, 8)) {
        closesocket(listener);
        WSACleanup();
        return false;
    }
    running = true;
    try {
        web = std::thread([] {
            while (running) {
                SOCKET s = accept(listener, nullptr, nullptr);
                if (s == INVALID_SOCKET)
                    break;
                try {
                    serve(s);
                } catch (...) {
                }
                closesocket(s);
            }
        });
    } catch (...) {
        running = false;
        closesocket(listener);
        WSACleanup();
        throw;
    }
    return true;
}
static void openPanel(void *copy) {
    if (!running) {
        MessageBoxW(nullptr, L"Can't start local dock. Check TCP port 17843 and dock.html.", L"DelayShift",
                    MB_ICONWARNING);
        return;
    }
    std::wstring addr = L"http://127.0.0.1:17843/#" + std::wstring(secret.begin(), secret.end());
    if (!copy) {
        ShellExecuteW(nullptr, L"open", addr.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return;
    }
    if (OpenClipboard(GetActiveWindow())) {
        HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (addr.size() + 1) * sizeof(wchar_t));
        if (mem) {
            void *ptr = GlobalLock(mem);
            if (ptr) {
                memcpy(ptr, addr.c_str(), (addr.size() + 1) * sizeof(wchar_t));
                GlobalUnlock(mem);
                EmptyClipboard();
                if (!SetClipboardData(CF_UNICODETEXT, mem))
                    GlobalFree(mem);
            } else
                GlobalFree(mem);
        }
        CloseClipboard();
    }
}
