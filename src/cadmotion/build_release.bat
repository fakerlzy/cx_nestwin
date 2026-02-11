@echo off
chcp 65001 > nul
echo ===================================
echo 开始编译 CadMotion (Release)
echo ===================================

REM 设置 VS2017 工具集环境
call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" -vcvars_ver=14.16

REM 清理
nmake clean

REM 生成 Makefile
qmake CadMotion.pro -spec win32-msvc "CONFIG+=qtquickcompiler"

REM 编译 Release 版本
nmake release

echo.
echo ===================================
echo 编译完成！
echo ===================================
pause
