$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
cmake -S native -B native/build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { throw 'Native configuration failed' }
cmake --build native/build --config Release
if ($LASTEXITCODE -ne 0) { throw 'Native build failed' }
New-Item -ItemType Directory -Force src-tauri/binaries,src-tauri/licenses | Out-Null
Copy-Item native/build/Release/xm5-bridge.exe src-tauri/binaries/xm5-bridge-x86_64-pc-windows-msvc.exe -Force
Copy-Item native/build/licenses/SonyBridge/LICENSE src-tauri/licenses/SonyBridge-LICENSE.txt -Force
