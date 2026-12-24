## DelayShift 0.7.2 beta for OBS Studio

Add, change or end a **1–600 second stream delay** without disconnecting. For a Fortnite match, set **120** and press **Start Delay**. Viewers see a countdown or your own highlights for two minutes, then delayed gameplay. Your OBS preview stays live. After the match, press **End Delay** and wait for **Live** before you stop streaming.

**Enhanced Broadcasting is not required.** A regular OBS stream works. Aitum is optional. For NVIDIA at 1080p60, use **NVIDIA NVENC H.264**. H.264 also supports 936p and 864p at 30 or 60 fps.

### [Download DelayShift for Windows](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.2/DelayShift-0.7.2-Setup-x64.exe)

Most people only need **DelayShift-0.7.2-Setup-x64.exe**. You can skip the ZIP, checksum and source code files. This beta is unsigned. Only approve installation if you trust the source of the file.

### Install on Windows

[Follow the guide with a picture of the controls](https://github.com/SqueezeMeDeep/DelayShift#install) · [Portable OBS ZIP](https://github.com/SqueezeMeDeep/DelayShift/releases/download/v0.7.2/DelayShift-0.7.2-Windows-x64.zip)

**Already have DelayShift?** Close OBS, run the new installer, reopen OBS and refresh your existing panel. Look for **DelayShift 0.7.2** at the bottom. If it says **Disconnected**, repeat steps 5 and 6 using the existing row.

1. **Check your OBS version.** Open OBS and click **Help → About**. Look for **33.0.x** (for example, **33.0.3**) on 64-bit Windows. Close OBS completely.
2. **Run the installer.** Open your **Downloads** folder and double-click **DelayShift-0.7.2-Setup-x64.exe**. Windows asks for administrator permission to install the plugin.
3. **Choose whether to install FFmpeg.** Click **No** to use the built-in countdown or if you already have FFmpeg. Click **Yes** if you want to play your own video and need FFmpeg. You can add it later.
4. **Reopen OBS.** Go to **Settings → Advanced**. Find **Stream Delay**, uncheck **Enable**, then click **Apply** and **OK**.
5. **Copy the link for the controls.** At the top of OBS, click **Tools → DelayShift - Copy dock URL**. This copies a private link. Keep it to yourself.
6. **Add the panel.** Open **Docks → Custom Browser Docks…**. In an empty row, type `DelayShift` under **Dock Name**. Click the **URL** box next to it and press **Ctrl + V** to paste. Click **Apply**, then **Close**. Drag the new panel where you want it in OBS.
7. **Test without going live.** Leave streaming off. Click the large number, press **Ctrl + A**, type **5**, then click **Run offline test**. In about 15 seconds, look for **Offline test passed**. This checks the delay using a sample clock on your PC.

**Offline** and a gray **Start Delay** button are normal while you’re offline. [Try a test stream](https://github.com/SqueezeMeDeep/DelayShift#check-a-five-second-delay-on-a-test-stream) before your first match. To use a video, open **Hold video** while offline and click **Choose video…**. Short clips loop. [See video settings](https://github.com/SqueezeMeDeep/DelayShift#play-your-own-video).

### Automatic video preparation

- Open **Hold video → Choose video…** while offline. DelayShift reads the OBS profile and prepares the clip locally. The stream format menu is gone.
- Standard output detection includes Advanced Output rescaling and supported HEVC settings. With Enhanced Broadcasting, DelayShift prepares common qualities ahead of time and checks the actual tracks when you go live.
- Existing saved clips work too. If a quality is missing, DelayShift builds it from the saved copy and remembers it. Wait for preparation to finish, or start with the built-in countdown. A video that finishes during a delay is available for the next one.
- The dock explains when a timer duration differs, a format is unsupported or preparation needs a retry. You can cancel conversion and keep your saved clip.

### Testing and limits

**Before a tournament**, use a scene and microphone that are safe to broadcast. First frames and reconnects can reach viewers live before DelayShift takes over. Wait for **Delayed** on every destination. Stopping the stream early discards queued footage.

Tests include all 19 output formats, simulated OBS profile changes, real FFmpeg conversion and playback checks, cancellation, retries, cached clips, grouped tracks, dock controls and installer file operations. A Windows installation, hardware NVENC and live Twitch delivery still need testing. Enhanced Broadcasting and multiple destinations remain experimental.

[Troubleshooting](https://github.com/SqueezeMeDeep/DelayShift#troubleshooting) · [Report a problem](https://github.com/SqueezeMeDeep/DelayShift/issues)
