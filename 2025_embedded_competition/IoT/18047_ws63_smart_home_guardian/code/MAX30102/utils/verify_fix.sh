#!/bin/bash

# MAX30102 编译错误修复验证脚本
echo "=== MAX30102 编译错误修复验证 ==="
echo "开始时间: $(date)"
echo ""

# 检查修复的文件
echo "1. 检查修复的文件..."

# 检查头文件中的函数声明
echo "  检查 max30102.h 中的 MAX30102_AddData 声明..."
if grep -q "void MAX30102_AddData" max30102.h; then
    echo "  ✓ MAX30102_AddData 函数声明已添加"
else
    echo "  ✗ MAX30102_AddData 函数声明缺失"
    exit 1
fi

# 检查 osal_mdelay 替换为 osDelay
echo "  检查 osal_mdelay 替换为 osDelay..."
if grep -q "osal_mdelay" max30102.c; then
    echo "  ✗ max30102.c 中仍有 osal_mdelay"
    exit 1
else
    echo "  ✓ max30102.c 中的 osal_mdelay 已替换为 osDelay"
fi

if grep -q "osal_mdelay" max30102_simple_test.c; then
    echo "  ✗ max30102_simple_test.c 中仍有 osal_mdelay"
    exit 1
else
    echo "  ✓ max30102_simple_test.c 中的 osal_mdelay 已替换为 osDelay"
fi

if grep -q "osal_mdelay" max30102_test.c; then
    echo "  ✗ max30102_test.c 中仍有 osal_mdelay"
    exit 1
else
    echo "  ✓ max30102_test.c 中的 osal_mdelay 已替换为 osDelay"
fi

# 检查头文件包含
echo "  检查头文件包含..."
if grep -q "#include \"soc_osal.h\"" max30102.c; then
    echo "  ✓ max30102.c 已包含 soc_osal.h"
else
    echo "  ✗ max30102.c 缺少 soc_osal.h"
    exit 1
fi

echo ""
echo "2. 语法检查..."

# 检查C文件的基本语法
echo "  检查 max30102.c..."
if gcc -fsyntax-only -I. -I../../../../src/include max30102.c 2>/dev/null; then
    echo "  ✓ max30102.c 语法正确"
else
    echo "  ✗ max30102.c 语法错误"
    exit 1
fi

echo "  检查 max30102_simple_test.c..."
if gcc -fsyntax-only -I. -I../../../../src/include max30102_simple_test.c 2>/dev/null; then
    echo "  ✓ max30102_simple_test.c 语法正确"
else
    echo "  ✗ max30102_simple_test.c 语法错误"
    exit 1
fi

echo "  检查 max30102_test.c..."
if gcc -fsyntax-only -I. -I../../../../src/include max30102_test.c 2>/dev/null; then
    echo "  ✓ max30102_test.c 语法正确"
else
    echo "  ✗ max30102_test.c 语法错误"
    exit 1
fi

echo ""
echo "3. 函数声明检查..."

# 检查函数声明是否完整
required_functions=(
    "MAX30102_Init"
    "MAX30102_Reset"
    "MAX30102_ReadRegister"
    "MAX30102_WriteRegister"
    "MAX30102_ReadFIFO"
    "MAX30102_GetTemperature"
    "MAX30102_GetHeartRateAndSpO2"
    "MAX30102_StartMeasurement"
    "MAX30102_StopMeasurement"
    "MAX30102_AddData"
)

for func in "${required_functions[@]}"; do
    if grep -q "$func" max30102.h; then
        echo "  ✓ $func 已声明"
    else
        echo "  ✗ $func 未声明"
        exit 1
    fi
done

echo ""
echo "4. 修复总结..."

echo "修复的问题:"
echo "  - 添加了 MAX30102_AddData 函数声明到 max30102.h"
echo "  - 将所有 osal_mdelay 替换为 osDelay"
echo "  - 添加了 soc_osal.h 头文件包含"

echo ""
echo "=== 修复验证完成 ==="
echo "结束时间: $(date)"
echo ""
echo "所有编译错误已修复！"
echo "现在可以尝试编译项目了。" 