@echo off
setlocal
cd /d "%~dp0"
set "PY=D:\Development\Tool-Caches\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not exist "%PY%" set "PY=python"
echo Local four-fighter preview - one human player, timed server.
echo Wait for Server ready, then open Join Local Preview on this PC.
"%PY%" -B -u port\tests\tag_checkpoint_direct_producer.py --data port\build\checkpoint-probe\editor-data --independent --manual-seat --demo-fighter slot --end 2400 --port 19358 --preview-role host --label split-host-%RANDOM%-%RANDOM%
if errorlevel 1 pause
