@echo off
REM ======================================================================================
REM  Builds dist\BuddyBuilder.exe (one file, ~40 MB). Uses the Python that came with your
REM  PlatformIO, so there's nothing to install. Run it again any time the firmware changes.
REM ======================================================================================
setlocal
cd /d "%~dp0"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PY%" (
  where py >nul 2>nul && (set "PY=py -3") || (
    echo Python not found. Install PlatformIO ^(VS Code extension^) or Python 3.10+ first.
    exit /b 1))
if not exist ".venv\Scripts\python.exe" (
  echo [1/4] Creating a private Python environment...
  "%PY%" -m venv .venv || exit /b 1
)
echo [2/4] Installing packages...
".venv\Scripts\python.exe" -m pip install --disable-pip-version-check -q -r requirements.txt pyinstaller==6.11.1 || exit /b 1
echo [3/4] Packing the firmware + icon...
".venv\Scripts\python.exe" make_bundle.py || exit /b 1
echo [4/4] Building BuddyBuilder.exe...
REM  (built into build\out first, so a copy of the app that's still open doesn't break the build)
".venv\Scripts\python.exe" -m PyInstaller --noconfirm --clean --onefile --windowed --name BuddyBuilder ^
  --distpath build\out --icon kc.ico --add-data "ui;ui" --add-data "firmware.zip;." ^
  --collect-data esptool --collect-submodules esptool --hidden-import serial.tools.list_ports ^
  --hidden-import bb.bench --hidden-import bb.qa ^
  buddy_builder.py || exit /b 1
if not exist dist mkdir dist
copy /y "build\out\BuddyBuilder.exe" "dist\BuddyBuilder.exe" >nul 2>nul || (
  echo.
  echo BuddyBuilder.exe is still open, so it wasn't replaced. Close it and run this again,
  echo or use the new one at %~dp0build\out\BuddyBuilder.exe
  exit /b 3)
echo.
echo Done: %~dp0dist\BuddyBuilder.exe
exit /b 0
