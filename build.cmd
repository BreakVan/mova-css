@echo off
setlocal
cd /d "%~dp0"
node bundle.cjs || exit /b 1
echo 1 ICON "assets\\MovaSource.ico">mova.rc
rc /nologo mova.rc || exit /b 1
cl /nologo /std:c17 /utf-8 /O1 /GS- /MT setup.c mova.res /link /entry:start /subsystem:windows /out:MovaSource.exe kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libvcruntime.lib libcmt.lib libucrt.lib || exit /b 1
if not exist dist mkdir dist
if not exist dist\MovaSource\assets mkdir dist\MovaSource\assets
copy /y MovaSource.exe dist\MovaSource\ >nul || exit /b 1
copy /y README.md dist\MovaSource\ >nul || exit /b 1
copy /y assets\mova.svg dist\MovaSource\assets\ >nul || exit /b 1
tar -a -cf dist\MovaSource.zip -C dist MovaSource/MovaSource.exe MovaSource/README.md MovaSource/assets/mova.svg
