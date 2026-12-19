## DelayShift 0.6.1 beta for OBS Studio

**Enhanced Broadcasting is not required.** DelayShift works with a standard OBS stream. You can add, adjust or end a **1–600 second delay** without disconnecting. Aitum is optional too.

**Streaming at 1080p60 on an NVIDIA GPU?** Choose **NVIDIA NVENC H.264** in OBS and set the output to **1920×1080 at 60 fps**. For a custom clip, choose **1080p60** under **Single output · H.264**. This beta supports HEVC only at 1440p60 and does not support AV1.

[Download DelayShift for Windows x64](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.6.1/DelayShift-0.6.1-Windows-x64.zip)

### New in this release

- **936p (1664×936)** and **864p (1536×864)** at **30 or 60 fps** for standard H.264 streams.
- The built-in countdown detects all four new formats. You can also choose any of them for your own video under **Hold video → Stream format → Single output · H.264**.

### How it works

Press **Start Delay** before a match. Viewers see a countdown or your own looping clip while DelayShift buffers your audio and video. Your OBS preview stays live. With 60 seconds selected, gameplay reaches viewers about a minute later, plus normal platform latency.

Press **End Delay** after the match. Viewers see the queued action through the moment you clicked, then jump back to live at a keyframe. Wait for **Live** before stopping OBS. Ending during the initial fill cancels it.

### Install or update

1. Close OBS Studio **33.0.x**. Download **DelayShift-0.6.1-Windows-x64.zip** and choose **Extract All**.
2. Right-click **Install-OBS33.cmd** and select **Run as administrator**. For portable OBS, use **Portable-Only.cmd**.
3. Open OBS. Disable its built-in stream delay. Use SDR, H.264 and stereo 48 kHz AAC. For 936p or 864p, set **Settings → Video → Output (Scaled) Resolution** to **1664×936** or **1536×864** and choose **30 or 60 fps**.
4. Select **Tools → DelayShift - Copy dock URL**. Paste it into **Docks → Custom Browser Docks**, name it **DelayShift** and select **Apply**. Keep the URL private. Upgrading from 0.6.0? Refresh your existing dock.
5. Start a test stream with a safe scene. Wait for the output to be ready. Try **5 seconds → Start Delay** and watch the receiving player. Select **End Delay** and wait for **Live**.

### Use your own video

The countdown is included. For a custom clip, install [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) and restart OBS. With streaming stopped, open **Hold video**, match your outgoing resolution and frame rate, select **Include video audio** if desired and click **Choose video…**. Reimport your clip if you change formats.

[Full setup and troubleshooting](https://github.com/SqueezeMeDeep/DelayShift#install) · [Report an issue](https://github.com/SqueezeMeDeep/DelayShift/issues)

### Beta status

Offline tests cover all four new formats with a countdown and custom video on a simulated single stream. The Windows build is unsigned. Installation, physical NVENC hardware, live OBS and Twitch delivery still need testing. Enhanced Broadcasting and multiple destinations are experimental. Initial or reconnecting frames can go live before the delay applies.
