// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <vector>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
namespace ds {
using Bytes = std::vector<uint8_t>;
using Tick = int64_t;
constexpr Tick second = 1000000;
struct Frame {
    Bytes bytes;
    Tick at = 0, composition = 0;
    bool key = false;
    int priority = 3, drop = 3;
};
using Clip = std::vector<Frame>;
// Our prepared Annex B video has one access unit delimiter per picture.
template <class BytesLike> inline Clip readClip(const BytesLike &b, bool hevc = false) {
    std::vector<size_t> start;
    for (size_t i = 0; i + 4 <= b.size(); ++i)
        if (!b[i] && !b[i + 1] && b[i + 2] == 1 && (hevc ? b[i + 3] == 70 : (b[i + 3] & 31) == 9))
            start.push_back(i && !b[i - 1] ? i - 1 : i);
    if (start.empty() || start.size() > 36120)
        throw std::runtime_error("Missing frame delimiters");
    start.push_back(b.size());
    Clip frames;
    for (size_t n = 1; n < start.size(); n++) {
        Frame f;
        f.bytes.assign(b.begin() + start[n - 1], b.begin() + start[n]);
        for (size_t k = 0; k + 3 < f.bytes.size(); ++k)
            if (!f.bytes[k] && !f.bytes[k + 1] && f.bytes[k + 2] == 1 &&
                (hevc ? (f.bytes[k + 3] == 40 || f.bytes[k + 3] == 38) : (f.bytes[k + 3] & 31) == 5))
                f.key = true;
        if (!f.key)
            f.priority = f.drop = 2;
        frames.push_back(std::move(f));
    }
    if (!frames[0].key)
        throw std::runtime_error("Clip must start on an IDR");
    return frames;
}
// A ten-minute, no-B, closed-GOP track. Second 599 carries 00:01.
struct Countdown {
    Clip track;
    int fps;
    explicit Countdown(Clip data, int hz) : track(std::move(data)), fps(hz) {
        if ((hz != 30 && hz != 60) || track.size() != size_t(600 * hz))
            throw std::invalid_argument("Unexpected clock length");
        for (size_t i = 0; i < track.size(); ++i)
            if (track[i].key != (i % hz == 0))
                throw std::invalid_argument("Clock requires a closed GOP each second");
    }
};
inline bool annexB(const Bytes &b) {
    return b.size() >= 5 && !b[0] && !b[1] && (b[2] == 1 || (!b[2] && b[3] == 1));
}
#include "reel.hpp"
struct Result {
    bool change = false;
    Frame frame;
    bool restore = false;
};
enum class Mode { Live, Armed, Filling, Playing, Finishing, Returning, Fault, Ready };
inline const char *label(Mode m) {
    const char *labels[] = {"Live",         "Awaiting keyframe", "Adding delay", "Delayed",
                            "Ending delay", "Returning live",    "Hold only",    "Waiting for peers"};
    return labels[(int)m];
}
class Engine {
    using Queue = std::deque<Frame>;
    Queue video;
    std::array<Queue, 6> sound;
    std::shared_ptr<const Clip> bumper;
    std::shared_ptr<const Countdown> clockTrack;
    std::shared_ptr<const Reel> reel;
    Tick reelStart = -1;
    int64_t nextVideo = 0;

    bool grouped = false;
    bool overlayOK = false;
    int overlaySeconds = 0;
    int clockLeft = 0, subframe = 0;
    size_t pos = 0, cap;
    Tick last = -1, mark = -1, source = -1, actual = 0;
    int target = 0, applied = 0, prior = 0;
    bool sendingHold = false, resuming = false, established = false;
    static size_t cost(const Frame &f) { return f.bytes.size() + sizeof(Frame) + 16; }
    Frame pop(Queue &q) {
        auto f = std::move(q.front());
        used -= cost(f);
        q.pop_front();
        return f;
    }
    bool push(Queue &q, Frame &&f) {
        if (used + cost(f) > cap) {
            fault();
            return false;
        }
        used += cost(f);
        q.push_back(std::move(f));
        return true;
    }
    void clear() {
        video.clear();
        for (auto &q : sound)
            q.clear();
        clockLeft = subframe = 0;
        used = 0;
        source = -1;
        actual = 0;
        applied = prior = 0;
        pos = 0;
        mark = -1;
        established = false;
        sendingHold = false;
        resuming = false;
        reelStart = -1;
        grouped = false;
    }
    Result hold() {
        sendingHold = true;
        resuming = true;
        if (reel && (!overlaySeconds || overlayOK) && mode == Mode::Filling && target > 0) {
            if (reelStart < 0) {
                reelStart = last;
                nextVideo = 0;
            }
            // Seek only at full-second IDRs if the source cadence is interrupted.
            auto expected = size_t((last - reelStart) * reel->fps / second);
            if (expected > size_t(nextVideo) + 1) {
                // Seek within the loop only at a closed GOP.
                auto posInLoop = expected % reel->video.size();
                auto key = expected - posInLoop % reel->fps;
                if (key > size_t(nextVideo))
                    nextVideo = key;
            }

            return {true, reel->video[size_t(nextVideo++) % reel->video.size()], false};
        }
        reelStart = -1;
        // Use the remaining buffer time, not wall time or the nominal total.
        // A change in remaining whole seconds always lands on a fresh IDR.
        if (clockTrack && mode == Mode::Filling && target > 0) {
            const int left = std::max(1, int((remaining() + second - 1) / second));
            if (left != clockLeft) {
                clockLeft = left;
                subframe = 0;
            }
            int fps = clockTrack->fps;
            if (subframe >= fps)
                subframe = 0; // repeated input timestamp, stay decodable
            const size_t slot = size_t(600 - left) * fps + subframe++;
            return {true, clockTrack->track[slot], false};
        }
        if (clockLeft) {
            clockLeft = subframe = 0;
            pos = 0;
        }
        Result r{true, (*bumper)[pos], false};
        pos = (pos + 1) % bumper->size();
        return r;
    }
    static Result quiet() { return {true, Frame{{0x21, 0x10, 0x04, 0x60, 0x8c, 0x1c}}, false}; }

