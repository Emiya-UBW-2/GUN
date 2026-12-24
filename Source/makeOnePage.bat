@echo off
setlocal enabledelayedexpansion
chcp 65001 > nul

set "OUTPUT=project_all.txt"
set "ROOT=%CD%\"

if exist "%OUTPUT%" del "%OUTPUT%"

echo ソースコードを結合しています...

for /r %%F in (*.cpp *.h *.hpp *.c) do (
    set "FULLPATH=%%F"
    set "RELPATH=!FULLPATH:%ROOT%=!"
    
    REM 除外したいフォルダ（build や .git など）をスキップ
    echo "!RELPATH!" | findstr /i /c:"\build\\" /c:"build\\" /c:"\.git\\" /c:"\.vs\\" /c:"\out\\" /c:"json.hpp" > nul
    if errorlevel 1 (
        echo ================================================== >> "%OUTPUT%"
        echo FILE: !RELPATH! >> "%OUTPUT%"
        echo ================================================== >> "%OUTPUT%"
        type "%%F" >> "%OUTPUT%"
        echo. >> "%OUTPUT%"
        echo. >> "%OUTPUT%"
    )
)

echo 完了しました: %OUTPUT%
pause