@echo off
setlocal
cd /d "%~dp0"
node bundle.cjs || exit /b 1
echo 1 ICON "assets\\MovaSource.ico">mova.rc
rc /nologo mova.rc || exit /b 1
cl /nologo /std:c17 /utf-8 /O1 /GS /sdl /guard:cf /MT setup.c mova.res /link /guard:cf /dynamicbase /nxcompat /subsystem:windows /out:MovaSource.exe kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib || exit /b 1
rem Local developer build only. Use pack_text.py for manual files and pack_windows.py for verified Windows builds.
