@echo off
setlocal enabledelayedexpansion
REM Builds every creature and writes build_log.txt (Claude reads it to fix errors).
cd /d "%~dp0"
set "PIO=%USERPROFILE%\.platformio\penv\Scripts\platformio.exe"
if not exist "%PIO%" set "PIO=platformio"
echo KC Battle Buddies build %date% %time% > build_log.txt
for %%E in (gamma_game lil_boom my_buddy) do (
  echo ===== ENV %%E ===== >> build_log.txt
  echo Building %%E ...
  "%PIO%" run -e %%E >> build_log.txt 2>&1
  echo EXIT %%E: !errorlevel! >> build_log.txt
)
echo ALL DONE >> build_log.txt
echo Done - see build_log.txt
timeout /t 5 >nul
