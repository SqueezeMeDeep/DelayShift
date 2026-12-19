# DelayShift for OBS Studio

**Add, adjust, or end a stream delay without stopping your broadcast.** Set a delay from 1 to 600 seconds. While the buffer fills, viewers see a countdown or a video you choose. Your OBS preview stays live.

**Enhanced Broadcasting is not required.** You can use a standard OBS stream with one H.264 video output. Aitum is optional too.

**Streaming at 1080p60 on an NVIDIA GPU?** Choose **NVIDIA NVENC H.264** in OBS and set the output to **1920×1080 at 60 fps**. For a custom clip, choose **1080p60** under **Single output · H.264**. This beta supports HEVC only at 1440p60 and does not support AV1.

**New in 0.6.1** · The built-in countdown and custom videos now work at **936p (1664×936)** and **864p (1536×864)** at **30 or 60 fps**.

[Download the Windows x64 beta](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.6.1/DelayShift-0.6.1-Windows-x64.zip) · [Release notes](https://github.com/SqueezeMeDeep/DelayShift/releases/tag/v0.6.1) · [Report a problem](https://github.com/SqueezeMeDeep/DelayShift/issues)

**0.6.1 beta** · Windows x64 · OBS Studio 33.0.x · GPL-2.0-or-later

## What viewers see

Imagine you're chatting before a match and want a two-minute delay for gameplay.

1. **Start Delay** with 120 seconds selected. At the next usable keyframe, DelayShift begins saving your outgoing video and audio in memory. Viewers may briefly see a silent standby screen first.
2. **While the buffer fills**, viewers see a two-minute countdown. Choose your own 30-second video instead and it plays four times. The dock tracks the remaining time without placing numbers over your clip.
3. **During the match**, viewers see the gameplay from roughly two minutes earlier, plus the platform's normal latency. Keep playing and switching scenes as usual.
4. **End Delay** after the match. The plugin plays the queued footage through about half a second past the click, then skips ahead at a live keyframe. Wait for **Live** before signing off. With a two-minute delay, this can take roughly two minutes.

**End Delay during the first fill** cancels the fill and returns at a keyframe. **Update Delay** adds only the extra time when you increase the target. Reducing the target skips some footage. Audio and video can take a keyframe interval to settle.

> **Test before going live.** DelayShift discovers outputs after they start. Initial frames, newly connected destinations and reconnects can go live before delay applies. Never rely on the plugin to hide sensitive information. Stopping OBS streaming discards queued material.

## Install

1. Check **Help → About** in OBS. This build targets OBS Studio **33.0.x for Windows x64**. Close OBS completely.
2. Open [Releases](https://github.com/SqueezeMeDeep/DelayShift/releases) and download **DelayShift-0.6.1-Windows-x64.zip** under **Assets**. GitHub's source archives require a separate build.
3. Right-click the ZIP and choose **Extract All**. Open the extracted folder. For standard OBS, right-click **Install-OBS33.cmd** and select **Run as administrator**. For portable OBS, run **Portable-Only.cmd** and enter the folder containing `bin\64bit\obs64.exe`.
4. Wait for the success message, then launch OBS normally. Under **Settings → Advanced**, turn off OBS's built-in **Stream Delay**. Under **Settings → Audio**, select **48 kHz** and **Stereo**. Use AAC audio and a supported SDR video format.
5. Select **Tools → DelayShift - Copy dock URL**. Open **Docks → Custom Browser Docks**, enter `DelayShift` as the name, paste the URL, and click **Apply**. Drag the new panel where you like.

**Keep the dock URL private.** It contains the local control key. Upgrading from 0.6.0? Keep your existing dock and refresh it after installing. If it shows an older version or stays disconnected, copy a fresh URL from Tools. **Tools → DelayShift - Open controls** opens a separate browser window. Both controls use the same plugin. Opening `dock.html` directly leaves the controls disconnected.

The installer checks the copied files and moves an existing DelayShift plugin folder to a backup path it prints. The Windows build is unsigned. The installer uses the [OBS 33 Windows plugin layout](https://github.com/obsproject/obs-studio/blob/33.0.3/frontend/plugin-manager/PluginModuleLoader_Windows.cpp).

## Set up 936p or 864p

With streaming stopped, go to **Settings → Video**. Set **Output (Scaled) Resolution** to `1664x936` or `1536x864` and select **30** or **60** fps. You can leave your base canvas at its usual size. If you use **Rescale Output** under **Settings → Output**, check the final resolution sent by the encoder.

- **Built-in countdown** — Start a test stream. DelayShift detects the outgoing format automatically.
- **Your own video** — Before streaming, open **Hold video → Stream format**. Under **Single output · H.264**, pick the matching preset. For example, choose **936p60** for 1664×936 at 60 fps. [Import your video](#play-your-own-video) again whenever you change the output resolution or frame rate.

## Run a five-second test

- Use a test destination and a scene that is safe to broadcast. Start streaming in OBS. Watch the receiving channel on a second device or mute the player on your streaming PC to avoid an echo.
- Expand **Outputs**. Wait for every active track to show ready. Choose **5** seconds and press **Start Delay**.
- Watch the viewer player for the standby screen, countdown and delayed footage. Say a number or wave to check the timing. The OBS preview stays current because DelayShift changes the outgoing stream packets.
- Press **End Delay**, wait for **Live**, then stop the stream. Allow extra time for the player to catch up.

You can assign both actions in **Settings → Hotkeys** by searching for `DelayShift`. Choosing a duration saves it for the start hotkey.

## Play your own video

The built-in countdown works immediately. Custom video import uses [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) with libx264, AAC and, for 1440p HEVC, libx265. No upload or video hosting is required.

1. Install FFmpeg. One option is to run the following in Windows Terminal, then restart OBS.

   `winget install "FFmpeg (Essentials Build)"`

   Alternatively, put a trusted static `ffmpeg.exe` in the DelayShift plugin's `data` folder. [Windows build options](https://www.gyan.dev/ffmpeg/builds/).
2. With streaming stopped and delay off, expand **Hold video**. Choose the **Stream format** matching the encoded output. For Twitch Enhanced Broadcasting, pick **Enhanced · Up to 1080p60** or **Enhanced · Up to 1440p60 HEVC**.
3. Check **Include video audio** if you want the first audio track to play on every outgoing AAC track, including a VOD track. The default is muted. Leave it off for files without audio.
4. Click **Choose video…** and select a local MP4, MOV, MKV, WebM or M4V. Keep OBS open while it prepares each format. Large clips and Enhanced presets can take several minutes. **Cancel import** keeps your previous selection.
5. Wait for **Your video is ready** and repeat the five-second test. To switch back, stop streaming, open **Hold video** and select **Remove clip and use countdown**. Your original file stays untouched.

The importer fits the whole picture inside the output, adds black bars where needed and uses up to the first ten minutes. Playback starts from the beginning when the buffer starts filling. It loops as needed and cuts back to the stream when the delay is ready. Choose material you have permission to broadcast.

## Compatibility and limits

| Setting | Supported in this beta |
| --- | --- |
| Output | OBS RTMP service outputs, including multiple compatible destinations. Local recording alone won't activate the controls. |
| Landscape H.264 | 1280×720, **1536×864**, **1664×936**, 1920×1080 or 2560×1440 at 30 or 60 fps |
| Vertical H.264 | 720×1280 or 1080×1920 at 30 or 60 fps |
| Smaller H.264 tracks | 852×480, 854×480, 640×360 and 284×160 at 30 fps |
| HEVC | 2560×1440 at 60 fps |
| Enhanced presets | 1080p60 and 720p60 H.264 plus the four smaller tracks above. The 1440p preset also prepares 1440p60 HEVC. Actual track selection varies. |
| Audio | 48 kHz stereo AAC-LC, up to six tracks. Audio must keep arriving. |

Use SDR, a two-second keyframe interval and a supported encoder. AV1 and arbitrary resolution combinations are outside this build. A missing format on one detected track blocks starting the group. Enhanced Broadcasting and multiple destinations are experimental. A custom clip must be prepared for every active format in the group.

**Memory** grows with bitrate, duration and track count. At 6 Mbps, a 120-second video queue is about 90 MB before audio and overhead. Each quality has a 1 GiB queue limit. Long Enhanced imports can use several GB of disk and memory in addition to those queues. The dock reports queue usage and measured delay, excluding platform latency.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| DelayShift is missing from Tools | Confirm 64-bit OBS 33.0.x, close OBS, extract the Windows ZIP fully, and install for the right OBS copy. Start normally with third-party plugins enabled. Search the current OBS log for `[DelayShift]`. |
| The dock says Disconnected | Copy a fresh URL from Tools. Use one OBS instance and make sure local TCP port 17843 is available. |
| Start Delay is disabled | Start streaming, expand Outputs, and check the audio, codec, resolution, frame rate and built-in OBS delay. All active tracks must be healthy. |
| Missing format in clip preset | Stop streaming and reimport using the matching single-output or Enhanced preset, or switch to the countdown. |
| Import fails | Verify `ffmpeg -version` in a new terminal, restart OBS, check disk space and try a local H.264 MP4 with audio unchecked. |
| Stream appears unchanged | Check the receiving player. The OBS preview and a local recording can stay live. |
| Hold only, stale audio or reconnect | Check the stream connection and encoder load. Use End Delay once the feed is healthy, or Retry End if offered. Confirm every destination before continuing. |

## Privacy, backup and removal

The dock listens on `127.0.0.1:17843`. The plugin uses your existing output and keeps its queues in RAM. Imported media, the selected filename, duration setting and dock key stay in `%LOCALAPPDATA%\DelayShift\Public`. Two cache slots allow a failed import to keep the previous selection.

Close OBS and move the installed `DelayShift` folder out of `%ProgramData%\obs-studio\plugins` or the portable `plugins` directory. Restore a backup by moving it back there under the name `DelayShift`. Remove the dock in OBS. To clear local selections and the key, remove the `Public` settings folder above after exiting OBS.

When [reporting an issue](https://github.com/SqueezeMeDeep/DelayShift/issues), include your OBS version, output formats and the dock status. Redact stream keys, the dock URL, private file paths and account details.

## Development

[Build and test instructions](BUILDING.md) · [Verification and known limitations](RELEASE.md) · [License](LICENSE)

DelayShift is an independent community plugin. Source code is licensed under GPL-2.0-or-later. FFmpeg is a separate dependency for importing custom media.
