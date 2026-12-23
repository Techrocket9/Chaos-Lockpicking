@echo off
rem Sets up MSVC (x64) and the unpacked CUDA 13.3.1 toolkit for this cmd session only.
call "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" >NUL
set CUDA_PATH=%USERPROFILE%\cuda\13.3.1
set PATH=%CUDA_PATH%\bin;%CUDA_PATH%\bin\x64;%PATH%
