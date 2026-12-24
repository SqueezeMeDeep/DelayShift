// SPDX-License-Identifier: GPL-2.0-or-later
// Only the frontend thread changes selected, the output groups or the active slot.
// The worker holds read-only references to the base reels and writes one new file.
static std::future<CustomSet> resizeJob;
static std::atomic<bool> stopResize{false};
static int currentQuality = 0;
static FormatSet requested;
static std::map<int, std::string> failedQualities;
static int64_t stableSince = 0;
static bool adapting() {
    return resizeJob.valid();
}
static void forgetAdaptation() {
    requested.clear();
    failedQualities.clear();
    stableSince = 0;
}
static void cancelAdaptation() {
    if (adapting()) {
        stopResize = true;
        for (int id : requested)
            failedQualities[id] = "Automatic preparation paused.";
    }
}
static void stopAdaptation() {
    cancelAdaptation();
    if (adapting()) {
        resizeJob.wait();
        resizeJob = {};
    }
    forgetAdaptation();
}
static bool refreshQualities(const FormatSet &target, bool allowStart) {
    if (adapting()) {
        if (resizeJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;
        try {
            auto result = resizeJob.get();
            if (!stopResize) {
                selected = std::move(result);
                return true;
            }
        } catch (...) {
            if (!stopResize)
                failedQualities[currentQuality] =
                    "Could not prepare " + describe(currentQuality) + ". Check FFmpeg and free disk space.";
        }
        return false;
    }
    if (preparing() || !custom() || !slot)
        return false;
    if (target != requested) {
        requested = target;
        stableSince = Output::millis();
    }
    if (!allowStart || target.empty() || Output::millis() - stableSince < 750)
        return false;
    // Keep the imported source and active qualities in memory. Extras for old
    // profiles stay on disk. An active engine retains its own reel reference.
    const auto baseIds = coverage(selected.preset);
    for (auto i = selected.reels.begin(); i != selected.reels.end();) {
        auto id = formatId(i->first);
        if (!target.count(id) && !baseIds.count(id))
            i = selected.reels.erase(i);
        else
            ++i;
    }
    auto missing = missingFormats(selected, target);
    auto next =
        std::find_if(missing.begin(), missing.end(), [](int id) { return !failedQualities.count(id); });
    if (next == missing.end())
        return false;
    currentQuality = *next;
    try {
        auto dir = slotPath(slot);
        stopResize = false;
        resizeJob = std::async(std::launch::async, [dir, id = currentQuality, base = selected]() mutable {
            if (loadVariant(dir, base, formats[id - 1]))
                return std::move(base);
            auto exe = findFFmpeg();
            if (exe.empty())
                throw std::runtime_error("Missing FFmpeg");
            auto run = [&](const fs::path &in, const fs::path &out, const Args &args, int hz) {
                return convert(exe, in, out, args, false, hz, &stopResize);
            };
            return addVariants(dir, std::move(base), {id}, run, [] { return stopResize.load(); });
        });
    } catch (...) {
        failedQualities[currentQuality] = "Cannot start automatic preparation. Check free memory.";
    }
    return false;
}
static std::string adaptationIssue(const FormatSet &missing) {
    for (auto id : missing)
        if (auto i = failedQualities.find(id); i != failedQualities.end())
            return i->second;
    return {};
}
static void adaptationStatus(std::ostringstream &out, const FormatSet &target) {
    auto missing = custom() ? missingFormats(selected, target) : FormatSet{};
    out << ",\"adapting\":" << adapting() << ",\"converting\":\""
        << (adapting() ? describe(currentQuality) : "") << "\",\"missing\":\"" << listFormats(missing)
        << "\",\"adaptIssue\":\"" << (adapting() ? "" : jsonText(adaptationIssue(missing))) << "\"";
}
