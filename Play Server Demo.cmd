@echo off
setlocal
cd /d "%~dp0"
set "PY=D:\Development\Tool-Caches\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not exist "%PY%" set "PY=python"
set "FIGHTER="
if /I "%~1"=="library" set "FIGHTER=--demo-fighter library"
if /I "%~1"=="custom" (
  set "FIGHTER=--demo-fighter slot"
  echo Joining with the prepared custom fighter from Slot 01.
)
echo Local server demo - timed four-fighter match
echo Wait for the game window and for the camera to switch to your fighter.
echo Move with WASD or left stick. J punches, I fires ki, K dashes and L guards.
echo Right Shift or Back leaves your seat. The test session closes automatically.
echo No launcher install or saved characters are changed.
"%PY%" -B -u port\tests\tag_checkpoint_direct_producer.py --data port\build\checkpoint-probe\editor-data --independent --manual-seat %FIGHTER% --end 2400 --port 19358 --label local-demo-%RANDOM%-%RANDOM%
if errorlevel 1 (
  echo Demo ended before verification completed. See the test report above.
  pause
  exit /b 1
)
