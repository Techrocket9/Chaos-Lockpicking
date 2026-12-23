@echo off
rem Starts queue5.cmd as a detached process that outlives the SSH session.
powershell -NoProfile -Command "Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{CommandLine='cmd /c %USERPROFILE%\lockgpu\queue5.cmd'} | Select-Object ProcessId,ReturnValue | Format-List"