  public:
    Mode mode = Mode::Live;
    size_t used = 0;
    explicit Engine(std::shared_ptr<const Clip> clip, size_t limit = 512ull << 20)
        : bumper(std::move(clip)), cap(limit) {
        if (!bumper || bumper->empty() || !bumper->front().key)
            throw std::invalid_argument("Invalid hold video");
    }
    void useClock(std::shared_ptr<const Countdown> clock) {
        if (mode != Mode::Live)
            throw std::logic_error("Only attach a clock before the hold");
        clockTrack = std::move(clock);
    }
    void useReel(std::shared_ptr<const Reel> r, int timed = 0) {
        if (mode != Mode::Live)
            throw std::logic_error("Cannot replace an active reel");
        reel = std::move(r);
        overlaySeconds = timed;
    }
    bool hasClock() const { return bool(clockTrack); }
    bool hasReel() const { return bool(reel); }
    bool canDrain() const {
        // A short input gap can temporarily empty the queue while we wait
        // for a decodable picture. End must keep its marker during that wait.
        return mode == Mode::Playing || (mode == Mode::Filling && established);
    }
    bool recovering() const { return mode == Mode::Filling && established && !prior; }
    bool pending() const { return mode == Mode::Playing && target != applied; }
    int seconds() const { return target; }
    Tick delay() const { return actual; }
    Tick remaining() const {
        if (mark >= 0)
            return std::max<Tick>(0, mark - source);
        return std::max<Tick>(0, target * second - actual);
    }
    // A discontinuous stream cannot reuse old decoder timestamps. Never
    // switch straight to live unless End was already requested.
    void interrupt() {
        if (mode == Mode::Live || mode == Mode::Fault || mode == Mode::Ready)
            return;
        bool ending = mode == Mode::Finishing || mode == Mode::Returning;
        bool wait = grouped;
        clear();
        last = -1;
        if (ending) {
            target = 0;
            mode = wait ? Mode::Ready : Mode::Returning;
        } else {
            mode = Mode::Armed;
            sendingHold = true;
            overlayOK = target == overlaySeconds;
        }
    }
    bool usingOverlay() const { return overlaySeconds && overlayOK; }
    void set(int seconds) {
        if (seconds < 1 || seconds > 600)
            throw std::out_of_range("Use 1 to 600 seconds");
        if (mode == Mode::Fault || mark >= 0 || mode == Mode::Ready || mode == Mode::Returning)
            return;
        if (mode == Mode::Live || mode == Mode::Armed)
            overlayOK = seconds == overlaySeconds;
        else if (target != seconds)
            overlayOK = false;
        target = seconds;
        if (mode == Mode::Live)
            mode = Mode::Armed;
    }
    void finish(bool group = false, bool cancel = false) {
        if (!cancel && canDrain()) {
            if (mode == Mode::Filling && prior > 0)
                applied = prior;
            prior = 0;
            target = applied;
            grouped = group;
            mark = last + second / 2;
            mode = Mode::Finishing;
        } else if (mode != Mode::Live && (cancel || mode != Mode::Finishing)) {
            bool untouched = mode == Mode::Armed && !sendingHold;
            clear();
            target = 0;
            mode = untouched && !group ? Mode::Live : (group ? Mode::Ready : Mode::Returning);
        }
    }
    // A stalled destination may reappear after the other outputs have
    // returned. Keep sending slate and silence until an explicit choice.
    void park() {
        clear();
        last = -1;
        target = 0;
        mode = Mode::Ready;
    }
    void rearm(int seconds) {
        park();
        mode = Mode::Armed;
        sendingHold = true;
        set(seconds);
    }
    void release() {
        if (mode == Mode::Ready) {
            mode = Mode::Returning;
            grouped = false;
        }
    }
    void live() {
        target = 0;
        if ((mode == Mode::Armed && !sendingHold) || mode == Mode::Live) {
            clear();
            mode = Mode::Live;
            return;
        }
        if (grouped) {
            clear();
            mode = Mode::Ready;
        } else
            mode = Mode::Returning;
    }
    void fault() {
        clear();
        mode = Mode::Fault;
        sendingHold = true;
    }
    Result picture(Frame in) {
        Tick now = in.at;
        if (last >= 0 && (now < last || now - last > 2 * second) && mode != Mode::Live &&
            mode != Mode::Armed && mode != Mode::Ready) {
            interrupt();
        }
        last = now;
        if (mode == Mode::Live)
            return {};
        if (mode == Mode::Returning && in.key) {
            clear();
            mode = Mode::Live;
            return {true, std::move(in), true};
        }
        if (mode == Mode::Fault || mode == Mode::Ready || (mode == Mode::Returning && video.empty()))
            return hold();
        if (mode == Mode::Armed) {
            if (!in.key)
                return hold();
            applied = target;
            mode = Mode::Filling;
            pos = 0;
        }
        if (!push(video, std::move(in)))
            return hold();
        // Increase only at a queued IDR so we can resume with the same picture.
        if (target > applied && video.front().key) {
            if (mode == Mode::Playing)
                prior = applied;
            applied = target;
            pos = 0;
            resuming = true;
        }
        if (target > 0 && target < applied) {
            // A smaller setting during a fill can shorten it immediately while
            // the queued start is still a valid decodable point.
            if (mode == Mode::Filling && video.front().key && now - video.front().at <= target * second)
                applied = target;
            // Choose the newest decodable packet that still gives at least the requested delay.
            auto found = std::upper_bound(video.begin(), video.end(), now - target * second,
                                          [](Tick t, const Frame &f) { return t < f.at; });
            size_t cut = found == video.begin() ? 0 : size_t(found - video.begin() - 1);
            if (video[cut].key && now - video[cut].at >= target * second &&
                now - video[cut].at < target * second + 40000) {
                while (cut--)
                    pop(video);
                applied = target;
                resuming = true;
            }
        }
        actual = now - video.front().at;
        if (actual < applied * second) {
            // A packet gap can shorten the queue while already playing. Never release
            // a young frame. After a splice the next source frame must be an IDR.
            if (mode == Mode::Playing)
                overlayOK = false;
            while (!video.empty() && !video.front().key)
                pop(video);
            actual = video.empty() ? 0 : now - video.front().at;
            if (mark < 0 && target)
                mode = Mode::Filling;
            return hold();
        }
        if (sendingHold && !video.front().key) {
            while (!video.empty() && !video.front().key)
                pop(video);
            if (video.empty() || now - video.front().at < applied * second)
                return hold();
            actual = now - video.front().at;
        }
        auto out = pop(video);
        reelStart = -1;
        pos = 0;
        prior = 0;
        source = out.at;
        established = true;
        clockLeft = subframe = 0;
        sendingHold = false;
        bool header = resuming;
        resuming = false;
        if (mark >= 0 && source >= mark) {
            live();
        } else if (target)
            mode = mark >= 0 ? Mode::Finishing : Mode::Playing;
        return {true, std::move(out), header};
    }
    Result audio(Frame in, size_t index) {
        if (mode == Mode::Live)
            return {};
        if (mode == Mode::Armed)
            return quiet();
        if (index >= sound.size() || mode == Mode::Fault || mode == Mode::Ready ||
            (mode == Mode::Returning && video.empty()))
            return quiet();
        auto &q = sound[index];
        Tick now = in.at;
        if (!push(q, std::move(in)))
            return quiet();
        if (sendingHold || source < 0) {
            if (mode != Mode::Filling || !reel || reelStart < 0 || now < reelStart || now > last + 250000)
                return quiet();
            if (auto packet = reel->soundAt(now - reelStart))
                return {true, Frame{*packet}, false};
            return quiet();
        }
        // Hold one AAC packet at a time, including separate VOD tracks.
        Tick expect = now - actual;
        Tick limit = now - applied * second;
        while (q.size() > 1 && q[1].at <= std::min(limit, expect + 10500))
            pop(q);
        if (q.empty() || q.front().at > std::min(limit, expect + 11000))
            return quiet();
        return {true, pop(q), false};
    }
};
} // namespace ds
