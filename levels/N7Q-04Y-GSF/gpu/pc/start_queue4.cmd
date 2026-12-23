@echo off
rem Starts queue4.cmd as a detached process that outlives the SSH session.
powershell -NoProfile -Command "Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{CommandLine='cmd /c %USERPROFILE%\lockgpu\queue4.cmd'} | Select-Object ProcessId,ReturnValue | Format-List"
