@echo off
setlocal
cd /d "%~dp0"

rem Tu tim MySQL Server. Cai o cho khac: set MYSQL_DIR=duong_dan roi chay lai.
if not defined MYSQL_DIR for /d %%d in ("%ProgramFiles%\MySQL\MySQL Server *") do set "MYSQL_DIR=%%d"
if not defined MYSQL_DIR goto no_mysql
if not exist "%MYSQL_DIR%\include\mysql.h" goto no_mysql
gcc --version >nul 2>nul
if errorlevel 1 goto no_gcc

echo Dang bien dich btl_nhom9.exe (MySQL: %MYSQL_DIR%) ...
gcc -std=c11 -Wall -Wextra -Iinclude src\main.c src\db.c src\assignment.c src\quota.c src\report.c -I"%MYSQL_DIR%\include" "%MYSQL_DIR%\lib\libmysql.lib" -o btl_nhom9.exe
if errorlevel 1 goto build_failed

copy /Y "%MYSQL_DIR%\lib\libmysql.dll" . >nul
copy /Y "%MYSQL_DIR%\bin\libssl-*.dll" . >nul 2>nul
copy /Y "%MYSQL_DIR%\bin\libcrypto-*.dll" . >nul 2>nul

if not exist db.cnf copy db.cnf.example db.cnf >nul
echo [THANH CONG] Mo db.cnf, dien user/password, roi chay: btl_nhom9.exe
pause
exit /b 0

:no_mysql
echo [LOI] Khong tim thay MySQL Server (thu muc include\mysql.h).
echo Vi du: set "MYSQL_DIR=C:\Program Files\MySQL\MySQL Server 8.4"
pause
exit /b 1

:no_gcc
echo [LOI] Khong tim thay gcc. Hay them thu muc bin cua w64devkit/MinGW vao PATH.
pause
exit /b 1

:build_failed
echo [LOI] Bien dich that bai.
pause
exit /b 1
