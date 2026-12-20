## DelayShift 0.7.0 beta for OBS Studio

**Enhanced Broadcasting is not required.** DelayShift lets you add, change or end a **1–600 second stream delay** without disconnecting. Standard OBS streams work with a single output. Aitum is optional.

[Download Windows setup](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Setup-x64.exe) · [Windows ZIP for portable or manual installs](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Windows-x64.zip)

### For tournament streams

Set **180 seconds** and press **Start Delay** before a match. Viewers see your highlights or a built-in countdown while the delay builds. Your OBS preview stays live. When the match is over, **End Delay** lets viewers see the queued action through your click before jumping back to live. Wait for **Live** before stopping OBS.

### Four fixes

- A reconnect or reset stream clock can rebuild the affected delay from a new keyframe.
- Ending a delay while a second destination reconnects or joins late preserves the healthy destination’s queued gameplay.
- The dock distinguishes **Changing**, **Buffering** and **Delayed**, including when you shorten a delay.
- If a clip is missing or doesn’t match a supported output, the built-in countdown takes over.

### New controls

- **Hold video** detects the OBS output size and frame rate. Check the suggested format if you use encoder rescaling, HEVC or multiple video tracks.
- Preview up to **30 seconds** in your MP4 player. Set clip volume independently and choose an optional timer in one of four corners and four colors. These settings apply during import. Reimport for a different timer duration.
- **Run offline test** exercises the delay engine with a sample clock, without broadcasting. **Preferences** saves four custom delay presets and offers optional GitHub update notifications.
- **Emergency return to live** requires confirmation. It skips queued footage on every destination and can reveal your current game and mic at the next keyframe. Use normal **End Delay** to play through the queued action.

### Install or upgrade

1. Close OBS Studio **33.0.x for Windows x64**. Run **DelayShift-0.7.0-Setup-x64.exe** and approve the administrator prompt. Setup offers FFmpeg through WinGet for custom clips. The built-in countdown works without FFmpeg. For portable OBS, extract the Windows ZIP and run **Portable-Only.cmd**.
2. Turn off OBS’s built-in stream delay. Use SDR and 48 kHz stereo AAC. For NVIDIA at **1080p60**, choose **NVIDIA NVENC H.264**. H.264 also supports **1664×936** and **1536×864** at 30 or 60 fps.
3. Use **Tools → DelayShift - Copy dock URL**. Paste it into **Docks → Custom Browser Docks**, name it **DelayShift** and click **Apply**. Keep this URL private. Upgrading from 0.6.x? Refresh your existing dock.
4. Set **5 seconds** and run the offline test. To use your own video, open **Hold video** while offline, set your options and click **Choose video…**. Short clips loop. DelayShift uses up to the first ten minutes.
5. Try a safe test stream and watch the receiving player. Verify every output before a tournament. A stream’s first frames, including after a reconnect, can go live before delay applies.

### Testing and limits

In a simulated two-minute delay with a reconnecting destination, the healthy stream played through the click and returned to live after 122.5 seconds. The previous build returned in 0.5 seconds and skipped the queue. Timing varies with keyframes and player latency.

This is an unsigned Windows beta. Testing used simulated OBS outputs, decoded media, browser controls and local installer file operations. A real Windows install, WinGet, hardware encoding and live Twitch delivery still need validation. Enhanced Broadcasting and multiple destinations remain experimental.

[Full guide and troubleshooting](https://github.com/SqueezeMeDeep/DelayShift#install) · [Report an issue](https://github.com/SqueezeMeDeep/DelayShift/issues)
