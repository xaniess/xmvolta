$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { throw 'CMake configure failed' }
cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
Write-Host 'Run .\build\Release\xm5-poc.exe'
