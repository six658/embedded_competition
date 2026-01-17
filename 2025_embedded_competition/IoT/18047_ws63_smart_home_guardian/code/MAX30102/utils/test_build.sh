#!/bin/bash

# MAX30102 项目快速测试脚本
# 用于验证项目是否可以正常编译

echo "=== MAX30102 项目编译测试 ==="
echo "开始时间: $(date)"
echo ""

# 检查必要文件是否存在
echo "1. 检查项目文件..."
required_files=(
    "max30102.h"
    "max30102.c"
    "max30102_simple_test.c"
    "CMakeLists.txt"
    "README.md"
)

for file in "${required_files[@]}"; do
    if [ -f "$file" ]; then
        echo "  ✓ $file 存在"
    else
        echo "  ✗ $file 不存在"
        exit 1
    fi
done

echo ""
echo "2. 检查代码语法..."

# 检查C文件的基本语法
echo "  检查 max30102.c..."
if gcc -fsyntax-only -I. max30102.c 2>/dev/null; then
    echo "  ✓ max30102.c 语法正确"
else
    echo "  ✗ max30102.c 语法错误"
    exit 1
fi

echo "  检查 max30102_simple_test.c..."
if gcc -fsyntax-only -I. max30102_simple_test.c 2>/dev/null; then
    echo "  ✓ max30102_simple_test.c 语法正确"
else
    echo "  ✗ max30102_simple_test.c 语法错误"
    exit 1
fi

echo ""
echo "3. 检查头文件包含..."

# 检查头文件是否可以被正确包含
echo "  检查 max30102.h..."
if gcc -fsyntax-only -I. -c -x c /dev/null -include max30102.h 2>/dev/null; then
    echo "  ✓ max30102.h 可以正确包含"
else
    echo "  ✗ max30102.h 包含错误"
    exit 1
fi

echo ""
echo "4. 检查CMakeLists.txt..."
if [ -f "CMakeLists.txt" ]; then
    echo "  ✓ CMakeLists.txt 存在"
    echo "  内容预览:"
    head -5 CMakeLists.txt
else
    echo "  ✗ CMakeLists.txt 不存在"
    exit 1
fi

echo ""
echo "5. 项目结构检查完成"
echo ""

# 显示项目信息
echo "=== 项目信息 ==="
echo "项目名称: MAX30102 血氧检测"
echo "文件数量: $(ls -1 *.c *.h | wc -l)"
echo "代码行数: $(wc -l *.c *.h 2>/dev/null | tail -1 | awk '{print $1}')"
echo ""

echo "=== 编译测试完成 ==="
echo "结束时间: $(date)"
echo ""
echo "如果所有检查都通过，项目应该可以正常编译。"
echo "请按照 README.md 中的说明进行实际编译和测试。 