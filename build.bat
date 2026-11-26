@echo off
echo [GH-BOT-RADAR] Compilando ejecutable nativo autonomo (0 dependencias)...
gcc -O2 -s "%~dp0gh_bot_radar.c" -lwinhttp -o "%~dp0gh-bot-radar.exe"
if %ERRORLEVEL% neq 0 (
    echo [ERROR] No se pudo compilar gh-bot-radar.exe
    exit /b %ERRORLEVEL%
)
"%~dp0gh-bot-radar.exe" --self-test
echo [OK] Binario listo: %~dp0gh-bot-radar.exe

