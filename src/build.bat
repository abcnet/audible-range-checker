@echo off
rem Build with MinGW-w64 (g++ and windres on PATH) and Python 3.
cd /d "%~dp0"
python ..\tools\check_i18n.py || exit /b 1
python ..\tools\gen_strings.py || exit /b 1
windres -O coff -i app.rc -o app_res.o || exit /b 1
g++ -O2 -std=c++17 -municode -mwindows -static -s -Wall -o ..\AudibleRangeChecker.exe main.cpp app_res.o -lcomctl32 -lwinmm -lcomdlg32 -lgdi32 -ladvapi32 -lgdiplus || exit /b 1
del app_res.o
echo OK: ..\AudibleRangeChecker.exe
