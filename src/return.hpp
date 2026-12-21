// SPDX-License-Identifier: GPL-2.0-or-later
// UI thread only. Hold all lane locks for the full decision so a quality
// cannot change state halfway through a grouped return.
static auto lockTracks() {
    std::vector<std::unique_lock<std::mutex>> locks;
    for (auto [p, o] : tracks())
        locks.emplace_back(o->lock);
    return locks;
}
static bool stalledOutput(Output &group) {
    if (!group.attached || group.reconnectSeen)
        return true;
    for (auto *o : group.renditions())
        if (!o->engine || o->unexpected || !o->fresh() || o->engine->mode == Mode::Fault)
            return true;
    return false;
}
static bool mayFinishSeparately() {
    if (!wanted || !finishing || outputs.size() < 2)
        return false;
    bool healthy = false, stalled = false;
    for (auto &[p, group] : outputs) {
        if (group->parked || !group->attached)
            continue;
        if (stalledOutput(*group))
            stalled = true;
        else
            healthy = true;
    }
    return healthy && stalled;
}
static void parkOutput(Output &group) {
    for (auto *o : group.renditions())
        if (o->engine)
            o->engine->park();
    group.parked = true;
}
static void syncCut(Output &group) {
    if (!group.multitrack)
        return;
    Tick limit = -1;
    for (auto *o : group.renditions())
        limit = std::max(limit, o->lastDts);
    for (auto *o : group.renditions())
        o->after = limit + 100000;
}
static void finishSeparately() {
    auto locks = lockTracks();
    if (!mayFinishSeparately())
        return;
    for (auto &[p, group] : outputs)
        if (group->attached && !group->parked && stalledOutput(*group))
            parkOutput(*group);
    message = "Stalled streams are on standby. Other streams will play through.";
}
static void resumeHeld() {
    auto locks = lockTracks();
    if (wanted || finishing)
        return;
    for (auto &[p, group] : outputs) {
        if (!group->parked || stalledOutput(*group))
            continue;
        syncCut(*group);
        for (auto *o : group->renditions())
            o->engine->release();
        group->parked = false;
        finishing = emergencyEnding = true;
    }
    message = finishing ? "Returning recovered streams at the next keyframe."
                        : "Wait for the held streams to recover.";
}
static void coordinate() {
    if (!finishing)
        return;
    auto locks = lockTracks();
    if (emergencyEnding) {
        // An unresponsive feed may never send the keyframe needed for a
        // live return. Never release it unexpectedly on a later reconnect.
        for (auto &[p, group] : outputs)
            if (!group->parked && group->attached && stalledOutput(*group))
                parkOutput(*group);
    }
    for (auto &[p, group] : outputs) {
        if (group->parked)
            continue;
        for (auto *o : group->renditions()) {
            if (!o->engine)
                continue;
            auto m = o->engine->mode;
            if (m != Mode::Live && m != Mode::Ready && m != Mode::Returning)
                return;
        }
    }
    for (auto &[p, group] : outputs) {
        if (group->parked || !group->engine)
            continue;
        if (group->engine->mode == Mode::Ready)
            syncCut(*group);
        for (auto *o : group->renditions())
            if (o->engine)
                o->engine->release();
    }
}
