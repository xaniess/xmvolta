# Release workflow

No remote repository or signing keys were created for this source delivery. Use a new repository under your own account. Push the source (not build output), then run the Windows build workflow to get an unsigned installer artifact from GitHub Actions. After checking the installer, configure signed releases separately.

The signed workflow follows the Varispeed pattern: separate updater keys, NSIS, `latest.json` from this repository's GitHub Releases, startup check, manual install, notes, progress, retry, release history. The public key and release endpoint are injected at build time; there is no Varispeed feed fallback. Private keys must never be committed. Updater signatures authenticate payloads; they are not Windows Authenticode signing.

1. Generate a new keypair with `npm run tauri -- signer generate -w <private-key-path-outside-repo>` (keep the private file offline). Keep the password safe.
2. Configure repository Actions variable `TAURI_UPDATER_PUBKEY` with the generated public key contents. Configure Actions secrets `TAURI_SIGNING_PRIVATE_KEY` with the private key contents, `TAURI_SIGNING_PRIVATE_KEY_PASSWORD` with its password.
3. Align versions in package.json, src-tauri/Cargo.toml, src-tauri/tauri.conf.json. Create tag `v0.1.1` only when ready; the release workflow builds a draft with signed payload and latest.json. Review the files then publish the draft as a stable release.
4. Install the signed NSIS installer, not the unsigned CI artifact. Validate an upgrade to a later signed tag, offline behavior, corrupted-payload rejection, and wrong-key rejection. Verify app and bridge both exit before installer replacement.

Do not reuse Varispeed's private key or repository endpoint. No test of the real signing or publishing pipeline has happened yet. `build.ps1` intentionally makes unsigned local test installers.

Historical CLI and desktop archives v0.0.1 through v0.1.0 are prereleases, excluded from the stable updater feed. v0.1.1 is the first intended signed release. The historical v0.1.0 Git snapshot preserves its original workflows under historical-ci/ to prevent them running. The attached original ZIPs are unmodified.
