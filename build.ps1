$ErrorActionPreference = 'Stop'

$cmake   = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$vcpkg   = "$env:USERPROFILE\vcpkg\scripts\buildsystems\vcpkg.cmake"
$src     = 'C:\Users\azmcl\Documents\raytracer'
$build   = 'C:\Users\azmcl\Documents\raytracer\build'

New-Item -ItemType Directory -Force -Path $build | Out-Null

Write-Host '--- Configuring ---'
& $cmake -S $src -B $build `
    "-DCMAKE_TOOLCHAIN_FILE=$vcpkg" `
    -DVCPKG_TARGET_TRIPLET=x64-windows
if ($LASTEXITCODE -ne 0) { Write-Error 'Configure failed'; exit 1 }

Write-Host '--- Building ---'
& $cmake --build $build --config Debug
if ($LASTEXITCODE -ne 0) { Write-Error 'Build failed'; exit 1 }

Write-Host '--- Done! Executable at: ---'
Get-ChildItem "$build\Debug\raytracer.exe" -ErrorAction SilentlyContinue
