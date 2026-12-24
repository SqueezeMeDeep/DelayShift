# Building DelayShift

Use Linux with Python 3.10 or later, Zig 0.14.1, g++, GNU binutils, DejaVu Sans Bold and FFmpeg with drawtext, libx264, libx265 and AAC. The DLL targets 64-bit Windows. No OBS import libraries are required. Set ZIG for both the DLL build and packaging step. The source ZIP contains the build inputs. Generated countdowns and Windows binaries are excluded from Git.

```bash
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install ziglang==0.14.1 playwright
export ZIG="$(python3 -c 'import pathlib,ziglang; print(pathlib.Path(ziglang.__file__).parent/"zig")')"
python3 -m playwright install chromium
python3 tools/clocks.py
bash tools/build.sh
bash tests/suite.sh
python3 tests/dock.py
python3 tools/package.py
```

Packaging compiles the Windows GUI installer from `tools/setup.cpp`, its application manifest and a generated list of fixed output names, lengths and SHA-256 digests. It appends the same DLL, dock and 19 clocks as the ZIP and verifies every embedded member. The installer offers the separate WinGet package for FFmpeg.

The countdown generator skips existing complete files. Remove the generated `media` directory before rebuilding with a different design. Set `JOBS=1` for limited CPUs. The generator uses 602 closed GOPs for each output format, including two seconds of standby and 600 seconds of countdown.

The suite builds native Linux harnesses, substitutes OBS and platform calls, and exercises the actual C++ queue and packet callback. FFmpeg decodes output samples and compares the 360-frame transition test against a reference. The dock test uses Playwright with a simulated local service. To run it inside the suite, point `CHROMIUM` at a Chromium executable. Optionally run `python3 tests/startup.py /path/to/OBS/bin/64bit` to check the exports of a local OBS 33.0.3 release.

`tests/regressions.py` combines the OBS stubs with `tests/destinations.cpp` for missing audio tracks, output retries, stalled destinations and confirmation checks. `tests/timing.cpp` verifies prepared AAC packet order and 3,204 End Delay clicks at different points in recovery from a frame gap. These tests run in the suite.

## Release checks

- Extract the Windows ZIP from `dist` on a clean Windows x64 machine. Run the standard installer and verify the two Tools entries. Check a portable installation separately.
- Stream a safe clock and audio signal to a test destination. Confirm five seconds, increase to 30 seconds, reduce to 10 and end. Compare the receiving player with the OBS preview, allowing for player latency.
- Import a short clip with and without audio, check the loop, restart OBS and check the selection. Cancel a replacement import. Restore the countdown. Try a missing file and an unsupported OBS output.
- Switch a 1080p60 clip to 936p60 via Advanced Output rescaling. Verify automatic preparation, restart OBS and check reuse. Switch on Enhanced Broadcasting and compare the reported tracks with actual outputs. Start a delay during conversion and confirm the next hold plays the video.
- Verify each Enhanced quality separately. Check A/V sync, VOD audio, reconnection and memory under load. Treat any unexpected live frames as a reason to stop testing with private material.
- Publish the setup EXE, Windows ZIP, both SHA-256 checksums and release notes together. The manual GitHub Actions workflow builds and tests first. Its publish option is off by default.

## Release note template

For every release, update [RELEASE.md](RELEASE.md) and use its contents as the GitHub release description. Keep these five headings in order. Start with a direct installer link, the version, supported OBS and Windows versions, and signing status. Replace the prompts below with changes since the previous tag. If a section has no changes, say so in one line.

~~~markdown
## ✨ What's New

- Describe a new feature and where streamers can find it.

## 🐛 Bug Fixes

- Describe the symptom, when it happened and what changed. Include only verified fixes.

## ⚡ Improvements

- Explain what works better for existing users and which settings carry over.

## ⚠️ Known Issues

- List remaining limitations, workarounds and anything that still needs live testing.

## 📥 Installation Instructions

1. Link the installer for this tag and explain how to upgrade.
2. Give first-time setup steps and a quick way to check the installation.
~~~

The manual GitHub Actions workflow passes `RELEASE.md` to `gh release create` with `--notes-file`. Keep the file ready to publish.

Before publishing, preview the Markdown, verify that each download matches the tag and check all uploaded files against the local SHA-256 checksums. Keep existing release tags and downloads intact when correcting notes.

## Implementation

`src/plugin.cpp` discovers service outputs, coordinates changes and registers two hotkeys. `src/return.hpp` coordinates grouped and separate returns to live. `bridge.hpp` wraps the OBS 33 packet callback and encoder metadata. `engine.hpp` buffers encoded pictures and AAC access units, waits for decodable cuts and checks packet age. `media.hpp` builds FFmpeg arguments and validates prepared files. `video.hpp` owns the Windows file dialog, cancellable conversion and local cache. `control.hpp` serves the private loopback dock.

`src/detection.hpp` reads OBS settings on the frontend thread. `src/adapt.hpp` checks actual encoders and attaches prepared groups only when idle. `src/background.hpp` and `src/variants.hpp` prepare or reload extra qualities in a worker. The cache retains the original slot layout. A validated extra uses a separate size marker. `tests/automatic.py` uses the OBS stubs with real FFmpeg conversions and checks the handoff.

The regression cases in `tests/group.py` compare a 120-second queued feed against its source clock with a healthy, reconnecting and newly joined peer. `tests/edits.py` exercises FFmpeg looping, the timer, gain and the local preview. `tests/installer.cpp` tests filesystem staging and rollback in a disposable directory. Run it only in a fresh temporary folder, as the suite does. Windows UAC, the actual installer, WinGet, OBS and service delivery need a separate Windows test.

The integration depends on the Windows x64 packet layout and reference-count convention in [libobs 33.0.3](https://github.com/obsproject/obs-studio/tree/33.0.3/libobs). Recheck both before changing the version gate. The current build checks the host API at load time. Offline tests cannot establish service compatibility.
