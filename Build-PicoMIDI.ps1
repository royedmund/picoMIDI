$ErrorActionPreference = 'Stop'
$path = wsl.exe --exec wslpath -a -u (Join-Path $PSScriptRoot 'build.sh')
if ($LASTEXITCODE -ne 0) { throw 'Cannot resolve the WSL build path' }
wsl.exe --exec bash $path
if ($LASTEXITCODE -ne 0) { throw 'picoMIDI build failed' }
