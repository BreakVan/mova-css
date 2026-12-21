#!/bin/sh
set -eu

# Compile the program and embed the translations.
python3 icon.py
gcc -Wall -Os -fshort-wchar -mabi=ms -mno-red-zone -fpie -ffreestanding \
    -fno-stack-protector -fno-asynchronous-unwind-tables -fno-ident -c setup.c -o setup.o
ld -r -b binary resource/cstrike_english.txt resource/gameui_english.txt \
    resource/serverbrowser_english.txt -o payload.o

# Generate import libraries for the Win32 calls used by the installer.
for dll in kernel32 user32 gdi32 advapi32 shell32 ole32; do
    case "$dll" in
    kernel32)
        names="
            ExitProcess GetFileAttributesW GetEnvironmentVariableW CreateDirectoryW DeleteFileW
            MoveFileW CreateFileW GetFileSize ReadFile WriteFile CloseHandle FlushFileBuffers
            MultiByteToWideChar CreateMutexW GetLastError GetModuleHandleW SetFilePointerEx
            FindFirstFileW FindNextFileW FindClose lstrcmpiW
        "
        ;;
    user32)
        names="
            LoadImageW DrawIconEx MessageBoxW CreateWindowExW DialogBoxIndirectParamW
            SendMessageW SetWindowTextW EnableWindow EndDialog SetWindowPos GetSystemMetrics
            FillRect DrawTextW GetWindowTextW DrawFocusRect InvalidateRect
        "
        ;;
    gdi32)
        names="
            CreateFontW CreateSolidBrush SelectObject SetTextColor SetBkColor
        "
        ;;
    advapi32)
        names="
            RegGetValueW
        "
        ;;
    shell32)
        names="
            SHBrowseForFolderW SHGetPathFromIDListW
        "
        ;;
    ole32)
        names="
            CoTaskMemFree OleInitialize
        "
        ;;
    esac
    printf 'LIBRARY %s.dll\nEXPORTS\n' "$dll" > "$dll.def"
    for name in $names; do
        echo "$name" >> "$dll.def"
    done
    ld -mi386pep --dll "$dll.def" --out-implib "$dll.a" -o dummy.dll \
        2> "$dll.log" || test -s "$dll.a"
done

ld --no-insert-timestamp -mi386pep -e start --subsystem windows:6.0 --nxcompat \
    --dynamicbase -s -o MovaSource.exe setup.o payload.o icon.o kernel32.a user32.a \
    gdi32.a advapi32.a shell32.a ole32.a

# Always package the portable files under one directory.
python3 - <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

archive = Path("dist/MovaSource.zip")
archive.parent.mkdir(exist_ok=True)
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as out:
    for name in ("MovaSource.exe", "README.md", "assets/mova.svg"):
        out.write(name, "MovaSource/" + name)
PY
