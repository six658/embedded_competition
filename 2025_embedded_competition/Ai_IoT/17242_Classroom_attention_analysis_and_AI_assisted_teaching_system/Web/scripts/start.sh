#!/bin/bash
"""
课堂注意力分析系统启动脚本
"""

# 切换到项目根目录
cd "$(dirname "$0")/.."

echo "🎓 启动课堂注意力分析系统..."

# 检查虚拟环境
if [ -d "venv" ]; then
    echo "📦 激活虚拟环境..."
    source venv/bin/activate
    echo "✅ 虚拟环境已激活: $(python --version)"
else
    echo "⚠️ 未找到虚拟环境，建议先运行 ./scripts/setup_env.sh"
    exit 1
fi

# 检查Python依赖
echo "🔍 检查Python依赖..."
if ! python -c "import mysql.connector" 2>/dev/null; then
    echo "📦 安装Python依赖..."
    pip install -r config/requirements.txt
fi

# 检查MySQL连接
echo "🗄️ 检查MySQL连接..."
if ! mysql -u root -p123456 -e "SELECT 1;" 2>/dev/null; then
    echo "⚠️ MySQL连接失败，请检查数据库配置"
fi

# 启动注意力分析后端服务
echo "📡 启动注意力分析后端服务..."
cd backend
python attention_backend.py &
echo $! > ../teachas.pid

echo "✅ 注意力分析系统已启动，PID: $(cat ../teachas.pid)"
echo "🌐 系统首页: http://localhost:8000"
echo "📊 注意力仪表板: http://localhost:8000/attention_dashboard.html"
echo "⚕️ 健康检查: http://localhost:8000/health"

# 返回项目根目录
cd .. 