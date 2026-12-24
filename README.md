# DelayShift for OBS Studio

Add **1 to 600 seconds of delay** without stopping your stream. For example, go live and chat, turn on a two-minute delay for a Fortnite match, then let viewers see the end of the game before you go back to live. While the delay builds, viewers see a countdown or [your own video](#play-your-own-video).

**Windows 64-bit · OBS Studio 33.0.x · 0.7.3 beta**

**Enhanced Broadcasting is not required.** A regular OBS stream works. Aitum is optional.

## Install

### [Download DelayShift for Windows](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.3/DelayShift-0.7.3-Setup-x64.exe)

Most people only need **DelayShift-0.7.3-Setup-x64.exe**. You can skip the ZIP, checksum and source code files. This beta is unsigned. Only approve installation if you trust the source of the file.

**Already have DelayShift?** Close OBS, run the new installer, reopen OBS and refresh your existing panel. Look for **DelayShift 0.7.3** at the bottom. If it says **Disconnected**, repeat steps 5 and 6 using the existing row.

1. **Check your OBS version.** Open OBS and click **Help → About**. Look for **33.0.x** (for example, **33.0.3**) on 64-bit Windows. Close OBS completely.
2. **Run the installer.** Open your **Downloads** folder and double-click **DelayShift-0.7.3-Setup-x64.exe**. Windows asks for administrator permission to install the plugin.
3. **Choose whether to install FFmpeg.** Click **No** to use the built-in countdown or if you already have FFmpeg. Click **Yes** if you want to play your own video and need FFmpeg. You can add it later.
4. **Reopen OBS.** Go to **Settings → Advanced**. Find **Stream Delay**, uncheck **Enable**, then click **Apply** and **OK**.
5. **Copy the link for the controls.** At the top of OBS, click **Tools → DelayShift - Copy dock URL**. This copies a private link. Keep it to yourself.
6. **Add the panel.** Open **Docks → Custom Browser Docks…**. In an empty row, type `DelayShift` under **Dock Name**. Click the **URL** box next to it and press **Ctrl + V** to paste. Click **Apply**, then **Close**. Drag the new panel where you want it in OBS.
7. **Test without going live.** Leave streaming off. Click the large number, press **Ctrl + A**, type **5**, then click **Run offline test**. In about 15 seconds, look for **Offline test passed**. This checks the delay using a sample clock on your PC.

**Your panel should look like this.** The panel is called a *dock* in OBS. **Offline** and a grayed-out **Start Delay** button are normal until you start streaming.

<img src="DelayShift-Dock.png" width="320" alt="The DelayShift panel in Offline mode, with the delay set to 5 seconds and Run offline test below Start Delay and End Delay.">

<details>
<summary>Using portable OBS or installing manually?</summary>

Download the [Windows ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.3/DelayShift-0.7.3-Windows-x64.zip), right-click it, select **Extract All** and open the extracted folder. Close OBS first.

- **Portable OBS** — Double-click **Portable-Only.cmd**. Paste the path to the OBS folder containing `bin\64bit\obs64.exe` and press **Enter**.
- **Standard OBS** — Right-click **Install-OBS33.cmd** and choose **Run as administrator**.

Continue at step 4. Opening `dock.html` directly leaves the controls disconnected. Both installers check the plugin files and save the previous plugin folder as `DelayShift-backup-…` under the installation root. Keep your backup until you’ve tested the update.

</details>

[Try your first test stream](#check-a-five-second-delay-on-a-test-stream) · [Add your video](#play-your-own-video) · [Get help](#troubleshooting) · [What changed in 0.7.3](RELEASE.md)

## What viewers see

Imagine you're chatting before a match and want a two-minute delay for gameplay.

1. **Start Delay** with 120 seconds selected. At the next usable keyframe, DelayShift begins saving your outgoing video and audio in memory. Viewers may briefly see a silent standby screen first.
2. **While the buffer fills**, viewers see a two-minute countdown. Choose your own 30-second video instead and it plays four times. The dock tracks the remaining time. An optional timer can also appear on the clip.
3. **During the match**, viewers see the gameplay from roughly two minutes earlier, plus the platform's normal latency. Keep playing and switching scenes as usual.
4. **End Delay** after the match. The plugin plays the queued footage through about half a second past the click, then skips ahead at a live keyframe. Wait for **Live** before signing off. With a two-minute delay, this can take roughly two minutes.

**End Delay during the first fill** cancels the fill and returns at a keyframe. **Update Delay** adds only the extra time when you increase the target. Reducing the target skips some footage. Audio and video can take a keyframe interval to settle.

> **Test before going live.** DelayShift discovers outputs after they start. Initial frames, newly connected destinations and reconnects can go live before delay applies. Never rely on the plugin to hide sensitive information. Stopping OBS streaming discards queued material.

## Controls during a match

- **Start Delay** adds the selected time. **Changing** means the engine is waiting for a clean cut. **Buffering** means the queue is filling. Wait for **Delayed** on all destinations before relying on the delay.
- **Update Delay** can add more time. Reducing the target skips footage and asks for confirmation in the dock. The Start hotkey only starts an inactive delay. Use the dock to change a running delay.
- **End Delay** lets healthy delayed feeds finish the queued action. A feed still in its initial fill cancels that fill. A recovering feed can show standby while the others finish. If the connection drops or the stream clock restarts, the affected feed rebuilds from a new keyframe. It cannot recover lost packets.
- **Finish healthy streams…** appears during End Delay if a separate destination stalls. Wait for it to reconnect, or confirm to let the healthy streams finish. This discards the stalled streams’ queues and holds those streams on silent standby while attached.
- **Return recovered streams to live…** asks for confirmation before showing your current gameplay and microphone on recovered streams. You can also start a new delay once all streams are ready.
- **Emergency return to live…** skips queued footage after confirmation. Healthy streams can show your current game and microphone at their next keyframe. Stalled streams stay on standby. An output marked **May be live** has no delay protection.
- **Preferences** saves four quick delays (1–600 seconds) in this browser dock. Defaults are 30, 60, 120 and 180 seconds. Enable **Notify me about new releases** here to check GitHub when the dock opens and at most once every 24 hours. Checks include betas and wait while OBS streams, records, prepares video or runs a delay or test.
- **Check for updates** works even when notifications are off. Dismiss a notice to skip just that release. Select **Download** to get the Windows installer, then close OBS before running it. Nothing installs automatically.

## Stream settings

**Streaming at 1080p60 on an NVIDIA GPU?** Choose **NVIDIA NVENC H.264**, **1920×1080** and **60 fps** in OBS. DelayShift reads those settings when you choose a video. Use **Settings → Audio → 48 kHz, Stereo**, AAC audio, SDR video and a two-second keyframe interval. This beta supports HEVC only at 1440p60.

## Set up 936p or 864p

With streaming stopped, go to **Settings → Video**. Set **Output (Scaled) Resolution** to `1664x936` or `1536x864` and select **30** or **60** fps. You can leave your base canvas at its usual size. If you use **Rescale Output** under **Settings → Output**, check the final resolution sent by the encoder.

- **Built-in countdown** — Start a test stream. DelayShift detects the outgoing format automatically.
- **Your own video** — Open **Hold video** and look for the new resolution under **From OBS**. [Choose a video](#play-your-own-video) or wait for DelayShift to adapt your saved clip.

## Check a five-second delay on a test stream

- Use a test destination and a scene that is safe to broadcast. Start streaming in OBS. Watch the receiving channel on a second device or mute the player on your streaming PC to avoid an echo.
- Expand **Outputs**. Wait for every active track to show ready. Choose **5** seconds and press **Start Delay**. Wait for **Delayed** on each destination.
- Watch the viewer player for the standby screen, countdown and delayed footage. Say a number or wave to check the timing. The OBS preview stays current because DelayShift changes the outgoing stream packets.
- Press **End Delay**, wait for **Live**, then stop the stream. Allow extra time for the player to catch up.

You can assign both actions in **Settings → Hotkeys** by searching for `DelayShift`. Choose a duration while the delay is off to save it for the Start hotkey.

## Play your own video

The countdown is built in. To import video, install [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) using Setup or run `winget install --id Gyan.FFmpeg --exact --source winget`. Restart OBS after installation. A trusted static `ffmpeg.exe` in the plugin’s `data` folder also works. Use a build with libx264, AAC, drawtext and libx265 for HEVC.

1. Stop streaming, set your delay and open **Hold video**. **From OBS** shows the output resolution, frame rate and codec or the expected Enhanced Broadcasting qualities. DelayShift reads the active profile, including Advanced Output rescaling. Your OBS settings stay unchanged.
2. Optionally choose a countdown corner and color. DelayShift renders the timer for the selected duration during import, so it can loop a short clip underneath a continuous timer. The timer needs Arial Bold. For a different delay, reimport, or leave the timer off to use the clip at any duration.
3. Check **Include video audio** and set **Clip volume** to 0–100%. The first audio track plays on all outgoing AAC tracks, including VOD. Zero mutes the clip. Leave audio off for silent videos.
4. Click **Choose video…** and choose an MP4, MOV, MKV, WebM or M4V you have permission to use. The first ten minutes are eligible. With the overlay on, the prepared video lasts exactly the selected delay. Preparing multiple qualities or a long timer can take several minutes. Keep OBS open and wait for **Ready** before streaming, especially when replacing a clip. Going live during a replacement cancels the replacement. **Cancel import** retains your previous selection.
5. Click **Preview clip in player** to open up to 30 seconds of the prepared video in your default MP4 player. Close the player before streaming. To change volume or timer settings, apply them before choosing the video again.

**When you go live** DelayShift checks the actual outputs. Twitch can request additional qualities with Enhanced Broadcasting. If a supported quality is missing, the dock shows which copy it is preparing. Wait for the notice to clear before pressing **Start Delay** to use your video. Starting sooner uses the silent countdown on the affected output. All qualities on that output switch together between delays. A running hold never changes to the newly prepared video halfway through.

**Already have a clip?** DelayShift can use an existing prepared clip from 0.7.1. It builds missing copies locally with FFmpeg and saves them for later streams. Scaling up a smaller copy cannot recover detail. For best quality after switching to a larger output, choose your original file again. **Remove clip and use countdown** clears prepared copies while offline. Your original file stays untouched.

## Compatibility and limits

| Setting | Supported in this beta |
| --- | --- |
| Output | OBS RTMP service outputs, including multiple compatible destinations. Local recording alone won't activate the controls. |
| Landscape H.264 | 1280×720, **1536×864**, **1664×936**, 1920×1080 or 2560×1440 at 30 or 60 fps |
| Vertical H.264 | 720×1280 or 1080×1920 at 30 or 60 fps |
| Smaller H.264 tracks | 852×480, 854×480, 640×360 and 284×160 at 30 fps |
| HEVC | 2560×1440 at 60 fps |
| Enhanced Broadcasting | Prepares 1080p60 and 720p60 H.264 and the four smaller tracks above. For 1440p output it also prepares 1440p60 HEVC. The final track list can vary. |
| Audio | 48 kHz stereo AAC-LC, up to six tracks. Audio must keep arriving. |

Use SDR, a two-second keyframe interval and a supported encoder. AV1 and arbitrary resolution combinations are outside this build. A track without a supported built-in countdown still blocks the group. Enhanced Broadcasting and multiple destinations are experimental. Every active format needs a matching clip to play custom video.

**Memory** grows with bitrate, duration and track count. At 6 Mbps, a 120-second video queue is about 90 MB before audio and overhead. Each quality has a 1 GiB queue limit. Long Enhanced imports can use several GB of disk and memory in addition to those queues. The dock reports queue usage and measured delay, excluding platform latency.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| DelayShift is missing from Tools | Check **Help → About** for 64-bit OBS 33.0.x. Close OBS, rerun the installer and reopen OBS. Start normally with third-party plugins enabled. Search the current OBS log for `[DelayShift]`. |
| The dock says Disconnected | Repeat steps 5 and 6 above. Replace the old URL in the existing row and click **Apply**. Use one OBS instance and make sure local TCP port 17843 is available. |
| Start Delay is disabled | This is normal offline. Use **Run offline test**. While streaming, expand **Outputs** and check each stream against [supported settings](#compatibility-and-limits). |
| Countdown appears instead of my video | Check the message above **Hold video**. Wait for conversion or use **Retry preparation** after resolving an error. If a timer is printed on the clip, match its duration or reimport with the timer off. |
| Import fails | Verify `ffmpeg -version` in a new terminal, restart OBS, check disk space and try a local H.264 MP4 with audio unchecked. |
| Stream appears unchanged | Check the receiving player. The OBS preview and a local recording can stay live. |
| Waiting for audio or stale audio | Check each outgoing audio track, including the main and VOD tracks. Use 48 kHz stereo AAC. A silent audio signal is fine as long as packets keep arriving. |
| May be live | Keep your scene and microphone safe. Check the output format and turn off OBS’s own stream delay. Wait for **Delayed** on each stream before resuming gameplay. |
| A second destination stalls while ending | Let it reconnect or use **Finish healthy streams…**. Read the confirmation before discarding stalled footage. See [controls during a match](#controls-during-a-match). |

## Privacy, backup and removal

The dock listens on `127.0.0.1:17843`. The plugin uses your existing output and keeps its queues in RAM. Imported media, the selected filename, duration setting and dock key stay in `%LOCALAPPDATA%\DelayShift\Public`. Two cache slots allow a failed import to keep the previous selection. They can contain video, audio, preview files and converted qualities. Quick delay buttons and update preferences are saved in the dock’s local storage. Automatic checks are off by default. Manual or enabled checks contact api.github.com and send no clip, dock key or stream settings.

Close OBS and move the installed `DelayShift` folder out of `%ProgramData%\obs-studio\plugins` or the portable `plugins` directory. Restore a backup by moving it back there under the name `DelayShift`. Remove the dock in OBS. To clear local selections and the key, remove the `Public` settings folder above after exiting OBS.

When [reporting an issue](https://github.com/SqueezeMeDeep/DelayShift/issues), include your OBS version, output formats and the dock status. Redact stream keys, the dock URL, private file paths and account details.

## Development

[Build and test instructions](BUILDING.md) · [Verification and known limitations](RELEASE.md) · [License](LICENSE)

DelayShift is an independent community plugin. Source code is licensed under GPL-2.0-or-later. FFmpeg is a separate dependency for importing custom media.
