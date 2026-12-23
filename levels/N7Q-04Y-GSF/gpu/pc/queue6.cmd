@echo off
rem Sixth queue (2026-11-12 12:20). The timing test of queue5 (parts 8..15) gave 61 13-kill endings with the old
rem window 9905..9995, 75 with 9915..10005 and 78 with 9915..9995, half of them not found with the old window.
rem So: two more test steps with the early edge raised further, then the whole seed-1, split-120 population again
rem with the window 9915..9995 (tpmid=9955 tphalf=40), then the rest of split 110 (stopped twice, parts 0..6 done).
rem ab2_done.flag appears when the two test steps are finished. Each step is skipped once stop.flag exists or a
rem SOLUTION has been printed. Stop: create stop.flag; taskkill /f /im lockgpu4.exe ends a run at once.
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
call :step ab_e25 "%AB% tpmid=9960 tphalf=35"
call :step ab_e35 "%AB% tpmid=9965 tphalf=30"
echo done > ab2_done.flag
call :step m6_tp9955 "seed=1 tgt=8091 split=120 parts=256 tpmid=9955 tphalf=40 slack=1 maxbad=6 report=14 maxsol=400"
call :step m4c_split110 "seed=1 tgt=8091 split=110 parts=256 from=7 slack=1 maxbad=6 report=14 maxsol=400"
echo done > queue6_done.flag
exit /b

:step
if exist stop.flag exit /b
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 exit /b
lockgpu4.exe run %COMMON% %~2 > q_%1.txt 2>&1
exit /b
