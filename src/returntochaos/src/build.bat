@echo off
chcp 65001 >nul
rem 日本語化 ddraw.dll を作る。引数なし: 配布版 ..\build\ddraw.dll ／ build.bat test: 試験版 ..\build\test\ddraw.dll
rem 先に tools\make_data.py で ..\build\rtcjp.dat（訳の表とフォント）を作っておく。
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\obj
set OUT=..\build\ddraw.dll
set DEF=
if "%1"=="test" (
  set O=..\build\test\obj
  set OUT=..\build\test\ddraw.dll
  set DEF=/DRTCJP_TEST
)
if not exist %O% mkdir %O%
rc /nologo /fo %O%\rtcjp.res rtcjp.rc || exit /b 1
cl /nologo /utf-8 /O2 /MT /W3 /LD /GS- /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ proxy.c main.c text.c draw.c intro.c %O%\rtcjp.res /Fe%OUT% /link /DEF:ddraw.def kernel32.lib user32.lib gdi32.lib || exit /b 1
