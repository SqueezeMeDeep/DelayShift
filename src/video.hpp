// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "control.hpp"
#include "media.hpp"
#include "variants.hpp"
#include <future>

static std::map<std::string, DefaultSet> defaults;
static CustomSet selected;
static int slot = 0;
static bool loading = false;
static std::atomic<bool> cancelled{false};
static std::atomic<int> stageIndex{0};
static int stages = 0;
static std::future<CustomSet> worker;
static bool preparing() {
    return worker.valid();
}
static bool custom() {
    return selected.preset != 0;
}

static std::shared_ptr<const Clip> getClip(const std::string &key) {
    if (!defaults.count(key)) {
        for (auto f : formats)
            if (f.key() == key) {
                defaults.emplace(key, loadClock(home / "media", f));
                break;
            }
    }
    auto it = defaults.find(key);
    return it == defaults.end() ? nullptr : it->second.standby;
}

static fs::path findFFmpeg() {
    auto bundled = home / L"ffmpeg.exe";
    if (fs::is_regular_file(bundled))
        return bundled;
    wchar_t env[32768]{};
    auto len = GetEnvironmentVariableW(L"PATH", env, 32768);
    if (!len || len >= 32768)
        return {};
    std::wistringstream paths(env);
    std::wstring path;
    while (std::getline(paths, path, L';')) {
        if (path.size() >= 2 && path.front() == L'"' && path.back() == L'"')
            path = path.substr(1, path.size() - 2);
        auto candidate = fs::path(path) / L"ffmpeg.exe";
        std::error_code ec;
        if (candidate.is_absolute() && fs::is_regular_file(candidate, ec))
            return candidate;
    }
    return {};
}
// Two slots allow an interrupted conversion or OBS shutdown to leave the
// previous selection intact. Only the pointer file is replaced on commit.
static fs::path slotPath(int n) {
    return local / (n == 1 ? "clip-a" : "clip-b");
}
static void forgetAdaptation();
static void activate(int n, CustomSet set) {
    auto temp = local / "active.tmp";
    std::ofstream out(temp, std::ios::binary);
    out << n;
    out.close();
    if (!out || !MoveFileExW(temp.c_str(), (local / "active").c_str(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot save selection");
    forgetAdaptation();
    slot = n;
    selected = std::move(set);
}
static void resetMedia() {
    activate(0, {});
    message = "Built-in countdown selected.";
    // Delete only generated files from the two dedicated clip folders.
    for (int n : {1, 2}) {
        auto path = slotPath(n);
        std::error_code ec;
        if (fs::is_symlink(path, ec))
            continue;
        for (auto f : formats) {
            fs::remove(path / f.filename(), ec);
            fs::remove(marker(path, f), ec);
            fs::remove(path / (f.filename() + ".partial"), ec);
        }
        fs::remove(path / "preview.mp4", ec);
        fs::remove(path / "clip.txt", ec);
        fs::remove(path / "audio.aac", ec);
        fs::remove(path, ec);
    }
}
static void loadSelection() {
    auto id = readfile(local / "active", 1);
    if (id != "1" && id != "2")
        return;
    slot = id[0] - '0';
    loading = true;
    message = "Loading your video...";
    worker = std::async(std::launch::async, [folder = slotPath(slot)]() { return loadSet(folder); });
}
// Arguments are internal constants. Pass paths as quoted arguments directly
// to the selected executable, with no shell or embedded user filters.
static bool convert(const fs::path &exe, const fs::path &input, const fs::path &dest, const Args &args,
                    bool loop = false, int inputFps = 0, const std::atomic<bool> *stop = &cancelled) {
    if (stop->load())
        return false;
    std::wstring cmd = L"\"" + exe.wstring() + L"\" -nostdin -v error -y -protocol_whitelist file ";
    if (inputFps)
        cmd += L"-threads 2 -filter_threads 1 -r " + std::to_wstring(inputFps) + L" ";
    if (loop)
        cmd += L"-stream_loop -1 ";
    if (!input.empty())
        cmd += L"-i \"" + input.wstring() + L"\"";
    for (const auto &arg : args)
        cmd += L" \"" + std::wstring(arg.begin(), arg.end()) + L"\"";
    if (!input.empty())
        cmd += L" \"" + dest.wstring() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, dest.parent_path().c_str(),
                        &si, &child))
        throw std::runtime_error("Cannot start FFmpeg. Check your installation.");
    CloseHandle(child.hThread);
    auto begun = GetTickCount64();
    DWORD status;
    while ((status = WaitForSingleObject(child.hProcess, 100)) == WAIT_TIMEOUT) {
        if (stop->load() || GetTickCount64() - begun > 60ull * 60 * 1000) {
            TerminateProcess(child.hProcess, 1);
            WaitForSingleObject(child.hProcess, 3000);
            break;
        }
    }
    DWORD code = 1;
    GetExitCodeProcess(child.hProcess, &code);
    CloseHandle(child.hProcess);
    return status == WAIT_OBJECT_0 && !stop->load() && code == 0 && fs::is_regular_file(dest) &&
           fs::file_size(dest) > 0;
}
#include "background.hpp"
static void previewVideo() {
    auto file = slotPath(slot) / "preview.mp4";
    if (!slot || !custom() || !fs::is_regular_file(file)) {
        message = "Preview unavailable. Import the video again to create a preview.";
        return;
    }
    auto r = ShellExecuteW(nullptr, L"open", file.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    message = reinterpret_cast<intptr_t>(r) > 32 ? "Preview opened. Close the player before streaming."
                                                 : "No MP4 player available.";
}
static void prepareVideo(Import edit) {
    if (!edit.preset) {
        auto detected = configuredFormat();
        if (!detected.preset) {
            message = detected.issue;
            return;
        }
        edit.preset = detected.preset;
    }
    int preset = edit.preset;
    bool audio = edit.volume > 0;
    std::string font;
    if (edit.corner) {
        wchar_t root[MAX_PATH]{};
        if (!GetWindowsDirectoryW(root, MAX_PATH))
            throw std::runtime_error("Cannot find Windows fonts");
        auto face = fs::path(root) / "Fonts" / "arialbd.ttf";
        if (!fs::is_regular_file(face)) {
            message = "Timer needs Arial Bold. Try again with the timer off.";
            return;
        }
        font = face.generic_string();
        if (font.size() < 3 || font[1] != ':' ||
            font.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :/._-") !=
                std::string::npos)
            throw std::runtime_error("Unsupported font path");
        font.insert(1, 1, char(92));
    }
    auto exe = findFFmpeg();
    if (exe.empty()) {
        message = "Install FFmpeg and restart OBS to choose a clip. See the setup guide.";
        return;
    }
    auto formatsToBuild = profile(preset);
    wchar_t name[32768]{};
    OPENFILENAMEW dlg{};
    dlg.lStructSize = sizeof dlg;
    dlg.hwndOwner = GetActiveWindow();
    dlg.lpstrFile = name;
    dlg.nMaxFile = 32768;
    dlg.lpstrTitle = L"Choose a local video for DelayShift";
    dlg.lpstrFilter = L"Videos\0*.mp4;*.mkv;*.mov;*.webm;*.m4v\0\0";
    dlg.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&dlg)) {
        message = "Selection unchanged.";
        return;
    }
    fs::path path = name;
    if (!path.is_absolute() || path.wstring().rfind(L"\\\\", 0) == 0) {
        message = "Choose a video on a local drive.";
        return;
    }
    auto dir = slotPath(slot == 1 ? 2 : 1);
    fs::create_directories(dir);
    if (fs::is_symlink(dir))
        throw std::runtime_error("Invalid cache folder");
    cancelled = false;
    loading = false;
    stageIndex = 1;
    stages = int(formatsToBuild.size()) + int(audio) + 1;
    worker = std::async(std::launch::async, [=]() {
        clearVariants(dir);
        if (!audio)
            fs::remove(dir / "audio.aac");
        for (auto f : formatsToBuild) {
            if (!convert(exe, path, dir / f.filename(), conversion(f, edit, font), edit.duration > 0))
                throw std::runtime_error("Video conversion failed");
            ++stageIndex;
        }
        if (audio) {
            if (!convert(exe, path, dir / "audio.aac", soundtrack(edit.volume, edit.duration),
                         edit.duration > 0))
                throw std::invalid_argument("Audio unavailable");
            ++stageIndex;
        }
        if (cancelled)
            throw std::runtime_error("Cancelled");
        auto preview = dir / "preview.mp4";
        fs::remove(preview);
        if (!convert(exe, {}, preview, previewOptions(formatsToBuild.front(), audio)))
            fs::remove(preview);
        ++stageIndex;
        if (cancelled)
            throw std::runtime_error("Cancelled");
        saveInfo(dir, preset, audio, path.filename().u8string(), edit.duration, edit.volume);
        return loadSet(dir);
    });
    message = "Preparing your video...";
}
static void choose(int preset, bool audio) {
    prepareVideo({preset, audio ? 100 : 0});
}
static void checkPrep(bool streaming) {
    if (!preparing())
        return;
    // OBS can be started during import. Preserve the packet path and finish
    // preparing the file. A pending replacement cannot override a live clip.
    if (streaming && !loading && custom())
        cancelled = true;
    if (worker.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        if (!loading) {
            int n = stageIndex.load();
            message = cancelled    ? "Cancelling import..."
                      : n > stages ? "Checking the prepared files..."
                                   : "Preparing file " + std::to_string(n) + " of " + std::to_string(stages) +
                                         ". Keep OBS open.";
        }
        return;
    }
    try {
        auto next = worker.get();
        if (loading) {
            selected = std::move(next);
            message.clear();
        } else if (!cancelled) {
            activate(slot == 1 ? 2 : 1, std::move(next));
            message = "Your video is ready.";
        }
    } catch (const std::invalid_argument &e) {
        message = std::string(e.what()) == "Audio unavailable"
                      ? "Cannot read audio. Try again with video audio off."
                      : "Invalid clip. Choose another video or use the countdown.";
    } catch (...) {
        message = loading ? "Saved clip unavailable. Using the countdown. Import the clip again."
                          : "Import failed. Check the file, FFmpeg encoders, free memory and disk space.";
    }
    if (cancelled)
        message = "Import cancelled. Selection unchanged.";
    loading = false;
    cancelled = false;
}
static void stopPrep() {
    stopAdaptation();
    cancelled = true;
    if (preparing()) {
        worker.wait();
        worker = {};
    }
    loading = false;
    cancelled = false;
}
static void mediaStatus(std::ostringstream &out) {
    if (custom())
        out << ",\"readyFormats\":\""
            << (selected.reels.size() == 1 ? describe(selected.preset)
                                           : std::to_string(selected.reels.size()) + " qualities")
            << "\"";
    out << ",\"custom\":" << custom() << ",\"clip\":\"" << jsonText(selected.name)
        << "\",\"sound\":" << selected.sound << ",\"duration\":" << selected.milliseconds
        << ",\"overlay\":" << selected.overlay << ",\"volume\":" << selected.volume
        << ",\"profile\":" << selected.preset << ",\"preparing\":" << preparing()
        << ",\"canCancel\":" << (preparing() && !loading && !cancelled);
}
