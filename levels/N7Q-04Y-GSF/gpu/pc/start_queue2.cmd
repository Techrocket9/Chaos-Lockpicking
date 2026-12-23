@echo off
rem Starts queue2.cmd as a detached process that outlives the SSH session.
powershell -NoProfile -Command "Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{CommandLine='cmd /c %USERPROFILE%\lockgpu\queue2.cmd'} | Select-Object ProcessId,ReturnValue | Format-List"
