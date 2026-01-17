#!/bin/bash

echo "🚀 启动课堂注意力分析系统..."

# 切换到项目目录
cd /root/TeachAs_Code

# 杀死可能存在的进程
pkill -f "attention_backend"
sleep 2

# 启动系统
echo "🎯 启动后端服务..."
python3 simple_start.py &
BACKEND_PID=$!

echo "⏳ 等待后端启动..."
sleep 5

# 测试API连接
echo "🔍 测试API连接..."
if curl -s http://localhost:8000/health > /dev/null; then
    echo "✅ 后端API正常运行"
    
    # 测试数据状态
    echo "📊 检查测试数据状态..."
    curl -s http://localhost:8000/api/test/status
    
    echo ""
    echo "🌐 系统已启动，可以访问以下页面："
    echo "  📊 注意力仪表板: http://localhost:8000/attention_dashboard.html"
    echo "  👩‍🏫 教师仪表板: http://localhost:8000/teacher_dashboard.html"
    echo "  🌡️ 环境监测: http://localhost:8000/environment_monitor.html"
    echo "  🔐 登录页面: http://localhost:8000/login.html"
    echo ""
    echo "✨ 所有前端页面的API配置已修复，图表应该能正常显示"
    
else
    echo "❌ 后端启动失败"
    kill $BACKEND_PID 2>/dev/null
fi 