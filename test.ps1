$ErrorActionPreference = 'Stop'
$cmake = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
$ctest = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe'
$build = 'C:\Users\azmcl\Documents\raytracer\build'

& $ctest --test-dir $build -C Debug --output-on-failure
