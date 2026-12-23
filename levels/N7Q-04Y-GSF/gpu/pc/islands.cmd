@echo off
rem Duck-only GPU search, islands: one beam to bounce SPLIT, then each of PARTS parts finished as its own beam.
rem Stop: create stop.flag in this folder (the loop ends after the current part), or also taskkill /f /im lockgpu.exe
cd /d %USERPROFILE%\lockgpu
call env.cmd
if exist stop.flag del stop.flag
lockgpu.exe run n=40000000 rho=0.0102 seed=1 prune=9500 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 killext=1 tgt=8091 slack=1 report=14 maxsol=40 chunk=262144 split=%1 parts=%2 from=%3 > islands_%1_%2_from%3.txt 2>&1
