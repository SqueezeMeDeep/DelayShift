// SPDX-License-Identifier: GPL-2.0-or-later
// Standard Windows install. Each member's name, length and expected SHA-256
// come from the compiled manifest. No script or archive path is executed.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include "install.hpp"
using namespace setup;
struct Member {
    const wchar_t *path;
    size_t size;
    const char *hash;
};
static const Member members[] = {
#include "payload.inc"
};
static int alert(const std::wstring &text, UINT opts = MB_OK | MB_ICONINFORMATION) {
    return MessageBoxW(nullptr, text.c_str(), L"DelayShift 0.7.0 beta  |  OBS Studio 33.0.x",
                       opts | MB_SETFOREGROUND);
}
static bool busy() {
    HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (h == INVALID_HANDLE_VALUE)
        return true;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof entry;
    bool found = !Process32FirstW(h, &entry);
    if (!found)
        do {
            if (!_wcsicmp(entry.szExeFile, L"obs64.exe")) {
                found = true;
                break;
            }
        } while (Process32NextW(h, &entry));
    CloseHandle(h);
    return found;
}
static fs::path special(int folder) {
    wchar_t dir[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr, folder, nullptr, 0, dir)))
        throw std::runtime_error("Folder unavailable");
    return dir;
}
static void folder(const fs::path &path) {
    fs::create_directory(path);
    auto attr = GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !(attr & FILE_ATTRIBUTE_DIRECTORY) ||
        (attr & FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Unsafe install folder");
}
static std::string digest(std::vector<uint8_t> &v) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0))
        throw std::runtime_error("SHA-256");
    unsigned char bytes[32]{};
    auto status = BCryptHash(alg, nullptr, 0, v.data(), ULONG(v.size()), bytes, sizeof bytes);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (status)
        throw std::runtime_error("SHA-256");
    std::string result;
    for (auto c : bytes) {
        result += "0123456789abcdef"[c >> 4];
        result += "0123456789abcdef"[c & 15];
    }
    return result;
}
static void install(const fs::path &self) {
    auto root = special(CSIDL_COMMON_APPDATA) / L"obs-studio";
    folder(root);
    folder(root / "plugins");
    auto dest = root / "plugins" / "DelayShift";
    if (fs::exists(dest))
        folder(dest);
    auto suffix = std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(GetCurrentProcessId());
    auto stage = root / (L"DelayShift-stage-" + suffix);
    auto backup = root / (L"DelayShift-backup-" + suffix);
    if (!fs::create_directory(stage))
        throw std::runtime_error("Staging");
    try {
        folder(stage / L"data");
        folder(stage / L"data" / L"media");
        std::ifstream in(self, std::ios::binary);
        std::streamoff total = 0;
        for (auto &m : members)
            total += m.size;
        in.seekg(-total, std::ios::end);
        for (auto &m : members) {
            std::vector<uint8_t> data(m.size);
            if (!in.read((char *)data.data(), m.size) || digest(data) != m.hash)
                throw std::runtime_error("Incomplete installer");
            auto file = stage / m.path;
            std::ofstream out(file, std::ios::binary);
            out.write((char *)data.data(), m.size);
            out.close();
            if (!out)
                throw std::runtime_error("Disk full");
            std::ifstream check(file, std::ios::binary);
            if (!check.read((char *)data.data(), m.size) || digest(data) != m.hash)
                throw std::runtime_error("Write check failed");
        }
        if (busy())
            throw std::runtime_error("OBS is running");
        commit(stage, dest, backup);
    } catch (...) {
        std::error_code ec;
        fs::remove_all(stage, ec);
        throw;
    }
}
static bool run(const fs::path &file, const wchar_t *args, bool admin) {
    SHELLEXECUTEINFOW si{};
    si.cbSize = sizeof si;
    si.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    si.lpVerb = admin ? L"runas" : L"open";
    si.lpFile = file.c_str();
    si.lpParameters = args;
    si.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&si) || !si.hProcess)
        return false;
    DWORD code = 1;
    WaitForSingleObject(si.hProcess, INFINITE);
    GetExitCodeProcess(si.hProcess, &code);
    CloseHandle(si.hProcess);
    return code == 0;
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    try {
        wchar_t path[32768]{};
        auto len = GetModuleFileNameW(nullptr, path, 32768);
        if (!len || len >= 32768)
            throw std::runtime_error("Installer path");
        if (busy()) {
            alert(L"Close OBS Studio completely and run setup again.", MB_OK | MB_ICONWARNING);
            return 1;
        }
        if (!wcscmp(args, L"--install")) {
            if (!IsUserAnAdmin())
                return 1;
            install(path);
            return 0;
        }
        if (!run(path, L"--install", true)) {
            alert(L"Setup did not complete. Check administrator approval, disk space and whether OBS is "
                  L"closed.",
                  MB_OK | MB_ICONWARNING);
            return 1;
        }
        // Ask the original user. Do not run WinGet from the elevated child.
        if (alert(
                L"DelayShift is installed. The countdown is ready.\n\nWould you like to install FFmpeg with "
                L"Windows Package Manager for custom video imports? Skip this if you already have FFmpeg.",
                MB_YESNO | MB_ICONQUESTION) == IDYES) {
            auto winget = special(CSIDL_LOCAL_APPDATA) / L"Microsoft/WindowsApps/winget.exe";
            if (!run(winget, L"install --id Gyan.FFmpeg --exact --source winget", false))
                alert(L"DelayShift is installed. WinGet did not confirm FFmpeg installation. Check ffmpeg "
                      L"-version or follow the manual setup in the GitHub guide.");
        }
        alert(L"Open OBS and turn off its built-in stream delay.\n\nChoose Tools > DelayShift - Copy dock "
              L"URL. Add it to Docks > Custom Browser Docks. If upgrading, refresh your existing "
              L"dock.\n\nRun an offline test before streaming.");
        return 0;
    } catch (...) {
        alert(L"Setup failed. Close OBS, check disk space and download the installer again. Any backup is in "
              L"ProgramData\\obs-studio.",
              MB_OK | MB_ICONERROR);
        return 1;
    }
}
