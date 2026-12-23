@echo off
rem Fifth queue (2026-11-12 11:40). A timing test, then the rest of split 110 (queue4's last step, stopped by hand
rem after part 6 to make room for the test).
rem Test: parts 8..15 of the seed-1, split-120 population, report 13 and 14 kills, at most 3 missed final picks.
rem   ab_base     the timing window of the search so far, 9905..9995 (tpmid 9950, tphalf 45)
rem   ab_mid9960  9915..10005, the window in which a final pick is certain to be visible and in time at the event
rem   ab_early    9915..9995, the early edge tightened only
rem ab_done.flag appears when the three are finished. Each step is skipped once stop.flag exists or a SOLUTION has
rem been printed. Stop: create stop.flag; taskkill /f /im lockgpu4.exe ends a run at once.
cd /d %USERPROFILE%\lockgpu
:wait
tasklist /fi "imagename eq lockgpu4.exe" 2>NUL | find /i "lockgpu4.exe" >NUL
if errorlevel 1 goto done
powershell -NoProfile -Command "Start-Sleep 5"
goto wait
:done
call env.cmd
set COMMON=n=40000000 rho=0.0102 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 chunk=262144 stopsol=1
set AB=seed=1 tgt=8091 split=120 parts=256 from=8 to=16 slack=2 maxbad=6 report=13 maxsol=600
call :step ab_base "%AB%"
call :step ab_mid9960 "%AB% tpmid=9960"
call :step ab_early "%AB% tpmid=9955 tphalf=40"
echo done > ab_done.flag
call :step m4b_split110 "seed=1 tgt=8091 split=110 parts=256 from=7 slack=1 maxbad=6 report=14 maxsol=400"
echo done > queue5_done.flag
exit /b

:step
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 exit /b
lockgpu4.exe run %COMMON% %~2 > q_%1.txt 2>&1
exit /b
