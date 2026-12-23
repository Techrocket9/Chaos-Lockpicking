@echo off
rem Queue behind the running island search (lockgpu.exe). Each step is skipped once stop.flag exists or a SOLUTION
rem has been printed. Steps write q_<name>.txt and keys_<name>.bin. Stop: create stop.flag (ends after the part in hand).
cd /d %USERPROFILE%\lockgpu
:wait
tasklist /fi "imagename eq lockgpu.exe" 2>NUL | find /i "lockgpu.exe" >NUL
if errorlevel 1 goto done
powershell -NoProfile -Command "Start-Sleep 30"
goto wait
:done
call env.cmd
set COMMON=n=40000000 rho=0.0102 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 slack=1 report=14 maxsol=40 chunk=262144 stopsol=1
rem 0. diagnostics for the time-to-solution estimate: parts 8..23 of the same population under a loose drop rule
rem    (states with 12 and 13 kills reach the event) and under the normal one, with statistics and state dumps
call :step diag_slack3 "seed=1 tgt=8091 split=120 parts=256 from=8 to=24 slack=3 report=12 maxsol=10"
call :step diag_slack1 "seed=1 tgt=8091 split=120 parts=256 from=8 to=24 maxsol=10"
echo done > diag_done.flag
rem 1. which stream target is best: 16 parts each of the neighbours of 8091
call :step tgt8079 "seed=1 tgt=8079 split=120 parts=256 to=16"
call :step tgt8085 "seed=1 tgt=8085 split=120 parts=256 to=16"
call :step tgt8097 "seed=1 tgt=8097 split=120 parts=256 to=16"
echo done > tests_done.flag
rem 2. batches meant to reach states the first 256 parts did not
call :step b1_seed2_j04 "seed=2 jitter=0.4 tgt=8091 split=120 parts=256"
call :step b2_split130 "seed=1 tgt=8091 split=130 parts=256"
call :step b3_split110 "seed=1 tgt=8091 split=110 parts=256"
call :step b4_1024 "seed=1 tgt=8091 split=120 parts=1024"
echo done > queue_done.flag
exit /b
:step
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 exit /b
lockgpu2.exe run %COMMON% %~2 tag=%1 > q_%1.txt 2>&1
exit /b
