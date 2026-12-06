@echo off
rem エディタの日本語化 winspool.drv を作る。引数なし: 配布版 ..\..\build\winspool.drv ／ build.bat test: 試験版 ..\..\build\test\winspool.drv
rem 先に tools\gen_winspool.py で中継の表を、tools\make_data.py --editor で ..\..\build\rtced.dat を作っておく。
chcp 65001 >nul
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\..\build\obj_ed
set OUT=..\..\build\winspool.drv
set DEF=
if "%1"=="test" (
  set O=..\..\build\test\obj_ed
  set OUT=..\..\build\test\winspool.drv
  set DEF=/DRTCJP_TEST
)
if not exist %O% mkdir %O%
rc /nologo /fo %O%\edjp.res edjp.rc || exit /b 1
cl /nologo /utf-8 /O2 /MT /W3 /LD /GS- /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ edjp.c wsproxy.c ..\text.c %O%\edjp.res /Fe%OUT% /link /DEF:winspool.def kernel32.lib user32.lib gdi32.lib || exit /b 1
