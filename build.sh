#!/bin/sh
# Сборка AntiDoubleClick.exe на Linux: clang + lld (llvm-rc, llvm-dlltool, lld-link).
set -e
cd "$(dirname "$0")"
mkdir -p out
llvm-rc /fo out/app.res src/app.rc
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector \
      -mno-stack-arg-probe -c src/anti_doubleclick.c -o out/app.obj
LIBS=""
# src/imports.txt: "dll функция функция ..." — из этого делаются import-библиотеки
while read dll fns; do
    { echo "LIBRARY $dll.dll"; echo EXPORTS; for f in $fns; do echo "$f"; done; } > out/$dll.def
    llvm-dlltool -m i386:x86-64 -d out/$dll.def -l out/$dll.lib
    LIBS="$LIBS out/$dll.lib"
done < src/imports.txt
lld-link out/app.obj out/app.res $LIBS /subsystem:windows /entry:WinMainCRTStartup /nodefaultlib /opt:ref \
         /out:out/AntiDoubleClick.exe
echo "OK: out/AntiDoubleClick.exe"
