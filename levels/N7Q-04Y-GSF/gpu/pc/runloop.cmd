@echo off
rem Duck-only GPU search loop. Stop: create stop.flag in this folder, then taskkill /f /im lockgpu.exe
cd /d %USERPROFILE%\lockgpu
call env.cmd
set COMMON=prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 tgt=8091 report=14 maxsol=30 chunk=262144
if exist stop.flag del stop.flag
lockgpu.exe run n=4000000 rho=0.0102 seed=1 %COMMON% > out_quick.txt 2>&1
if exist stop.flag exit /b
lockgpu.exe run n=40000000 rho=0.0102 seed=1 %COMMON% > out_r1.txt 2>&1
for /L %%s in (2,1,100000) do (
  if exist stop.flag exit /b
  lockgpu.exe run n=40000000 rho=0.0102 seed=%%s jitter=0.5 %COMMON% > out_s%%s.txt 2>&1
)
