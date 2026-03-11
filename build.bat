@echo off
setlocal

set VCPKG_ROOT=%USERPROFILE%\vcpkg
set CMAKE="C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

if not exist build mkdir build

echo --- Configuring ---
%CMAKE% -S . -B build ^
  -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake" ^
  -DVCPKG_TARGET_TRIPLET=x64-windows

if errorlevel 1 (
    echo Configure failed
    exit /b 1
)

echo --- Building ---
%CMAKE% --build build --config Debug

if errorlevel 1 (
    echo Build failed
    exit /b 1
)

echo --- Done ---
endlocal
