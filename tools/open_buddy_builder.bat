@echo off
REM Opens the KC Buddy Builder without waiting for it (handy from the bench: !run tools/open_buddy_builder.bat)
set "EXE=%~dp0buddy_builder\dist\BuddyBuilder.exe"
if not exist "%EXE%" set "EXE=%~dp0buddy_builder\build\out\BuddyBuilder.exe"
start "" "%EXE%"
exit /b 0
