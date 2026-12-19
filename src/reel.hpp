// SPDX-License-Identifier: GPL-2.0-or-later
// Included inside namespace ds by engine.hpp.
using Audio = std::vector<Bytes>;

inline Audio readAudio(const std::string &adts) {
    Audio frames;
    const auto *p = reinterpret_cast<const uint8_t *>(adts.data());
    for (size_t i = 0; i < adts.size();) {
        if (adts.size() - i < 7 || p[i] != 255 || p[i + 1] != 241 || p[i + 2] != 76 ||
            (p[i + 3] & 252) != 128 || (p[i + 6] & 3))
            throw std::invalid_argument("Expected 48 kHz stereo AAC-LC");
        size_t n = ((p[i + 3] & 3) << 11) + (p[i + 4] << 3) + (p[i + 5] >> 5);
        if (n <= 7 || n > adts.size() - i)
            throw std::invalid_argument("Truncated audio");
        // Skip the native AAC encoder's priming frame and strip ADTS headers.
        if (i)
            frames.emplace_back(p + i + 7, p + i + n);
        i += n;
    }
    if (!adts.empty() && frames.empty())
        throw std::invalid_argument("Empty audio");
    return frames;
}

struct Reel {
    Clip video;
    std::shared_ptr<const Audio> audio;
    int fps;
    Reel(Clip frames, std::shared_ptr<const Audio> sound, int hz)
        : video(std::move(frames)), audio(std::move(sound)), fps(hz) {
        if ((fps != 30 && fps != 60) || video.empty() || video.size() > size_t(fps * 600))
            throw std::invalid_argument("Invalid video length");
        for (size_t i = 0; i < video.size(); ++i)
            if (video[i].key != (i % fps == 0))
                throw std::invalid_argument("Expected one closed GOP per second");
    }
    // Tie audio to elapsed video time. Looping AAC packets independently
    // would accumulate an offset for clips ending between AAC frames.
    const Bytes *soundAt(Tick elapsed) const {
        if (!audio || audio->empty() || elapsed < 0)
            return nullptr;
        const Tick duration = (Tick(video.size()) * second + fps / 2) / fps;
        const size_t i = size_t((elapsed % duration) * 48000 / (1024 * second));
        return i < audio->size() ? &(*audio)[i] : nullptr;
    }
};
