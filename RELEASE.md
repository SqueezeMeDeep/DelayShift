[**Download DelayShift 0.7.2 for Windows**](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.2/DelayShift-0.7.2-Setup-x64.exe) · OBS Studio 33.0.x · Windows x64 · Unsigned beta

## ✨ What's New

- **Pick your hold video and skip the preset menu.** DelayShift reads your OBS resolution, frame rate and codec, then prepares your clip locally. Your OBS settings stay unchanged.
- **Using Enhanced Broadcasting?** DelayShift prepares common video qualities offline and checks the actual tracks when you go live.

## 🐛 Bug Fixes

- Fixed a mismatch that could show the countdown instead of your video when OBS rescaled the stream. For example, if you stream at 936p from a 1080p output, DelayShift now prepares the 936p copy.
- Switching profiles could leave the dock showing a previous stream’s format. While offline, it now reads the active profile, including supported HEVC settings.

## ⚡ Improvements

- DelayShift can reuse a saved 0.7.1 clip. If a supported quality is missing, it prepares that copy with FFmpeg and saves it for future streams.
- The dock explains format and timer mismatches. Use **Retry preparation** after fixing an issue, or cancel a replacement to keep your previous clip.

## ⚠️ Known Issues

- If you start a delay while a required quality is still preparing, viewers on that output see the countdown for that hold. The clip becomes available for the next delay once ready.
- A timer drawn onto a clip must match your delay. If you change the duration, import the video again or leave the timer off.
- Enhanced Broadcasting and multiple destinations remain experimental. HEVC is supported at 1440p60 only. AV1 is unsupported. Live Twitch delivery and hardware NVENC still need testing in Windows OBS.

> **The first frames and reconnects may be live.** Use a scene and microphone that are safe to broadcast. Wait for **Delayed** on every destination. After **End Delay**, wait for **Live** before stopping the stream to avoid losing queued footage.

## 📥 Installation Instructions

1. Close OBS and run the [Windows installer](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.2/DelayShift-0.7.2-Setup-x64.exe). Choose **Yes** to install FFmpeg if you need it for custom video. The built-in countdown works without it.
2. Reopen OBS. **Upgrading?** Refresh your existing dock and check for **DelayShift 0.7.2** at the bottom.
3. **First install?** Disable **Settings → Advanced → Stream Delay**. Select **Tools → DelayShift - Copy dock URL**, then paste the private link into **Docks → Custom Browser Docks…** and click **Apply**.
4. While offline, select **Hold video → Choose video…** and wait for **Ready**. Set a five-second delay and click **Run offline test** to check the delay before streaming.

[Setup guide](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.2#install) · [Portable OBS ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.2/DelayShift-0.7.2-Windows-x64.zip) · [Supported formats](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.2#compatibility-and-limits) · [Troubleshooting](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.2#troubleshooting) · [Report a bug](https://github.com/SqueezeMeDeep/DelayShift/issues)
