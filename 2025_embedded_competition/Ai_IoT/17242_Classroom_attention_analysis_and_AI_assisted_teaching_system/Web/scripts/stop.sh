#!/bin/bash
"""
LLM教学助手服务停止脚本
"""

# 切换到项目根目录
cd "$(dirname "$0")/.."

echo "🛑 停止LLM教学助手服务..."

if [ -f teachas.pid ]; then
    PID=$(cat teachas.pid)
    kill $PID 2>/dev/null
    rm teachas.pid
    echo "✅ 服务已停止"
else
    echo "⚠️ 未找到运行中的服务"
fi 