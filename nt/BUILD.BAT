@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + TLINK32) build for TTIMAZE.DLL (Worldgroup 3.x NT)
rem Note: SRC\TTIMAZE.C stores CP437 box-drawing glyphs as UTF-8; nt\build.py transcodes to CP437 automatically.
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -3 -Od -k- -a4 -WM -D_RTLDLL -K -w- -DGCWINNT -DBTVFILE=DFAFILE -DMSGFILE=HMCVFILE -Dfar= -D_far= -D__far= -Dnear= -Dhuge=
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\TTIMAZE.obj ..\SRC\TTIMAZE.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\MAZENTER.obj ..\SRC\MAZENTER.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\wg3_compat.obj wg3_compat.c
if errorlevel 1 exit /b 1
%BC5%\BIN\TLINK32 -V3.10 -Tpd -ap -m -s -L%BC5%\LIB %BC5%\LIB\C0D32.OBJ obj\TTIMAZE.obj+obj\MAZENTER.obj+obj\wg3_compat.obj,out\TTIMAZE.DLL,out\TTIMAZE.MAP,%BC5%\LIB\CW32MTI.LIB+%BC5%\LIB\IMPORT32.LIB+%WGDEV%\LIB\wgserver.lib+%WGDEV%\LIB\galgsbl.lib+%WGDEV%\LIB\galme.lib,TTIMAZE.DEF
if errorlevel 1 exit /b 1
if exist TTIMAZE.MSG %WGDEV%\BIN\WGSMSX.EXE TTIMAZE.MSG
echo Built out\TTIMAZE.DLL
