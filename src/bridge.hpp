// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "engine.hpp"
#include "obs.hpp"
#include <cstring>
#include <mutex>
#include <cmath>
#include <map>
#include <chrono>
using namespace ds;
struct Output {
    void *ptr{};
    static constexpr size_t maxVideo = 10; // OBS 33 MAX_OUTPUT_VIDEO_ENCODERS
    size_t index = 0;
    bool hevc = false;
    std::array<std::unique_ptr<Output>, maxVideo> extra;
    std::string format, problem;
    void *videoEncoder = nullptr;
    Tick lastDts = -1, after = -1;
    bool multitrack = false, unexpected = false;
    std::string mediaKey() const { return format + (hevc ? "-hevc" : ""); }
    std::vector<Output *> renditions() {
        std::vector<Output *> result{this};
        for (auto &v : extra)
            if (v)
                result.push_back(v.get());
        return result;
    }
    Bytes headers;
    std::mutex lock;
    std::unique_ptr<Engine> engine;
    int64_t packets = 0;
    bool attached = false, late = false, reconnectSeen = false, fallback = false;
    // These flags belong to the output, including all its video qualities.
    bool parked = false;
    int64_t retryAt = 0;
    std::array<void *, 6> audioEncoders{};
    std::array<int64_t, 6> audioSeen{};
    Packet emergency[2]{};
    std::string name;
    int64_t lastVideo = 0, windowStart = 0;
    uint64_t windowBytes = 0, bps = 0;
    static int64_t millis() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::steady_clock::now().time_since_epoch())
            .count();
    }
    int missingAudio(int64_t now) const {
        if (!index)
            for (size_t i = 0; i < audioSeen.size(); ++i)
                if (audioEncoders[i] && (!audioSeen[i] || now - audioSeen[i] >= 1500))
                    return int(i);
        return -1;
    }
    bool fresh() const {
        const auto now = millis();
        return lastVideo && now - lastVideo < 1500 && missingAudio(now) < 0;
    }
    static uint8_t *allocate(size_t size) {
        auto mem = static_cast<long *>(bmalloc(sizeof(long) + size));
        if (!mem)
            throw std::bad_alloc();
        *mem = 1;
        return reinterpret_cast<uint8_t *>(mem + 1);
    }
    void protect(const Frame &slate) {
        Bytes silence{0x21, 0x10, 0x04, 0x60, 0x8c, 0x1c};
        for (int i : {0, 1}) {
            const auto &data = i ? slate.bytes : silence;
            auto &b = emergency[i];
            b.size = data.size();
            b.data = allocate(data.size());
            std::memcpy(b.data, data.data(), data.size());
        }
    }
    void emergencyHold(Packet *p) noexcept {
        auto &b = emergency[p->type == 1];
        if (!b.data) {
            p->size = 0;
            return;
        }
        Packet tmp{}, old = *p;
        obs_encoder_packet_ref(&tmp, &b);
        p->data = tmp.data;
        p->size = tmp.size;
        p->pts = p->dts;
        if (p->type == 1) {
            p->key = true;
            p->priority = p->drop = 3;
        }
        obs_encoder_packet_release(&old);
    }
    explicit Output(void *p, size_t track = 0) : ptr(p), index(track) {}
    void inspectVideo(void *v, const VideoInfo &info) {
        videoEncoder = v;
        double fps = double(info.num) / info.den / std::max(1u, obs_encoder_get_frame_rate_divisor(v));
        int hz = int(std::round(fps));
        format = std::to_string(obs_encoder_get_width(v)) + "x" + std::to_string(obs_encoder_get_height(v)) +
                 "-" + std::to_string(hz);
        if ((hz != 30 && hz != 60) || std::abs(fps - hz) > .1) {
            problem = "Requires 30 or 60 fps";
            return;
        }
        auto codec = obs_encoder_get_codec(v);
        hevc = codec && std::strcmp(codec, "hevc") == 0;
        if (!codec || (!hevc && std::strcmp(codec, "h264"))) {
            problem = "Needs H.264 or HEVC";
            return;
        }
        uint8_t *b = nullptr;
        size_t n = 0;
        if (!obs_encoder_get_extra_data(v, &b, &n) || !b || n < 6 || n > 65536) {
            problem = "Waiting for video headers";
            return;
        }
        headers.assign(b, b + n);
        if (!annexB(headers)) {
            problem = "Requires Annex B video";
            return;
        }
    }
    void inspect() {
        if (std::strcmp(obs_output_get_id(ptr), "rtmp_output")) {
            problem = "Unsupported service output";
            return;
        }
        if (obs_output_get_delay(ptr)) {
            problem = "Turn off the built-in OBS delay";
            return;
        }
        VideoInfo info{};
        if (!obs_get_video_info(&info) || !info.den) {
            problem = "Video timing unavailable";
            return;
        }
        for (size_t i = 0; i < maxVideo; ++i) {
            auto v = obs_output_get_video_encoder2(ptr, i);
            if (!v)
                continue;
            Output *lane = this;
            if (i) {
                multitrack = true;
                extra[i] = std::make_unique<Output>(ptr, i);
                lane = extra[i].get();
                lane->name = name;
                lane->multitrack = true;
            }
            lane->inspectVideo(v, info);
        }
        if (!videoEncoder)
            problem = "Waiting for primary video";
        uint8_t *b = nullptr;
        size_t n = 0;
        for (size_t i = 0; i < 6; i++)
            if (auto a = obs_output_get_audio_encoder(ptr, i)) {
                audioEncoders[i] = a;
                auto codec = obs_encoder_get_codec(a);
                if (!codec || std::strcmp(codec, "aac") || obs_encoder_get_sample_rate(a) != 48000 ||
                    !obs_encoder_get_extra_data(a, &b, &n) || !b || n < 2 || (b[0] >> 3) != 2 ||
                    ((b[1] >> 3) & 15) != 2) {
                    problem = "Requires stereo AAC-LC at 48 kHz";
                    return;
                }
            }
        if (!audioEncoders[0])
            problem = "Requires primary audio";
    }
    static void packet(void *, Packet *p, void *, void *user) noexcept {
        auto &main = *static_cast<Output *>(user);
        if (!p || !p->data || !p->size)
            return;
        // Audio indices are independent of video indices. Only the primary lane
        // owns the audio queues. Register exactly one callback per RTMP output.
        size_t slot = p->type == 1 ? p->track : 0;
        if (slot >= maxVideo || (slot && !main.extra[slot])) {
            std::lock_guard<std::mutex> guard(main.lock);
            main.unexpected = true;
            if (main.engine && main.engine->mode != Mode::Live) {
                main.engine->fault();
                p->size = 0;
            }
            return;
        }
        auto &o = slot ? *main.extra[slot] : main;
        std::lock_guard<std::mutex> guard(o.lock);
        if (p->type == 1)
            o.lastDts = p->us;
        auto now = millis();
        if (p->type == 1)
            o.lastVideo = now;
        else if (p->track < o.audioSeen.size() && o.audioEncoders[p->track] &&
                 (!p->encoder || p->encoder == o.audioEncoders[p->track]))
            o.audioSeen[p->track] = now;
        if (!o.windowStart)
            o.windowStart = now;
        o.windowBytes += p->size;
        if (now - o.windowStart >= 3000) {
            auto rate = o.windowBytes * 1000 / (now - o.windowStart);
            o.bps = o.bps ? (o.bps * 3 + rate) / 4 : rate;
            o.windowBytes = 0;
            o.windowStart = now;
        }
        ++o.packets;
        if (!o.engine || o.engine->mode == Mode::Live)
            return;
        try {
            if (p->type == 1 && p->encoder && o.videoEncoder && p->encoder != o.videoEncoder) {
                o.engine->fault();
                o.emergencyHold(p);
                return;
            }
            // A command between packets of a grouped keyframe must skip that
            // keyframe on every quality. The original picture is suppressed.
            Frame f{Bytes(p->data, p->data + p->size), p->us, p->pts - p->dts, p->key, p->priority, p->drop};
            if (o.multitrack && p->type == 1 && f.key && f.at <= o.after &&
                (o.engine->mode == Mode::Armed || o.engine->mode == Mode::Returning))
                f.key = false;
            Result result =
                p->type == 1 ? o.engine->picture(std::move(f)) : o.engine->audio(std::move(f), p->track);
            if (!result.change)
                return;
            auto &v = result.frame;
            size_t prefix = result.restore ? o.headers.size() : 0;
            // Matching OBS 33 packet storage, a native long reference count immediately before the payload.
            // Never write to the original buffer, as a recorder can share that allocation.
            auto bytes = allocate(prefix + v.bytes.size());
            if (prefix)
                std::memcpy(bytes, o.headers.data(), prefix);
            std::memcpy(bytes + prefix, v.bytes.data(), v.bytes.size());
            Packet old = *p;
            p->data = bytes;
            p->size = prefix + v.bytes.size();
            p->pts = p->dts + v.composition;
            if (p->type == 1) {
                p->key = v.key;
                p->priority = v.priority;
                p->drop = v.drop;
            }
            obs_encoder_packet_release(&old);
        } catch (...) {
            o.engine->fault();
            o.emergencyHold(p);
        }
    }
    ~Output() {
        if (attached)
            obs_output_remove_packet_callback(ptr, packet, this);
        for (auto &b : emergency)
            if (b.data)
                obs_encoder_packet_release(&b);
        if (!index)
            obs_output_release(ptr);
    }
};
