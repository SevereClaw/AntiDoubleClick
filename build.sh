#!/bin/sh
# Сборка AntiDoubleClick.exe на Linux: clang + lld (llvm-rc, llvm-dlltool, lld-link).
set -e
cd "$(dirname "$0")/src"
mkdir -p ../out
llvm-rc /fo ../out/app.res app.rc
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector \
      -mno-stack-arg-probe -c anti_doubleclick.c -o ../out/app.obj
cd ../out
lib() { dll=$1; shift; { echo "LIBRARY $dll.dll"; echo EXPORTS; for f in "$@"; do echo "$f"; done; } > $dll.def
        llvm-dlltool -m i386:x86-64 -d $dll.def -l $dll.lib; }
lib kernel32 CreateMutexW ExitProcess GetCommandLineW GetLastError GetLocalTime GetModuleFileNameW GetModuleHandleW lstrlenW
lib gdi32 BitBlt CreateCompatibleBitmap CreateCompatibleDC CreateFontW CreatePen CreatePolygonRgn CreateSolidBrush DeleteDC DeleteObject GetDeviceCaps GetStockObject Polygon SelectObject SetBkMode SetTextColor
lib shell32 Shell_NotifyIconW
lib advapi32 RegCloseKey RegCreateKeyExW RegDeleteValueW RegOpenKeyExW RegQueryValueExW RegSetValueExW
lib user32 AppendMenuW BeginPaint CallNextHookEx CreatePopupMenu CreateWindowExW DefWindowProcW DestroyMenu DestroyWindow DispatchMessageW DrawTextW EndPaint FillRect FindWindowW GetClientRect GetCursorPos GetDC GetMessageW GetSystemMetrics InvalidateRect IsIconic IsWindowVisible KillTimer LoadCursorW LoadImageW MessageBoxW PostMessageW PostQuitMessage RegisterClassExW RegisterWindowMessageW ReleaseCapture ReleaseDC ScreenToClient SendInput SetCapture SetCursor SetForegroundWindow SetProcessDPIAware SetTimer SetWindowRgn SetWindowsHookExW ShowWindow TrackMouseEvent TrackPopupMenu TranslateMessage UnhookWindowsHookEx wsprintfW
lld-link app.obj app.res kernel32.lib gdi32.lib shell32.lib advapi32.lib user32.lib \
         /subsystem:windows /entry:WinMainCRTStartup /nodefaultlib /opt:ref /out:AntiDoubleClick.exe
echo "OK: out/AntiDoubleClick.exe"
