# DelayShift for OBS Studio

**Add, adjust, or end a stream delay without stopping your broadcast.** Set a delay from 1 to 600 seconds. While the buffer fills, viewers see a countdown or a video you choose. Your OBS preview stays live.

**Enhanced Broadcasting is not required.** You can use a standard OBS stream with one H.264 video output. Aitum is optional too.

**Streaming at 1080p60 on an NVIDIA GPU?** Choose **NVIDIA NVENC H.264** in OBS and set the output to **1920×1080 at 60 fps**. For a custom clip, choose **1080p60** under **Single output · H.264**. This beta supports HEVC only at 1440p60 and does not support AV1.

**New in 0.7.0** · Run a test without broadcasting, preview a highlight reel, add a timer in your team color and set the clip volume. DelayShift can rebuild a reconnected stream while other destinations keep their queued footage.

[Windows setup](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Setup-x64.exe) · [Windows ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Windows-x64.zip) · [Release notes](https://github.com/SqueezeMeDeep/DelayShift/releases/tag/v0.7.0) · [Report a problem](https://github.com/SqueezeMeDeep/DelayShift/issues)

**0.7.0 beta** · Windows x64 · OBS Studio 33.0.x · GPL-2.0-or-later

## What viewers see

Imagine you're chatting before a match and want a two-minute delay for gameplay.

1. **Start Delay** with 120 seconds selected. At the next usable keyframe, DelayShift begins saving your outgoing video and audio in memory. Viewers may briefly see a silent standby screen first.
2. **While the buffer fills**, viewers see a two-minute countdown. Choose your own 30-second video instead and it plays four times. The dock tracks the remaining time. An optional timer can also appear on the clip.
3. **During the match**, viewers see the gameplay from roughly two minutes earlier, plus the platform's normal latency. Keep playing and switching scenes as usual.
4. **End Delay** after the match. The plugin plays the queued footage through about half a second past the click, then skips ahead at a live keyframe. Wait for **Live** before signing off. With a two-minute delay, this can take roughly two minutes.

**End Delay during the first fill** cancels the fill and returns at a keyframe. **Update Delay** adds only the extra time when you increase the target. Reducing the target skips some footage. Audio and video can take a keyframe interval to settle.

> **Test before going live.** DelayShift discovers outputs after they start. Initial frames, newly connected destinations and reconnects can go live before delay applies. Never rely on the plugin to hide sensitive information. Stopping OBS streaming discards queued material.

## Install

1. Check **Help → About** for OBS Studio **33.0.x on Windows x64**. Close OBS completely.
2. Run [DelayShift-0.7.0-Setup-x64.exe](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Setup-x64.exe). Approve the Windows administrator prompt for the plugin. If you want to import clips, the installer offers to install FFmpeg via WinGet. You can skip this if you already have FFmpeg or only want the countdown.
3. Open OBS normally. Turn off **Settings → Advanced → Stream Delay**. Use **Settings → Audio → 48 kHz, Stereo**, AAC audio, SDR and a supported video format.
4. Select **Tools → DelayShift - Copy dock URL**. Open **Docks → Custom Browser Docks**, enter `DelayShift` as the name, paste the URL and click **Apply**. Keep this URL private. It contains the local control key.
5. Set **5 seconds** and click **Run offline test**. The plugin runs a sample clock through its delay engine, plays four seconds behind live and then drains the queue. A five-second test takes about 15 seconds. No video leaves your computer. The test ends if streaming starts.

**Upgrading from 0.6.x?** Close OBS, install, then refresh your existing dock. Check that it shows 0.7.0. If disconnected, copy a fresh URL from Tools. Your saved clip still works. Reimport it to create a preview or change its sound and timer.

**Portable or manual installation** · Download [the Windows ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.0/DelayShift-0.7.0-Windows-x64.zip) and choose **Extract All**. For portable OBS run **Portable-Only.cmd** and enter the folder containing `bin\64bit\obs64.exe`. For standard OBS right-click **Install-OBS33.cmd** and select **Run as administrator**. Follow steps 3–5 above. Opening `dock.html` directly leaves the controls disconnected.

The Windows files are unsigned. Both installers stage and verify the plugin files and keep the previous plugin folder as `DelayShift-backup-…` under the installation root. Keep this until you have tested the new build. The included source code and GitHub source archives require a build.

## Controls during a match

- **Start Delay** adds the selected time. **Changing** means the engine is waiting for a clean cut. **Buffering** means the queue is filling. Wait for **Delayed** on all destinations before relying on the delay.
- **Update Delay** can add more time. Reducing the target skips footage and asks for confirmation in the dock. The Start hotkey uses the saved value directly.
- **End Delay** lets healthy delayed feeds finish the queued action. A feed still in its initial fill cancels that fill. A recovering feed can show standby while the others finish. If the connection drops or the stream clock restarts, the affected feed rebuilds from a new keyframe. It cannot recover lost packets.
- **Emergency return to live** asks for confirmation and discards the queues on every destination. Video returns at a live keyframe when the feed is healthy. Your current game and microphone can reach viewers. Use this only if skipping the queued footage is intentional.
- **Preferences** saves four quick delays (1–600 seconds) in this browser dock. Defaults are 30, 60, 120 and 180 seconds. The optional update check reads public GitHub releases, including betas, without installing anything.

## Set up 936p or 864p

With streaming stopped, go to **Settings → Video**. Set **Output (Scaled) Resolution** to `1664x936` or `1536x864` and select **30** or **60** fps. You can leave your base canvas at its usual size. If you use **Rescale Output** under **Settings → Output**, check the final resolution sent by the encoder.

- **Built-in countdown** — Start a test stream. DelayShift detects the outgoing format automatically.
- **Your own video** — Before streaming, open **Hold video → Stream format**. Under **Single output · H.264**, pick the matching preset. For example, choose **936p60** for 1664×936 at 60 fps. [Import your video](#play-your-own-video) again whenever you change the output resolution or frame rate.

## Check a five-second delay on a test stream

- Use a test destination and a scene that is safe to broadcast. Start streaming in OBS. Watch the receiving channel on a second device or mute the player on your streaming PC to avoid an echo.
- Expand **Outputs**. Wait for every active track to show ready. Choose **5** seconds and press **Start Delay**.
- Watch the viewer player for the standby screen, countdown and delayed footage. Say a number or wave to check the timing. The OBS preview stays current because DelayShift changes the outgoing stream packets.
- Press **End Delay**, wait for **Live**, then stop the stream. Allow extra time for the player to catch up.

You can assign both actions in **Settings → Hotkeys** by searching for `DelayShift`. Choosing a duration saves it for the start hotkey.

## Play your own video

The countdown is built in. To import video, install [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) using Setup or run `winget install --id Gyan.FFmpeg --exact --source winget`. Restart OBS after installation. A trusted static `ffmpeg.exe` in the plugin’s `data` folder also works. Use a build with libx264, AAC, drawtext and libx265 for HEVC.

1. Stop streaming, set your desired delay and open **Hold video**. **Auto** starts with the OBS output resolution and frame rate assuming H.264, then remembers a single detected output for this session. Check the displayed format. For encoder rescaling, HEVC or Enhanced Broadcasting, select the matching preset manually if needed.
2. Optionally choose a countdown corner and color. DelayShift renders the timer for the selected duration during import, so it can loop a short clip underneath a continuous timer. The timer needs Arial Bold. For a different delay, reimport, or leave the timer off to use the clip at any duration.
3. Check **Include video audio** and set **Clip volume** to 0–100%. The first audio track plays on all outgoing AAC tracks, including VOD. Zero mutes the clip. Leave audio off for silent videos.
4. Click **Choose video…** and choose an MP4, MOV, MKV, WebM or M4V you have permission to use. The first ten minutes are eligible. With the overlay on, the prepared video lasts exactly the selected delay. Enhanced presets and long timers can take several minutes. Keep OBS open. **Cancel import** retains your previous selection.
5. Click **Preview clip in player** to open up to 30 seconds of the prepared video in your default MP4 player. Close the player before streaming. To change volume or timer settings, apply them before choosing the video again.

**Automatic fallback** · A supported output uses the silent countdown if a clip is unavailable, if its prepared format is missing or if a rendered timer no longer matches. For Enhanced Broadcasting the whole output switches together to keep its qualities consistent. The saved video stays selected for its matching format. You can select **Remove clip and use countdown** while offline to clear prepared copies. Your original file stays untouched.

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

Use SDR, a two-second keyframe interval and a supported encoder. AV1 and arbitrary resolution combinations are outside this build. A track without a supported built-in countdown still blocks the group. Enhanced Broadcasting and multiple destinations are experimental. Every active format needs a matching clip to play custom video.

**Memory** grows with bitrate, duration and track count. At 6 Mbps, a 120-second video queue is about 90 MB before audio and overhead. Each quality has a 1 GiB queue limit. Long Enhanced imports can use several GB of disk and memory in addition to those queues. The dock reports queue usage and measured delay, excluding platform latency.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| DelayShift is missing from Tools | Confirm 64-bit OBS 33.0.x, close OBS, extract the Windows ZIP fully, and install for the right OBS copy. Start normally with third-party plugins enabled. Search the current OBS log for `[DelayShift]`. |
| The dock says Disconnected | Copy a fresh URL from Tools. Use one OBS instance and make sure local TCP port 17843 is available. |
| Start Delay is disabled | Start streaming, expand Outputs, and check the audio, codec, resolution, frame rate and built-in OBS delay. All active tracks must be healthy. |
| Countdown appears instead of my video | Stop streaming and reimport using the matching single-output or Enhanced preset, or switch to the countdown. |
| Import fails | Verify `ffmpeg -version` in a new terminal, restart OBS, check disk space and try a local H.264 MP4 with audio unchecked. |
| Stream appears unchanged | Check the receiving player. The OBS preview and a local recording can stay live. |
| Hold only, stale audio or reconnect | Check the stream connection and encoder load. Wait for the affected feed to refill. If necessary, use End Delay once healthy. Emergency return discards queued footage. Confirm every destination before continuing. |

## Privacy, backup and removal

The dock listens on `127.0.0.1:17843`. The plugin uses your existing output and keeps its queues in RAM. Imported media, the selected filename, duration setting and dock key stay in `%LOCALAPPDATA%\DelayShift\Public`. Two cache slots allow a failed import to keep the previous selection. They can contain video, audio and preview files. Presets and update preferences are saved in the dock’s local storage. Automatic checks are off by default. Manual or enabled checks contact api.github.com and send no clip, dock key or stream settings.

Close OBS and move the installed `DelayShift` folder out of `%ProgramData%\obs-studio\plugins` or the portable `plugins` directory. Restore a backup by moving it back there under the name `DelayShift`. Remove the dock in OBS. To clear local selections and the key, remove the `Public` settings folder above after exiting OBS.

When [reporting an issue](https://github.com/SqueezeMeDeep/DelayShift/issues), include your OBS version, output formats and the dock status. Redact stream keys, the dock URL, private file paths and account details.

## Development

[Build and test instructions](BUILDING.md) · [Verification and known limitations](RELEASE.md) · [License](LICENSE)

DelayShift is an independent community plugin. Source code is licensed under GPL-2.0-or-later. FFmpeg is a separate dependency for importing custom media.
