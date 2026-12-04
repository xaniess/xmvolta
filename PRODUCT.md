# xmvolta / lūtera

Personal, free, local Windows utility. First support WH-1000XM5; no companion app, paid services, or firmware updates. Product name: xmvolta.

## Visual direction
Distinct amber identity, not a copy of Varispeed. Obsidian #171411, smoked glass #2D241B, amber #D48A35, honey #F4C478, ivory #F5E9D6. Silver/chrome as secondary material. Warm light, legible controls, disciplined spacing, consistent type, no copper, no em dashes, no numbered feature cards. Accent colors should not be the sole status indicator. Follow the shared lutera_product_guidelines.md from xaniess/varispeed. Main window and compact tray controls: source selection first, ANC and ambient control, then actual onboard settings. Clearly label unsupported features.

## Updater (full app milestone, not in CLI)
Port the UX and release pattern from https://github.com/xaniess/varispeed (src/updater.js, src/updater.css, tests/updater.test.mjs, .github/workflows/release.yml, release prep script). Tauri 2 updater, stable GitHub Releases latest.json feed for this app's own repository, signed NSIS installers, separate new key pair. Keep private key/password in CI secrets and public key in release config. Check at startup in official installed builds, persistent Updates control near header, installed/available versions, release notes, progress, explicit download and install, retry and release history. Development builds report update checks unavailable; no fake success. Release sidecar cleanly before installer runs. Verify wrong-key and modified-payload rejection, offline handling and version upgrade on real Windows. Tauri payload signatures are not Authenticode signing. Never point this app to Varispeed's feed or reuse its private key.

## Development gates
0.0.1: real XM5 source switching, readback, calls, ownership, timings. 0.1.0: Tauri UI, system tray, hotkeys, verified device settings, signed app updater. 0.2.0: refine manual overrides and native switching UX; no custom automatic engine unless evidence justifies it. 1.0.0: polished installer, documented coverage and license attribution. No hardware claims based solely on mocks. No automatic retries during calls; no disconnect fallback without explicit consent. Native audio source switching preferred; release current stream or selective reconnect only as separately validated fallbacks.

## Hardware evidence from 0.0.1 (2026-12-03)
User confirmed audible switching both ways; successful reply 50/54 ms and readback 283/267 ms, both slots remained connected. Pin on/off confirmed. Intermittent preflight and device-list reads failed; later recovered. Inactive media pauses after roughly 3 seconds (cause unverified). Battery reported 76% then 9% in separate screenshots; actual charge unverified. 0.0.2 adds bounded read retries and diagnostics, not a transport or playback-resume fix.

## Hardware evidence from 0.0.2 (2026-12-03)
Native switching continues after release; user confirms. Switch replies 194/46 ms, verified 374/247 ms; second switch also incurred a failed 10,787 ms preflight then a 59 ms recovered read. Keep native behavior as default; no automatic media resumption or persistent audio streams. 0.0.3 isolates focused reads and reports total latency, but the transport-level root cause is unverified.

## Hardware evidence from v0.0.3 (2026-12-03)
Five of five source transfers verified, totals 879, 224, 573, 245, 206 ms. One recovered list read failure. Initialization 3848 ms. User confirmed automatic switching continued after release. v0.1.0 desktop integration is not yet Windows-compiled or hardware-tested.

## v0.1.1 design revision

Large state-driven dithered listening field, asymmetric source-first layout, optional animation, clear hardware EQ naming, and xmvolta branding. No audio capture or fake spectrum. Five hardware bands plus Clear Bass stay unchanged. A separate optional 15-band Windows software EQ is deferred; it would not apply to iPhone playback. Native bridge unchanged. Windows compilation, hardware validation, and signed release remain outstanding.
