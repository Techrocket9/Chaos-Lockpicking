@echo off
rem Stops the search as soon as any output file holds a SOLUTION line: creates stop.flag, which ends the run after
rem the part in hand and keeps the queue from starting anything else.
cd /d %USERPROFILE%\lockgpu
:loop
findstr /c:"SOLUTION" islands_*.txt q_*.txt >NUL 2>&1
if not errorlevel 1 goto found
if exist queue_done.flag exit /b
powershell -NoProfile -Command "Start-Sleep 20"
goto loop
:found
echo x > stop.flag
exit /b
