<p align="center">
  <img src="assets/xmvolta-wordmark.svg" width="760" alt="xmvolta.">
</p>

<h3 align="center">Your headphones, your desktop.</h3>

<p align="center">Switch between your phone and PC, shape your sound, and keep your Sony WH-1000XM5 controls within reach.</p>

<p align="center">
  <a href="https://github.com/xaniess/xmvolta/releases/latest"><strong>Download for Windows</strong></a>
  &nbsp; · &nbsp;
  <a href="https://github.com/xaniess/xmvolta/releases">Release history</a>
  &nbsp; · &nbsp;
  <a href="https://github.com/xaniess/xmvolta/issues">Report an issue</a>
</p>

<p align="center"><sub>Windows 10/11 · 64-bit · WH-1000XM5 · Free and open source</sub></p>

<p align="center">
  <img src="assets/xmvolta-full.webp" width="900" alt="xmvolta full controller with two connected sample devices and an illuminated amber listening field">
</p>
<p align="center"><sub>Full controller Â· v0.2.0 Â· Sample device state</sub></p>

## Stay in control

| | |
| :--- | :--- |
| **Switch sources** | Choose your connected laptop or phone. Lock playback to one source or return to Sony's automatic switching. |
| **Make it yours** | Adjust noise cancellation, ambient sound and the headphone equalizer. Save EQ presets for later. |
| **Keep it close** | A fixed-size, always-on-top compact controller, a system tray menu and a configurable keyboard shortcut. |
| **Listen in light** | A dithered amber listening field responds to the Windows headphone output level when available. |

No account. No subscription. No cloud audio processing.

<p align="center">
  <img src="assets/xmvolta-compact.webp" width="370" alt="xmvolta fixed-size compact controller with Laptop and iPhone sample sources">
</p>
<p align="center"><sub>Compact mode Â· v0.2.0 Â· Sample device state</sub></p>

## Get started

1. [Download the latest installer](https://github.com/xaniess/xmvolta/releases/latest) and open the release asset ending in `-setup.exe`.
2. Pair your WH-1000XM5 with Windows. For two-device switching, enable multipoint in Sony Sound Connect and connect both devices.
3. Open xmvolta. Use the central switch control or choose a connected device. Read hardware settings before adjusting them.

Already installed an official release? Open **Updates** inside xmvolta to check for signed updates.

> Windows SmartScreen may flag unfamiliar installers because xmvolta does not have a Windows Authenticode certificate. Only download from this repository's official releases. Scan the installer with Windows Security if you are unsure. App updates are separately authenticated by Tauri's updater signatures.

## A few things to know

Currently built for the **Sony WH-1000XM5 over-ear headphones**. Other Sony models are not supported yet. Glass effects depend on Windows settings and version. The listening field uses Windows audio amplitude when available; phone audio and unavailable meters use a state animation instead. xmvolta is a headphone controller, not a media player or Sony firmware updater.

<details>
<summary>For developers</summary>

[Build from source](docs/BUILD.md) · [Design decisions](DESIGN_DECISIONS.md) · [Release workflow](RELEASES.md) · [Upstream notices](NOTICE.md)

Built with Tauri, Rust and the C++ [SonyBridge](https://github.com/AmitRajput-Dev/SonyBridge) library. Thanks to SonyBridge and [SonyHeadphonesClientXM5](https://github.com/android205/SonyHeadphonesClientXM5) for their open-source work.

</details>

<p align="center"><sub>lūtera<br>Independent project. Not affiliated with Sony.</sub></p>
