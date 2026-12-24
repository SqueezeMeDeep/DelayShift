// SPDX-License-Identifier: GPL-2.0-or-later
// Called only on the frontend thread after the encoder scan. The actual output
// always wins, even when Twitch returns a different ladder or Aitum adds a feed.
static FormatSet requestedFormats() {
    if (outputs.empty())
        return coverage(configuredFormat().preset);
    FormatSet ids;
    for (auto [p, lane] : tracks())
        if (lane->engine && !outputs.at(p)->reconnectSeen)
            if (int id = formatId(lane->mediaKey()))
                ids.insert(id);
    return ids;
}
static int detectFormat() {
    if (outputs.empty())
        return configuredFormat().preset;
    auto ids = requestedFormats();
    if (ids.empty())
        return 0;
    if (ids.size() == 1)
        return *ids.begin();
    return ids.count(3) ? 102 : 101;
}
// Do not remove callbacks, disturb queue state, or switch part of an Enhanced
// group. All tracks switch together only between holds, before the next Start.
static void attachPrepared() {
    if (wanted || finishing || !custom())
        return;
    for (auto &[p, group] : outputs) {
        if (!group->attached || group->parked || group->reconnectSeen || !group->fallback)
            continue;
        auto lanes = group->renditions();
        std::vector<std::shared_ptr<const Reel>> ready;
        for (auto lane : lanes) {
            auto it = selected.reels.find(lane->mediaKey());
            if (it == selected.reels.end())
                break;
            ready.push_back(it->second);
        }
        if (ready.size() != lanes.size())
            continue;
        std::vector<std::unique_lock<std::mutex>> locks;
        for (auto lane : lanes)
            locks.emplace_back(lane->lock);
        if (std::any_of(lanes.begin(), lanes.end(), [](Output *lane) {
                return !lane->engine || lane->engine->mode != Mode::Live || lane->unexpected;
            }))
            continue;
        for (size_t i = 0; i < lanes.size(); i++) {
            lanes[i]->engine->useReel(ready[i], selected.overlay);
            lanes[i]->fallback = false;
        }
    }
}
