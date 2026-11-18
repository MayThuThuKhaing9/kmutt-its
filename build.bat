@echo off
rem KMUTT ITS - build and start the server on Windows.
rem Double-click this file, or run "build.bat 8081" to use another port.
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
  echo.
  echo   gcc was not found. Install a C compiler first - see "Windows" in README.md.
  echo.
  pause
  exit /b 1
)
echo Building kmutt-server.exe ...
gcc -std=gnu11 -O2 -Wall -Wextra -D__USE_MINGW_ANSI_STDIO=1 -o kmutt-server.exe src\util.c src\sha256.c src\http.c src\flowlog.c src\db.c src\quiz.c src\gamify.c src\tracker.c src\pages_layout.c src\pages_public.c src\pages_auth.c src\pages_test.c src\pages_dashboard.c src\pages_focus.c src\pages_resources.c src\pages_admin.c src\main.c -lws2_32
if errorlevel 1 (
  echo.
  echo   The build failed. Read the first error message above.
  pause
  exit /b 1
)
kmutt-server.exe %1
pause
