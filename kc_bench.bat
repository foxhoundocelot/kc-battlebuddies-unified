@echo off
REM KC BENCH - serial monitor / test bench for all buddies (see tools\kc_bench.py)
REM Keeps itself running: if the bench stops or restarts, it is relaunched. Close this window to stop.
cd /d "%~dp0"
set "PY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%PY%" set "PY=python"
set PYTHONIOENCODING=utf-8
title KC BENCH
:loop
"%PY%" tools\kc_bench.py
echo.
echo [KC BENCH stopped with code %errorlevel% - relaunching in 3 s. Close this window to stop it.]
timeout /t 3 /nobreak >nul
goto loop
