#!/bin/bash
# Сборка лаунчера и скина из папки launcher → ../files (нужен mingw-w64)
set -e; cd "$(dirname "$0")"
i686-w64-mingw32-windres skin.rc -O coff -o /tmp/skin_res.o
i686-w64-mingw32-g++ -std=c++17 -O2 -shared -static -o ../files/UOPlus_skin.dll skin_dll.cpp skin.def /tmp/skin_res.o -lgdiplus -lcomctl32 -lole32 -lmsimg32 -lgdi32 -luser32 -s
i686-w64-mingw32-windres play.rc -O coff -o /tmp/play_res.o
i686-w64-mingw32-g++ -std=c++17 -O2 -municode -mwindows -static -o ../files/UOPlus_Play.exe play.cpp /tmp/play_res.o -lwinhttp -lbcrypt -lgdiplus -lcomctl32 -lshell32 -ladvapi32 -lole32 -lmsimg32 -lgdi32 -luser32 -s
# в игре старая comctl32 (5.82): по имени из неё ничего брать нельзя, иначе «Entry Point Not Found»
if i686-w64-mingw32-objdump -p ../files/UOPlus_skin.dll | grep -qi 'DLL Name: comctl32'; then echo "ОШИБКА: UOPlus_skin.dll берёт функции comctl32 по имени"; exit 1; fi
