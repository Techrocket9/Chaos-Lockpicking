@echo off
rem Fourth queue (2026-11-12 05:05). Uses lockgpu4.exe (src4\): the kill rule no longer counts a Magikoopa whose pick
rem is due on the event update itself (it survived in the game, run hand1), and such a pick counts as a missed one.
rem The first SOLUTION of queue3 (q_m1_bad6_a.txt, now found1_m1_bad6_a.txt) was that case: 14 in the game.
rem Parts 24..195 of the first population need no re-run: the old rule only over-counted, and it reported no other 15.
rem Each step is skipped once stop.flag exists or a SOLUTION has been printed. Steps write q_<name>.txt.
rem Stop: create stop.flag (ends after the part in hand); taskkill /f /im lockgpu4.exe ends a run at once.
cd /d %USERPROFILE%\lockgpu
:wait
tasklist /fi "imagename eq lockgpu3.exe" 2>NUL | find /i "lockgpu3.exe" >NUL
if errorlevel 1 goto done
powershell -NoProfile -Command "Start-Sleep 15"
goto wait
:done
call env.cmd
set COMMON=n=40000000 rho=0.0102 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 chunk=262144 stopsol=1
rem The first population: the parts queue3 had not reached (196..255), then 0..7 and 16..23.
call :step m5_p196 "seed=1 tgt=8091 split=120 parts=256 from=196 slack=1 maxbad=6 report=14 maxsol=40"
call :step m5_p0 "seed=1 tgt=8091 split=120 parts=256 to=8 slack=1 maxbad=6 report=14 maxsol=40"
call :step m5_p16 "seed=1 tgt=8091 split=120 parts=256 from=16 to=24 slack=1 maxbad=6 report=14 maxsol=40"
call :step m2_seed2_j04 "seed=2 jitter=0.4 tgt=8091 split=120 parts=256 slack=1 maxbad=6 report=14 maxsol=40"
call :step m3_split130 "seed=1 tgt=8091 split=130 parts=256 slack=1 maxbad=6 report=14 maxsol=40"
call :step m4_split110 "seed=1 tgt=8091 split=110 parts=256 slack=1 maxbad=6 report=14 maxsol=40"
echo done > queue4_done.flag
exit /b
:step
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 exit /b
lockgpu4.exe run %COMMON% %~2 > q_%1.txt 2>&1
exit /b
