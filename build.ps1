$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
foreach ($cmd in @('git','cmake','node','npm','cargo')) { if (-not (Get-Command $cmd -ErrorAction SilentlyContinue)) { throw "Missing $cmd. See README for installation commands." } }
& ./scripts/build-native.ps1
npm install --no-audit --no-fund
if ($LASTEXITCODE -ne 0) { throw 'npm install failed' }
npm test
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
npm run tauri -- build
if ($LASTEXITCODE -ne 0) { throw 'Desktop build failed' }
cargo test --release --manifest-path src-tauri/Cargo.toml --bin lutera-xmvolta window_fit_tests
if ($LASTEXITCODE -ne 0) { throw 'Window geometry tests failed' }
Write-Host 'Installer: src-tauri/target/release/bundle/nsis/'
