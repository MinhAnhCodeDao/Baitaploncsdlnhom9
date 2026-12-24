@echo off
chcp 65001 >nul
REM Sua duong dan MYSQL_DIR neu may ban cai MySQL ban khac 8.0
set "MYSQL_DIR=C:\Program Files\MySQL\MySQL Server 8.0"

if not exist "%MYSQL_DIR%\include\mysql.h" (
    echo [LOI] Khong tim thay "%MYSQL_DIR%\include\mysql.h"
    echo Hay sua bien MYSQL_DIR trong build_windows.bat dung voi may ban.
    pause
    exit /b 1
)

echo Dang bien dich btl_nhom9.exe ...
gcc -std=c11 -Wall -Wextra ^
    src\main.c src\db.c src\ui.c ^
    src\member1.c src\member2.c src\member3.c src\member4.c ^
    -I"%MYSQL_DIR%\include" ^
    -L"%MYSQL_DIR%\lib" ^
    -lmysql ^
    -o btl_nhom9.exe

if errorlevel 1 (
    echo [LOI] Bien dich that bai!
    pause
    exit /b 1
)

if not exist "libmysql.dll" (
    copy /Y "%MYSQL_DIR%\lib\libmysql.dll" ".\libmysql.dll" >nul
    echo Da copy libmysql.dll vao thu muc goc.
)
if not exist "libssl-3-x64.dll" (
    if exist "%MYSQL_DIR%\bin\libssl-3-x64.dll" copy /Y "%MYSQL_DIR%\bin\libssl-3-x64.dll" ".\libssl-3-x64.dll" >nul
)
if not exist "libcrypto-3-x64.dll" (
    if exist "%MYSQL_DIR%\bin\libcrypto-3-x64.dll" copy /Y "%MYSQL_DIR%\bin\libcrypto-3-x64.dll" ".\libcrypto-3-x64.dll" >nul
)

if not exist "db.cnf" (
    echo [LUU Y] Chua co file db.cnf! Hay copy db.cnf.example thanh db.cnf va dien mat khau MySQL.
)

echo [THANH CONG] Da tao btl_nhom9.exe! Chay bang lenh: btl_nhom9.exe
pause
