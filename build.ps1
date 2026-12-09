$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
npm install --no-audit --no-fund
if ($LASTEXITCODE -ne 0) { throw 'npm install failed' }
npm test
if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
npm run tauri -- build --bundles nsis
if ($LASTEXITCODE -ne 0) { throw 'Capture build failed' }
