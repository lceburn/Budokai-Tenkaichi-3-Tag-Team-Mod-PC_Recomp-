@echo off
setlocal
cd /d "%~dp0"
set "PY=D:\Development\Tool-Caches\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not exist "%PY%" set "PY=python"
echo Local four-fighter preview - one human player, timed server.
echo Join the running local server with the prepared custom fighter.
echo Use your controller or WASD with J punch, I ki, K dash, L guard.
"%PY%" -B -u port\tests\tag_checkpoint_direct_producer.py --data port\build\checkpoint-probe\editor-data --independent --manual-seat --demo-fighter slot --end 2400 --port 19358 --preview-role player --label split-player-%RANDOM%-%RANDOM%
if errorlevel 1 pause
