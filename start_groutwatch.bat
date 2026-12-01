@echo off
setlocal
cd /d "%~dp0"

if exist "C:\mingw64\bin" set "PATH=C:\mingw64\bin;%PATH%"

set "PORT=%~1"
if "%PORT%"=="" set "PORT=8090"

set "ENV=%~2"
if "%ENV%"=="" set "ENV=app"

if not exist "build\groutwatch_server.exe" (
    echo Building GroutWatch server...
    cmake -B build -G Ninja || goto :fail
    cmake --build build || goto :fail
)

echo.
echo Starting GroutWatch on http://127.0.0.1:%PORT% ^(env: %ENV%^)
echo Press Ctrl+C to stop the server.
echo.

start "" /min powershell -NoProfile -Command "Start-Sleep -Milliseconds 700; Start-Process 'http://127.0.0.1:%PORT%'"
"build\groutwatch_server.exe" --port %PORT% --env %ENV%
if errorlevel 1 goto :fail
goto :eof

:fail
echo.
echo GroutWatch failed to start. Check errors above.
pause
exit /b 1
