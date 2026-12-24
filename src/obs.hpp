// SPDX-License-Identifier: GPL-2.0-or-later
// Win64 OBS 33 C ABI subset. Resolve at load time to reject missing APIs.
// Reference https://github.com/obsproject/obs-studio/tree/33.0.3/libobs
#pragma once
#include <cstdint>
#include <cstddef>
struct Packet {
    uint8_t *data;
    size_t size;
    int64_t pts, dts;
    int32_t num, den;
    int type;
    bool key;
    int64_t us, sys;
    int priority, drop;
    size_t track;
    void *encoder;
};
static_assert(sizeof(Packet) == 88 && offsetof(Packet, us) == 48 && offsetof(Packet, track) == 72);
struct VideoInfo {
    const char *graphics;
    uint32_t num, den, width, height, outputWidth, outputHeight;
    char rest[128];
};
using Proc = void (*)(void *, Packet *, void *, void *);
using Enum = bool (*)(void *, void *);
using Hot = void (*)(void *, size_t, void *, bool);
using Event = void (*)(int, void *);
using Menu = void (*)(void *);
// clang-format off
#define OBS_SYMBOLS(X) \
 X(uint32_t,obs_get_version,()) X(bool,obs_get_video_info,(VideoInfo*)) \
 X(const char*,obs_get_encoder_codec,(const char*)) \
 X(const char*,config_get_string,(void*,const char*,const char*)) \
 X(bool,config_get_bool,(void*,const char*,const char*)) X(int64_t,config_get_int,(void*,const char*,const char*)) \
 X(void,obs_enum_outputs,(Enum,void*)) X(void*,obs_output_get_ref,(void*)) X(void,obs_output_release,(void*)) \
 X(const char*,obs_output_get_name,(void*)) X(const char*,obs_output_get_id,(void*)) X(bool,obs_output_active,(void*)) X(bool,obs_output_reconnecting,(void*)) \
 X(uint32_t,obs_output_get_flags,(void*)) X(uint32_t,obs_output_get_delay,(void*)) \
 X(void*,obs_output_get_video_encoder2,(void*,size_t)) X(void*,obs_output_get_audio_encoder,(void*,size_t)) \
 X(uint32_t,obs_encoder_get_width,(void*)) X(uint32_t,obs_encoder_get_height,(void*)) \
 X(uint32_t,obs_encoder_get_frame_rate_divisor,(void*)) X(uint32_t,obs_encoder_get_sample_rate,(void*)) \
 X(const char*,obs_encoder_get_codec,(void*)) X(bool,obs_encoder_get_extra_data,(void*,uint8_t**,size_t*)) \
 X(void,obs_output_add_packet_callback,(void*,Proc,void*)) X(void,obs_output_remove_packet_callback,(void*,Proc,void*)) \
 X(void,obs_encoder_packet_ref,(Packet*,Packet*)) X(void,obs_encoder_packet_release,(Packet*)) X(void*,bmalloc,(size_t)) \
 X(size_t,obs_hotkey_register_frontend,(const char*,const char*,Hot,void*)) X(void,obs_hotkey_unregister,(size_t))
#define FRONT_SYMBOLS(X) \
 X(bool,obs_frontend_streaming_active,()) X(bool,obs_frontend_recording_active,()) \
 X(void*,obs_frontend_get_profile_config,()) \
 X(void,obs_frontend_add_tools_menu_item,(const char*,Menu,void*)) \
 X(void,obs_frontend_add_event_callback,(Event,void*)) X(void,obs_frontend_remove_event_callback,(Event,void*))
// clang-format on
#define DECLARE(ret, name, args) static ret(*name) args = nullptr;
OBS_SYMBOLS(DECLARE)
FRONT_SYMBOLS(DECLARE)
#undef DECLARE
