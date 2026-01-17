@echo off
echo 开始编译GPS演示程序...

REM 设置编译参数
set TARGET=ws63-liteos-app
set BOARD=HiHope_NearLink_DK_WS63E_V03
set SAMPLE=peripheral/gpsdemo

REM 切换到正确的目录
cd ..\..\..\..\

REM 编译命令
python build.py %TARGET%

echo GPS演示程序编译完成！
pause 