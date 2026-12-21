## DelayShift 0.7.1 beta for OBS Studio

Add, change or end a **1–600 second stream delay** without disconnecting. For a Fortnite match, set **120** and press **Start Delay**. Viewers see a countdown or your own highlights for two minutes, then delayed gameplay. Your OBS preview stays live. After the match, press **End Delay** and wait for **Live** before you stop streaming.

**Enhanced Broadcasting is not required.** A regular OBS stream works. Aitum is optional. For NVIDIA at 1080p60, use **NVIDIA NVENC H.264**. H.264 also supports 936p and 864p at 30 or 60 fps.

### [Download DelayShift for Windows](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.1/DelayShift-0.7.1-Setup-x64.exe)

Most people only need **DelayShift-0.7.1-Setup-x64.exe**. You can skip the ZIP, checksum and source code files. This beta is unsigned. Only approve the installation if you trust the file you downloaded from this repository.

### Install on Windows

[Follow the guide with a picture of the controls](https://github.com/SqueezeMeDeep/DelayShift#install) · [Portable OBS ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.1/DelayShift-0.7.1-Windows-x64.zip)

**Already have DelayShift?** Close OBS, run the new installer, reopen OBS and refresh your existing panel. Look for **DelayShift 0.7.1** at the bottom. If it says **Disconnected**, repeat steps 5 and 6 using the existing row.

1. **Check your OBS version.** Open OBS and click **Help → About**. Look for **33.0.x** (for example, **33.0.3**) on 64-bit Windows. Close OBS completely.
2. **Run the installer.** Open your **Downloads** folder and double-click **DelayShift-0.7.1-Setup-x64.exe**. Windows asks for administrator permission to install the plugin.
3. **Choose whether to install FFmpeg.** Click **No** to use the built-in countdown or if you already have FFmpeg. Click **Yes** if you want to play your own video and need FFmpeg. You can add it later.
4. **Reopen OBS.** Go to **Settings → Advanced**. Find **Stream Delay**, uncheck **Enable**, then click **Apply** and **OK**.
5. **Copy the link for the controls.** At the top of OBS, click **Tools → DelayShift - Copy dock URL**. This copies a private link. Keep it to yourself.
6. **Add the panel.** Open **Docks → Custom Browser Docks…**. In an empty row, type `DelayShift` under **Dock Name**. Click the **URL** box next to it and press **Ctrl + V** to paste. Click **Apply**, then **Close**. Drag the new panel where you want it in OBS.
7. **Test without going live.** Leave streaming off. Click the large number, press **Ctrl + A**, type **5**, then click **Run offline test**. In about 15 seconds, look for **Offline test passed**. This checks the delay using a sample clock on your PC.

**Offline** and a gray **Start Delay** button are normal while you’re offline. [Try a test stream](https://github.com/SqueezeMeDeep/DelayShift#check-a-five-second-delay-on-a-test-stream) before your first match. To use a video, open **Hold video** while offline and click **Choose video…**. Short clips loop. [See video settings](https://github.com/SqueezeMeDeep/DelayShift#play-your-own-video).

### Six fixes in this release

1. **End Delay keeps the end of the match.** Once delayed playback has started, pressing End while a dropped frame is being handled plays through the queue. Ending during the first countdown still cancels it.
2. **A stalled stream no longer has to hold up the others.** During End Delay, choose **Finish healthy streams…** to let working destinations finish. Confirming discards the stalled queues and keeps those streams on standby. You decide when to bring them back.
3. **The Start hotkey can’t accidentally shorten an active delay.** Editing the number keeps the current delay in place. Shortening it requires **Update Delay** and confirmation.
4. **Clip audio plays in order.** Corrected a timing error that could repeat or skip small pieces of audio in a custom video.
5. **Each audio track gets checked.** A working second track can no longer hide a missing main track. The panel identifies which track needs attention.
6. **DelayShift retries a stream when its format becomes supported.** If a destination has no delay protection, the panel warns **May be live**. Check every destination after a reconnect.

### Testing and limits

**Before a tournament**, use a scene and microphone that are safe to broadcast. First frames and reconnects can reach viewers live before DelayShift takes over. Wait for **Delayed** on every destination. Stopping the stream early discards queued footage.

Automated tests covered 3,204 simulated End Delay clicks during frame gaps, custom clip audio, reconnects, multiple destinations, all 19 countdown formats, the browser controls and installer file operations. A Windows installation, hardware NVENC and live Twitch delivery still need testing. Enhanced Broadcasting and multiple destinations remain experimental.

[Troubleshooting](https://github.com/SqueezeMeDeep/DelayShift#troubleshooting) · [Report a problem](https://github.com/SqueezeMeDeep/DelayShift/issues)
