$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
if (!$env:TAURI_UPDATER_PUBKEY -or !$env:TAURI_SIGNING_PRIVATE_KEY) { throw 'Configure a new updater public and private key for this repository.' }
$v = (Get-Content src-tauri/tauri.conf.json -Raw | ConvertFrom-Json).version
if ($env:GITHUB_REF_NAME -ne "v$v" -or (Get-Content package.json -Raw | ConvertFrom-Json).version -ne $v -or (Get-Content src-tauri/Cargo.toml -Raw) -notmatch "(?m)^version = `"$([regex]::Escape($v))`"$") { throw 'Version or tag mismatch' }
$cfg = @{ bundle=@{createUpdaterArtifacts=$true}; plugins=@{updater=@{pubkey=$env:TAURI_UPDATER_PUBKEY.Trim();endpoints=@("https://github.com/$env:GITHUB_REPOSITORY/releases/latest/download/latest.json");windows=@{installMode='passive'}}}}
$cfg | ConvertTo-Json -Depth 10 | Set-Content src-tauri/tauri.release.conf.json -Encoding utf8
