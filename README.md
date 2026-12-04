# XM5 Windows proof of concept 0.0.3

Source-only experimental build, not a tested Windows binary. No UI, installer, updater, telemetry, automatic switching, firmware operations, or device disconnection. The `release` command closes only the proprietary control socket. The prototype links SonyBridge at the audited revision d0ecd561ebf6f1cb87ffbf29528107b2221724d5 (MIT); retain its license and notices when distributing. New code is a project scaffold, with final licensing to be selected before publication.

## Changes in 0.0.3
Native automatic switching continues with the control socket released (confirmed by user). Leave native multipoint in charge. This build splits device-list and playback-lock reads from the full settings refresh, using the cached capability list for this connection. A switch performs a fresh device read before writing and a separate device read after writing. Read attempts reduced to two; failures never authorize writes and writes are never automatically retried. Timing includes preflight and total. UTF-8 console output requested for device names. No changes to transport timeouts, notification handling, or playback behavior yet. A generated local copy of the pinned MIT upstream Headphones class adds two read methods; original upstream checkout is not modified.

## Targeted regression test
Compare five alternating manual switches (including after a 30-second idle period) against 0.0.2. Record total, preflight, reply and readback, and any audible delay. A failure is still a failure even if the second read succeeds; save the exact error. Check pin on/off only if desired, and restore the original state. Run release and confirm native automatic switching remains intact. This revision has not been compiled on Windows or hardware tested; no claim of resolving the transport failure.

## Build
Windows 10/11 x64, Git, CMake 3.24+, Visual Studio 2022 Build Tools with Desktop development with C++ and Windows SDK. Build requires network access to GitHub for pinned upstream sources. From the extracted directory, run `powershell -ExecutionPolicy Bypass -File .\build.ps1` (process-only policy). Then run `.\build\Release\xm5-poc.exe`.

## First test
1. Enable multipoint using Sound Connect; connect the iPhone and PC normally. Close Sound Connect if it owns the control channel. Start playing audio on the phone.
2. Run `discover`, then `open <headset MAC>` using the WH-1000XM5 entry. `info`, `capabilities`, `devices` are read-only. Save diagnostics locally; they can contain Bluetooth addresses and names, so redact these before sharing publicly.
3. Start media on Windows as well; ensure the headphones are the Windows output. Run `switch <Windows source MAC>` using the source address from `devices` (not the headset address). Note actual audible output. Then run `switch <iPhone source MAC>` while the phone has an active stream. Repeat 20 times each direction if supported. Test idle destination and calls separately. Do not use during a critical call.
4. Optionally test `pin on`, then `pin off` to restore normal auto-switching, only if the previous state was off. If originally on, restore on. `release` closes the control channel; check that Sound Connect can regain control. `quit` exits.

## Evidence
Command reply time is not audible handoff latency. Readback is a separate observation; no success is inferred merely from an ACK. A failed read or absent device list is unknown, not proof of unsupported hardware. If a switch fails, do not blindly send another opcode or toggle multipoint; capture the result. No automatic fallback implemented. If a read hangs, exit the process and reconnect via normal Bluetooth controls if necessary.

## Planned product
See PRODUCT.md for the amber design and signed update requirements. The proof of concept is intentionally separate from the full product. Do not claim working hardware support until it passes on the physical XM5. After validation, evaluate the existing Sony Device Center SDK as the long-term backend rather than porting the protocol wholesale.
