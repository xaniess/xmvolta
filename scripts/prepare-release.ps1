$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
if (!$env:TAURI_UPDATER_PUBKEY -or !$env:TAURI_SIGNING_PRIVATE_KEY) { throw 'Configure a new updater public and private key for this repository.' }
$v = (Get-Content src-tauri/tauri.conf.json -Raw | ConvertFrom-Json).version
$packageVersion = (Get-Content package.json -Raw | ConvertFrom-Json).version
$cargoText = Get-Content src-tauri/Cargo.toml -Raw
$cargoMatch = [regex]::Match($cargoText, '(?m)^[ \t]*version[ \t]*=[ \t]*"([^"\r\n]+)"[ \t]*\r?
$cfg = @{ bundle=@{createUpdaterArtifacts=$true}; plugins=@{updater=@{pubkey=$env:TAURI_UPDATER_PUBKEY.Trim();endpoints=@("https://github.com/$env:GITHUB_REPOSITORY/releases/latest/download/latest.json");windows=@{installMode='passive'}}}}
$cfg | ConvertTo-Json -Depth 10 | Set-Content src-tauri/tauri.release.conf.json -Encoding utf8
)
if (!$cargoMatch.Success) { throw 'Cannot find Cargo package version.' }
$cargoVersion = $cargoMatch.Groups[1].Value
if ($env:GITHUB_REF_NAME -ne "v$v") { throw "Release tag '$env:GITHUB_REF_NAME' must match v$v." }
if ($packageVersion -ne $v) { throw "package.json version '$packageVersion' must match $v." }
if ($cargoVersion -ne $v) { throw "Cargo.toml version '$cargoVersion' must match $v." }
Write-Host "Release version verified: $v."
$cfg = @{ bundle=@{createUpdaterArtifacts=$true}; plugins=@{updater=@{pubkey=$env:TAURI_UPDATER_PUBKEY.Trim();endpoints=@("https://github.com/$env:GITHUB_REPOSITORY/releases/latest/download/latest.json");windows=@{installMode='passive'}}}}
$cfg | ConvertTo-Json -Depth 10 | Set-Content src-tauri/tauri.release.conf.json -Encoding utf8
