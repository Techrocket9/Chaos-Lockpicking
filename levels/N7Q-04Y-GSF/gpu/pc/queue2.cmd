@echo off
rem Second queue (2026-11-12 01:10), replacing queue.cmd after its step in hand. Uses lockgpu3.exe (src3\), which has
rem maxbad=<n>: the limit on Magikoopas below smin, separate from the limit on missed final picks (slack).
rem Each step is skipped once stop.flag exists or a SOLUTION has been printed. Steps write q_<name>.txt.
rem Stop: create stop.flag (ends after the part in hand); taskkill /f /im lockgpu3.exe ends a run at once.
cd /d %USERPROFILE%\lockgpu
:wait
tasklist /fi "imagename eq lockgpu2.exe" 2>NUL | find /i "lockgpu2.exe" >NUL
if errorlevel 1 goto done
powershell -NoProfile -Command "Start-Sleep 15"
goto wait
:done
call env.cmd
set COMMON=n=40000000 rho=0.0102 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 chunk=262144 stopsol=1
rem 1. How far to loosen the below-smin limit: 13-kill states at the event on parts 8..15, against q_diag_slack3
rem    (limit 4, the same parts).
call :step lim_bad6 "seed=1 tgt=8091 split=120 parts=256 from=8 to=16 slack=2 maxbad=6 report=13 maxsol=10"
call :step lim_bad16 "seed=1 tgt=8091 split=120 parts=256 from=8 to=16 slack=2 maxbad=16 report=13 maxsol=10"
echo done > lim_done.flag
rem 2. Stream targets, measured by 12- and 13-kill states on parts 8..11 (against the same parts of q_diag_slack3).
call :step t2_8097 "seed=1 tgt=8097 split=120 parts=256 from=8 to=12 slack=3 maxbad=4 report=13 maxsol=10"
call :step t2_8103 "seed=1 tgt=8103 split=120 parts=256 from=8 to=12 slack=3 maxbad=4 report=13 maxsol=10"
call :step t2_8085 "seed=1 tgt=8085 split=120 parts=256 from=8 to=12 slack=3 maxbad=4 report=13 maxsol=10"
echo done > tgt2_done.flag
rem 3. The search itself: up to two missed final picks (so 14s are reported), up to four below smin.
rem    Parts 8..23 of the first population were already done under this limit by diag_slack3.
call :step m1_bad4_a "seed=1 tgt=8091 split=120 parts=256 from=24 slack=1 maxbad=4 report=14 maxsol=40"
call :step m1_bad4_b "seed=1 tgt=8091 split=120 parts=256 to=8 slack=1 maxbad=4 report=14 maxsol=40"
call :step m2_seed2_j04 "seed=2 jitter=0.4 tgt=8091 split=120 parts=256 slack=1 maxbad=4 report=14 maxsol=40"
call :step m3_split130 "seed=1 tgt=8091 split=130 parts=256 slack=1 maxbad=4 report=14 maxsol=40"
call :step m4_split110 "seed=1 tgt=8091 split=110 parts=256 slack=1 maxbad=4 report=14 maxsol=40"
echo done > queue2_done.flag
exit /b
:step
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 exit /b
lockgpu3.exe run %COMMON% %~2 > q_%1.txt 2>&1
exit /b
