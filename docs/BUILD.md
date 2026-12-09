# Build xmvolta

Windows 10/11 x64, WebView2, Git, CMake, Visual Studio 2022 C++ Build Tools with Windows SDK, Node.js 22 and the stable Rust MSVC toolchain are required.

Clone the repository, then run from its root in PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

The script builds the pinned C++ SonyBridge sidecar, installs frontend dependencies, runs tests and packages the Tauri app. Output: `src-tauri/target/release/bundle/nsis/`. Development installers are unsigned and do not use the signed updater. Never move the executable away from its sidecar.

See [release workflow](../RELEASES.md), [design decisions](../DESIGN_DECISIONS.md), [upstream notices](../NOTICE.md) and [historical notes](legacy-implementation-notes.md).

## Scope and limitations

Sony WH-1000XM5 only. The app does not play media or update headset firmware. Multipoint must be enabled in Sony Sound Connect first. Source ownership readback is not a measurement of audible handoff latency. Settings are read before writes, and unsupported or unread controls remain unavailable. Audio visualization uses a Windows endpoint peak meter, not PCM capture, a spectrum analyzer or phone audio. Windows controls Acrylic behavior. Call Clarity, other Sony models and Linux are not included.

The Bluetooth protocol implementation is unchanged by v0.2.0's visual overhaul.
