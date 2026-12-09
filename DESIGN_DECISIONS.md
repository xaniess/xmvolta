# xmvolta v0.2.0 design decisions

Selected 2026-12-08. Approved compact glass study and final selector screenshot are the visual authority. The chosen type pairing is EB Garamond (display), Space Grotesk (interface), DM Mono (technical). This supersedes the earlier Lora and Instrument Sans exploration. Fontsource packages are bundled through Vite, not requested from a remote service at runtime. Exact dependency versions and license notices must be checked before release.

The enclosure is smoked optical glass, with directional edge highlights, restrained cool silver and internal amber illumination. A luminous dotted ribbon is the focal subject. The central circular action switches headphone sources, not media playback. Source buttons flank it; auto/lock state is explicit. Compact and full views share one control connection. Retain hardware ANC, EQ, presets, settings, diagnostics, tray, shortcuts and signed updater.

This implementation branch uses an opaque glass approximation, not a verified native Windows blur or transparency effect. No actual desktop wallpaper is sampled. No playback queue, track controls, software EQ, Call Clarity or Linux work is included. The ribbon responds to scalar Windows endpoint amplitude if available, otherwise it is state artwork. Do not claim spectrum or iPhone audio analysis.

Release gate: test actual native window appearance and compact DPI, focus, source switching, lock and auto, quiet polling, settings and updater before tagging v0.2.0. Preserve v0.1.2 and existing signing key. Version numbers remain at 0.1.2 until the release is approved.
