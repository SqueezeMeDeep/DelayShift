## DelayShift 0.6.0 beta for OBS Studio

Add a delay when a match starts and go back to talking with chat when it ends. **DelayShift keeps your stream connected** while you start, adjust or end a delay from **1 to 600 seconds**.

With 60 seconds selected, viewers see a one-minute countdown or your own video while the plugin buffers your outgoing audio and video. Short clips loop. Your OBS preview stays live. Once the buffer fills, viewers see your stream about a minute behind. **End Delay** lets the queued action play through the click, then jumps back to live at a keyframe. Ending during the initial fill cancels it.

### Install on Windows x64

1. Close OBS Studio **33.0.x**. Download **DelayShift-0.6.0-Windows-x64.zip** from the release assets and choose **Extract All**.
2. Right-click **Install-OBS33.cmd** and choose **Run as administrator**. For portable OBS, run **Portable-Only.cmd** instead.
3. Open OBS. Disable its built-in stream delay. Use SDR, a supported H.264 or HEVC format and 48 kHz stereo AAC.
4. Select **Tools → DelayShift - Copy dock URL**. Paste it into **Docks → Custom Browser Docks**, name it **DelayShift** and select **Apply**. Keep that URL private. Replace any old dock URL.
5. Start a test stream with a safe scene. Wait until every output is ready. Try **5 seconds → Start Delay** and watch the receiving player. Select **End Delay** and wait for **Live** before stopping OBS.

### Bring your own video

The silent countdown is included. For a custom clip, install [FFmpeg for Windows](https://ffmpeg.org/download.html#build-windows) and restart OBS. With the stream stopped, expand **Hold video**, pick your stream format, decide whether to **Include video audio**, and click **Choose video…**. The first ten minutes are prepared locally. The countdown stays in the dock so the video fills the screen. Included audio plays on all outgoing AAC tracks.

[Full setup, supported formats and troubleshooting](https://github.com/SqueezeMeDeep/DelayShift#install) · [Report an issue](https://github.com/SqueezeMeDeep/DelayShift/issues)

### Beta status

The Windows DLL is unsigned. Offline tests cover delay changes, decoded video, looping, audio, the dock, and simulated streams with up to six video tracks. The Windows installer, OBS session and live Twitch delivery still need testing. Enhanced Broadcasting and multiple destinations are experimental. Initial and reconnecting frames can go live. Use a test destination before a real broadcast and keep sensitive information out of your scene.
