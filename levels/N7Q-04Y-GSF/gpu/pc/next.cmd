@echo off
rem Queued follow-up: waits for the running lockgpu.exe to finish, then, unless it found a SOLUTION or stop.flag exists,
rem deals the same bounce-120 population into 1024 parts and finishes each (about 13 hours).
rem Stop: create stop.flag in this folder (ends after the part in hand); taskkill /f /im lockgpu2.exe ends it at once.
cd /d %USERPROFILE%\lockgpu
:wait
tasklist /fi "imagename eq lockgpu.exe" 2>NUL | find /i "lockgpu.exe" >NUL
if errorlevel 1 goto done
powershell -NoProfile -Command "Start-Sleep 30"
goto wait
:done
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_120_256_from0.txt >NUL
if not errorlevel 1 exit /b
call env.cmd
lockgpu2.exe run n=40000000 rho=0.0102 seed=1 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 tgt=8091 slack=1 report=14 maxsol=40 chunk=262144 split=120 parts=1024 from=0 stopsol=1 > islands_120_1024_from0.txt 2>&1
