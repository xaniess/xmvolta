# Historical implementation notes

Archived from the previous README. Status statements below describe earlier development, not the current release.

<p align="center"><img src="assets/xmvolta-wordmark.svg" alt="xmvolta. / lūtera" width="720"></p>

Free, local, open-source headphone control utility for Sony WH-1000XM5 (over-ear). Not affiliated with Sony.

**[Download the latest signed Windows installer](https://github.com/xaniess/xmvolta/releases/latest)**

## What's new in 0.1.2

- Passive source refreshes no longer mark all controls busy or rebuild unchanged source rows. A failed read marks the last confirmed list stale and prevents source selection until recovery.
- Auto switch active and playback locked are explicitly distinguished.
- Compact switches the same window into a draggable, always-on-top quick controller. Expand restores the previous full size.
- Optional amplitude-reactive listening field reads the Windows default XM5 output's peak level via Core Audio when a computer owns playback. No microphone, PCM capture, media upload, or audio stream injection. Phone audio retains state animation because it is not available to Windows. Renamed/non-default outputs may not be metered.
- Horizontal overscroll is disabled; vertical scrolling is retained.

Windows build and physical validation of these changes are pending.

## Build the desktop application

Windows 10/11 x64, CMake, Git, Visual Studio 2022 C++ Build Tools with Windows SDK (already used successfully for the CLI), Node.js 22, Rust stable MSVC toolchain, and WebView2 Runtime are required. Node and Rust may already be installed from Varispeed development. Check `node --version`, `npm --version`, `cargo --version`. If missing:

```powershell
winget install --id OpenJS.NodeJS.LTS -e
winget install --id Rustlang.Rustup -e
```

Open a new PowerShell window after installation. If Rust is new, run `rustup default stable-x86_64-pc-windows-msvc`.

Extract the ZIP, open PowerShell in this folder, and run:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

This fetches the pinned SonyBridge source, compiles the C++ bridge, installs npm dependencies, runs tests and builds the Tauri Windows NSIS installer. It does not publish anything. Installer location: `src-tauri\target\release\bundle\nsis\`. You may also run `src-tauri\target\release\lutera-xmvolta.exe` directly from its build directory if the sidecar is present next to it. Do not move the executable separately from the bridge. The CI workflow also builds an unsigned installer artifact on Windows; it has not yet run in a repository.

## What changed in 0.1.1

The main visual is a procedural, animated, pixel-dithered listening field with a larger asymmetric layout and less card framing. It responds to verified playback ownership, read noise mode and confirmed custom EQ values. It is not a real-time audio spectrum, and no microphone, PCM capture or audio loopback is used. Motion is throttled to about 13 frames per second, can be disabled, respects reduced motion on startup, and is suspended when the field is outside the viewport or window visibility is reported as hidden. Actual Windows CPU and memory use have not been measured. The hardware EQ remains five bands plus Clear Bass. A separate 15-band Windows software EQ is deliberately deferred.

The application and installer name are updated; the internal application identifier, bridge executable name and saved preset storage keys are retained for compatibility. The native Bluetooth source and protocol logic are unchanged from 0.1.0. Updater configuration still requires a separate repository and signing keys.

## First use

1. Quit the CLI prototype and close Sound Connect on the iPhone. Keep both devices paired and connected; enable Sony multipoint in Sound Connect first.
2. Open the app. It attempts to connect to the one attached WH-1000XM5. If needed, press Connect.
3. Test source selection both ways and confirm audible handoff. Readback measures ownership, not actual audible latency. Test the global switch shortcut (Ctrl+Alt+J initially), and the tray menu. Close hides the window; tray Quit exits. Manual Release disables automatic reconnection until Connect or tray Refresh is used.
4. Read each hardware section before making changes. Controls remain disabled until an appropriate GET response is obtained. The hardware EQ sliders are staged locally; Apply writes them to the headset. Saved presets are local, not extra hardware slots. Re-read settings if they were changed in Sound Connect or on the headphone. Test one setting at a time, compare to Sound Connect, and restore your preferred settings.
5. Playback locking changes persistent headphone state; unlock it when done if you prefer native multipoint. No deliberate media playback, forced disconnects, automatic playback engine or firmware operations are implemented.

The foreground source list refreshes every eight seconds. It is not polled while the window is hidden/minimized. Writes are never automatically retried. Explicit source switches validate a fresh device list and verify readback. Read failures are retried once for the focused multipoint queries. Three consecutive visible list failures release the link for later reconnection. The upstream synchronous transport and timeout behavior are still present. The bridge process is serialized and has a 35-second outer request deadline, not a latency promise. Settings reads are explicit to avoid delaying the core connection path. There is no background media player.

## Feature coverage and validation

- Hardware-confirmed in previous CLI only: Sony V2, Table 2 device list, playback ownership, source handoff both directions, lock on/off. v0.0.3: 5/5 switches at 879, 224, 573, 245, 206 ms total, median 245 ms. Native automatic switching persisted after release.
- Implemented but not yet hardware-tested in this desktop app: persistent bridge, source UI, tray, global shortcut, battery, ANC/ambient/voice focus, 5-band hardware EQ and Clear Bass, EQ off, local custom presets, DSEE Extreme, Speak-to-Chat, wearing pause, power off when removed, connection quality and touch panel enable/disable. Firmware and codec reads in diagnostics. Generic touch slot discovered by reported name, not hardcoded. Optional reads can fail; controls remain unavailable.
- Not implemented: adaptive sound profiles, 360 Reality Audio personalization, touch gesture/button remapping, firmware updates, changing multipoint enable state (use Sound Connect), automatic media resume, arbitrary models, or every Sony mobile-app feature. No background resource measurements yet. No full Windows build, real tray/hotkey validation or signed update round trip yet.
- Local verification for 0.1.1: six Node tests, JS parse checks and Chromium UI smoke test with simulated device responses (source switching, ambient state, paused motion, unsigned updater state, narrow layout, release). Native C++ source is unchanged from 0.1.0. These do not validate actual Bluetooth or Windows packaging. No mock data is built into the app.

## Releases and updater

See RELEASES.md. Dev/unsigned builds display an honest unavailable state for signed updates. The updater is independent of Sony firmware.

## Architecture

Tauri 2 / vanilla JS frontend, Rust command allowlist, C++20 bridge compiled using pinned MIT SonyBridge revision `d0ecd561ebf6f1cb87ffbf29528107b2221724d5`. The proven focused reads from v0.0.3 are compiled into a generated copy of the upstream implementation. The bridge uses line-delimited JSON over private child pipes, no listening port. Tauri invokes only the allowed command names and argument forms. The Windows executable is packaged with its bridge and upstream license. No telemetry or cloud service is required; signed app update checks contact the project's public release feed only.

References: [SonyBridge](https://github.com/AmitRajput-Dev/SonyBridge), [XM5-specific client](https://github.com/android205/SonyHeadphonesClientXM5), [Varispeed](https://github.com/xaniess/varispeed). SonyBridge and the XM5-specific client are MIT. Build includes the SonyBridge license; the additional setting formats were independently implemented using the XM5 client as a protocol reference. See NOTICE.md.
