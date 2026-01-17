#!/bin/bash

# GPS演示程序编译脚本
echo "开始编译GPS演示程序..."

# 设置编译参数
TARGET="ws63-liteos-app"
BOARD="HiHope_NearLink_DK_WS63E_V03"
SAMPLE="peripheral/gpsdemo"

# 编译命令
cd ../../../../
python build.py $TARGET -def=GPS_UART_TEST

echo "编译完成！" 