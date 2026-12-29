@echo off
setlocal
cd /d "%~dp0"
if exist "%~dp0PreviewGame.exe" cd /d "%~dp0.."
if not exist "gamedata\native-roster.tsv" (
 echo Extract the preview into a separate, configured game copy.
 pause
 exit /b 1
)
set "BT3_TAG_TEAM=1"
set "BT3_GS=gpu"
set "BT3_MENU_ITEM4=0"
set "BT3_UPDATE_CHECK=0"
set "BT3_DATA=%CD%\gamedata"
set "BT3_SAVES=%CD%\saves"
set "BT3_SETTINGS=%CD%\settings.txt"
if exist "gamedata\warrior-sources\creator-cache.json" (
 set "BT3_WARRIOR_MODELS=1"
 set "BT3_WARRIOR_NATIVE_HEAD_TEST=1"
 set "BT3_WARRIOR_NATIVE_HAND_TEST=1"
 set "BT3_WARRIOR_NATIVE_BODY_TEST=1"
)
"engine\PreviewGame.exe"
