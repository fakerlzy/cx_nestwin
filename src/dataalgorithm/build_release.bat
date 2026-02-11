@echo off
REM 设置 Visual Studio 2022 开发环境，但指定使用 v141 (VS2017) 工具集
call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" -vcvars_ver=14.16

REM 切换到项目目录
cd /d "%~dp0"

REM 清理之前的编译
nmake clean

REM 运行 qmake
qmake DataAlgorithm.pro

REM 编译 release 版本
nmake release

echo.
echo 编译完成！
pause
