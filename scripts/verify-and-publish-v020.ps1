$ErrorActionPreference = 'Stop'
$tag = 'v0.2.0'
$repo = $env:GITHUB_REPOSITORY
if ($repo -ne 'xaniess/xmvolta' -or $env:GITHUB_REF -ne 'refs/heads/main') { throw 'Unexpected release context.' }
$releaseText = gh release view $tag --repo $repo --json isDraft,isPrerelease,assets,tagName
if ($LASTEXITCODE -ne 0) { throw 'Cannot read draft release.' }
$release = $releaseText | ConvertFrom-Json
if (!$release.isDraft -or $release.isPrerelease -or $release.tagName -ne $tag) { throw 'Expected a stable draft.' }
$installer = 'xmvolta_0.2.0_x64-setup.exe'
$sig = "$installer.sig"
foreach ($name in @($installer,$sig,'latest.json')) {
 if (@($release.assets | Where-Object { $_.name -eq $name -and $_.size -gt 0 }).Count -ne 1) { throw "Missing or empty asset: $name" }
}
$dest = Join-Path $env:RUNNER_TEMP 'xmvolta-v020-verify'
New-Item -ItemType Directory -Force $dest | Out-Null
gh release download $tag --repo $repo --dir $dest --pattern $installer --pattern $sig --pattern latest.json --clobber
if ($LASTEXITCODE -ne 0) { throw 'Could not retrieve draft assets.' }
$manifest = Get-Content (Join-Path $dest 'latest.json') -Raw | ConvertFrom-Json
if ($manifest.version -ne '0.2.0') { throw 'Incorrect updater manifest version.' }
$entry = $manifest.platforms.'windows-x86_64'
$expected = "https://github.com/$repo/releases/download/$tag/$installer"
if (!$entry -or $entry.url -ne $expected -or !$entry.signature) { throw 'Incorrect Windows updater entry.' }
$sigText = (Get-Content (Join-Path $dest $sig) -Raw).Trim()
if ($entry.signature.Trim() -ne $sigText) { throw 'Updater signature does not match release asset.' }
$local = Join-Path 'src-tauri/target/release/bundle/nsis' $installer
if (!(Test-Path $local)) { throw 'Local installer missing.' }
if ((Get-FileHash $local -Algorithm SHA256).Hash -ne (Get-FileHash (Join-Path $dest $installer) -Algorithm SHA256).Hash) { throw 'Uploaded installer differs from local build.' }
$localSig = "$local.sig"
if (!(Test-Path $localSig) -or (Get-Content $localSig -Raw).Trim() -ne $sigText) { throw 'Uploaded signature differs from local build.' }
$hash = (Get-FileHash $local -Algorithm SHA256).Hash.ToLowerInvariant()
$checksum = Join-Path $dest 'SHA256SUMS.txt'
"$hash  $installer" | Set-Content $checksum -Encoding ascii
gh release upload $tag $checksum --repo $repo --clobber
if ($LASTEXITCODE -ne 0) { throw 'Checksum upload failed.' }
gh release edit $tag --repo $repo --draft=false --latest
if ($LASTEXITCODE -ne 0) { throw 'Publishing failed.' }
Write-Host "Published $tag with verified asset consistency."
