# xmvolta v0.2.0 design decisions

Selected 2026-12-08. Approved compact glass study and final selector screenshot are the visual authority. The chosen type pairing is EB Garamond (display), Space Grotesk (interface), DM Mono (technical). This supersedes the earlier Lora and Instrument Sans exploration. Fontsource packages are bundled through Vite, not requested from a remote service at runtime. Exact dependency versions and license notices must be checked before release.

The enclosure is smoked optical glass, with directional edge highlights, restrained cool silver and internal amber illumination. A luminous dotted ribbon is the focal subject. The central circular action switches headphone sources, not media playback. Source buttons flank it; auto/lock state is explicit. Compact and full views share one control connection. Retain hardware ANC, EQ, presets, settings, diagnostics, tray, shortcuts and signed updater.

This implementation branch uses an opaque glass approximation, not a verified native Windows blur or transparency effect. No actual desktop wallpaper is sampled. No playback queue, track controls, software EQ, Call Clarity or Linux work is included. The ribbon responds to scalar Windows endpoint amplitude if available, otherwise it is state artwork. Do not claim spectrum or iPhone audio analysis.

Release gate: test actual native window appearance and compact DPI, focus, source switching, lock and auto, quiet polling, settings and updater before tagging v0.2.0. Preserve v0.1.2 and existing signing key. Version numbers remain at 0.1.2 until the release is approved.

## Native enclosure experiment

User tested the frontend build and reported that the glass was still inside a conventional rectangular application window. The requested direction is the native window itself as the glass object, with no simulated wallpaper or external native title bar. Test frameless transparent Tauri window with Acrylic, integrated minimize/maximize/hide, draggable header, fixed footer and an inner scroll surface. Compact target 370 x 455 logical pixels, subject to actual DPI and content testing. Windows controls material availability and native corner rounding, so this experiment may not reproduce the reference's exact large-radius refraction. No claim of verified translucency until a real Windows screenshot confirms it. Preserve the first design build for comparison. Call Clarity remains deferred.

## Native build feedback: material and responsiveness
Remove the opaque canvas and screen blend, use transparent alpha dots with quiet but legible idle state. Reduce dead space above and below the listening field. Keep custom window icons optically balanced. Reduce resize IPC churn, suspend visualizer drawing during resize bursts, and resume after layout settles. Apply the compact layout immediately; clamp expansion to the active monitor work area with DPI-aware size and taskbar bounds. Acrylic remains enabled; native compositor performance is unverified. Do not claim improved frame rate before hardware comparison.

## Final compact and native silhouette polish

User approved the refined interface and requested actual rounded corners, one non-resizable compact size and circular rather than oval listening-field controls. The Win32 rounded region uses a 20 logical pixel corner radius matching CSS; refresh on native resize and DPI change and remove the region when maximized. This is actual native clipping, but the interaction with Acrylic and border appearance requires testing on the user's machine. Full mode remains resizable. Compact targets 390 x 480 logical pixels with native resizing disabled; screen fitting takes priority on exceptionally small work areas. Keep an internal scroll fallback rather than silently clipping controls. Long device labels and status text have bounded display space and full text available as a tooltip. No other layout or functionality changes.

## v0.2.0 release decision

User requested reverting the native rounded region after it introduced visible unwanted window chrome. Remove Win32 region clipping and restore the previous 9px CSS glass edge. Keep fixed compact dimensions (390 x 480 logical pixels, monitor fitting fallback), non-resizable compact mode, equal 32px circular controls, and screen-aware expansion. Native window remains frameless and uses Acrylic. True large-radius native clipping is deferred by user choice. Release version is 0.2.0. Preserve all previously accepted visual changes and XM5-only behavior.
