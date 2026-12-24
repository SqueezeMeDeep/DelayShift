[**Download DelayShift 0.7.3 for Windows**](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.3/DelayShift-0.7.3-Setup-x64.exe) · OBS Studio 33.0.x · Windows x64 · Unsigned beta

## ✨ What's New

- **Download the Windows installer directly from the dock.** Open **Preferences → Check for updates** or enable **Notify me about new releases** for a daily check when OBS is idle.
- Dismiss a notice to skip that version. You can still find it with a manual check.

## 🐛 Bug Fixes

- Fixed a case where the first result from GitHub could hide a newer version. DelayShift now compares version numbers and skips drafts and releases without a finished Windows installer.
- Automatic notices stay hidden while streaming, recording, preparing video or running a delay or offline test.

## ⚡ Improvements

- The dock remembers the last check across OBS restarts. If GitHub is unavailable, you can retry manually without waiting for the next daily check.
- Your existing notification preference carries over. Checks include betas and default to off for new installs. You choose when to download and install.

## ⚠️ Known Issues

- If you start a delay while a required quality is still preparing, viewers on that output see the countdown for that hold. The clip becomes available for the next delay once ready.
- A timer drawn onto a clip must match your delay. If you change the duration, import the video again or leave the timer off.
- Enhanced Broadcasting and multiple destinations remain experimental. HEVC is supported at 1440p60 only. AV1 is unsupported. Live Twitch delivery and hardware NVENC still need testing in Windows OBS.

> **The first frames and reconnects may be live.** Use a scene and microphone that are safe to broadcast. Wait for **Delayed** on every destination. After **End Delay**, wait for **Live** before stopping the stream to avoid losing queued footage.

## 📥 Installation Instructions

1. Close OBS and run the [Windows installer](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.3/DelayShift-0.7.3-Setup-x64.exe). Choose **Yes** to install FFmpeg if you need it for custom video. The built-in countdown works without it.
2. Reopen OBS. **Upgrading?** Refresh your existing dock and check for **DelayShift 0.7.3** at the bottom.
3. **First install?** Disable **Settings → Advanced → Stream Delay**. Select **Tools → DelayShift - Copy dock URL**, then paste the private link into **Docks → Custom Browser Docks…** and click **Apply**.
4. While offline, select **Hold video → Choose video…** and wait for **Ready**. Set a five-second delay and click **Run offline test** to check the delay before streaming.
5. To hear about new releases, open **Preferences** in the dock and enable **Notify me about new releases**.

[Setup guide](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.3#install) · [Portable OBS ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.3/DelayShift-0.7.3-Windows-x64.zip) · [Supported formats](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.3#compatibility-and-limits) · [Troubleshooting](https://github.com/SqueezeMeDeep/DelayShift/tree/v0.7.3#troubleshooting) · [Report a bug](https://github.com/SqueezeMeDeep/DelayShift/issues)
