@echo off
rem Fetch the CUDA 13.3.1 compiler, runtime and headers from NVIDIA's redistributable archives into
rem %USERPROFILE%\cuda\13.3.1 (no installer, no registry, no PATH change). SHA-256 values are from
rem https://developer.download.nvidia.com/compute/cuda/redist/redistrib_13.3.1.json
setlocal
set ROOT=%USERPROFILE%\cuda
set DST=%ROOT%\13.3.1
set BASE=https://developer.download.nvidia.com/compute/cuda/redist
if not exist %ROOT%\dl mkdir %ROOT%\dl
if not exist %DST% mkdir %DST%
cd /d %ROOT%\dl
call :get cuda_nvcc/windows-x86_64/cuda_nvcc-windows-x86_64-13.3.73-archive.zip 270214eaee58e49f8fca52a910a46afbfab227858e70897cba8afae10826280b
call :get cuda_crt/windows-x86_64/cuda_crt-windows-x86_64-13.3.73-archive.zip 9227ec7c80db10b7cb0d4ee71ed62ec7ae36e67890216413ab6f9afa35d577f0
call :get libnvvm/windows-x86_64/libnvvm-windows-x86_64-13.3.73-archive.zip ca8f11d5173ac16a166be8fafefbf9676542a097de1fce61b3f17696dffc1f27
call :get cuda_cudart/windows-x86_64/cuda_cudart-windows-x86_64-13.3.29-archive.zip 1feb7dd266813ffe8dbc24e115183a5ac35a4795c8d34aca0df85ab616b64d9c
call :get cccl/windows-x86_64/cccl-windows-x86_64-13.3.3.4.1-archive.zip 48fab83097a636c4119da28bd3c9c9af9327e34c1efed17a14449cc2956ca6d1
echo DONE
exit /b 0
:get
set F=%~nx1
if not exist %F% curl.exe -sS -L -o %F% %BASE%/%1
certutil -hashfile %F% SHA256 | findstr /i /c:"%2" >NUL
if errorlevel 1 ( echo HASH MISMATCH %F% & exit /b 1 )
echo ok %F%
tar.exe -xf %F% --strip-components=1 -C %DST%
if errorlevel 1 echo EXTRACT FAILED %F%
exit /b 0
