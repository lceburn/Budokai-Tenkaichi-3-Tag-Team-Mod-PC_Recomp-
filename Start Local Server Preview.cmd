@echo off
setlocal
cd /d "%~dp0"
set "PY=D:\Development\Tool-Caches\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not exist "%PY%" set "PY=python"
echo Local server preview - one human player, timed four-fighter match.
echo Choose your player before starting. The battle starts without you.
choice /C 123 /M "1 Stock  2 Prepared custom  3 Saved warrior"
set "FIGHTER="
if errorlevel 2 set "FIGHTER=--demo-fighter slot"
if errorlevel 3 set "FIGHTER=--demo-fighter library"
echo After joining, use a controller or WASD with J punch, I ki, K dash, L guard.
"%PY%" -B -u port\tests\tag_checkpoint_direct_producer.py --data port\build\checkpoint-probe\editor-data --independent --manual-seat --preview-server %FIGHTER% --end 2400 --port 19358 --label preview-%RANDOM%-%RANDOM%
if errorlevel 1 pause
