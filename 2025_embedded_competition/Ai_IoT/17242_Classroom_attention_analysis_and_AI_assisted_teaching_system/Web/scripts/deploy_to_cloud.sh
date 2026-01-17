#!/bin/bash
# 课堂注意力分析系统 - 云端部署脚本
# 适用于华为云服务器 (Ubuntu/CentOS)

set -e

echo "🌍 课堂注意力分析系统 - 云端部署开始"
echo "========================================"

# 获取公网IP
PUBLIC_IP=""
if command -v curl &> /dev/null; then
    PUBLIC_IP=$(curl -s ifconfig.me || curl -s ipinfo.io/ip || echo "")
fi

if [ -z "$PUBLIC_IP" ]; then
    echo "⚠️  无法自动获取公网IP，请手动设置"
    read -p "请输入您的华为云服务器公网IP: " PUBLIC_IP
fi

echo "🌐 检测到公网IP: $PUBLIC_IP"

# 1. 检查系统环境
echo ""
echo "1️⃣  检查系统环境..."

# 检查Python
if ! command -v python3 &> /dev/null; then
    echo "❌ Python3 未安装"
    echo "请先安装Python3: sudo apt update && sudo apt install python3 python3-pip"
    exit 1
fi

# 检查pip
if ! command -v pip3 &> /dev/null; then
    echo "❌ pip3 未安装"
    echo "请先安装pip3: sudo apt install python3-pip"
    exit 1
fi

echo "✅ Python环境检查完成"

# 2. 安装依赖
echo ""
echo "2️⃣  安装Python依赖..."
pip3 install mysql-connector-python

echo "✅ 依赖安装完成"

# 3. 配置环境变量
echo ""
echo "3️⃣  配置环境变量..."

# 创建环境配置文件
cat > .env << EOF
# 课堂注意力分析系统 - 云端配置
# 服务器配置
SERVER_HOST=0.0.0.0
SERVER_PORT=8000
PUBLIC_HOST=$PUBLIC_IP

# 数据库配置
DB_HOST=localhost
DB_PORT=3306
DB_USER=root
DB_PASSWORD=123456
DB_NAME=LLM_Teach_assist

# 其他配置
LOG_LEVEL=INFO
ENABLE_CORS=True
ALLOWED_ORIGINS=*
EOF

echo "✅ 环境变量配置完成"

# 4. 配置防火墙
echo ""
echo "4️⃣  配置防火墙..."

# Ubuntu/Debian
if command -v ufw &> /dev/null; then
    echo "配置Ubuntu防火墙(ufw)..."
    sudo ufw allow 8000/tcp
    sudo ufw allow 3306/tcp
    echo "✅ UFW防火墙配置完成"
fi

# CentOS/RHEL
if command -v firewall-cmd &> /dev/null; then
    echo "配置CentOS防火墙(firewalld)..."
    sudo firewall-cmd --permanent --add-port=8000/tcp
    sudo firewall-cmd --permanent --add-port=3306/tcp
    sudo firewall-cmd --reload
    echo "✅ Firewalld防火墙配置完成"
fi

# 5. 创建systemd服务
echo ""
echo "5️⃣  创建系统服务..."

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BACKEND_DIR="$SCRIPT_DIR/backend"

# 创建systemd服务文件
sudo tee /etc/systemd/system/attention-system.service > /dev/null << EOF
[Unit]
Description=课堂注意力分析系统
After=network.target mysql.service
Requires=network.target

[Service]
Type=simple
User=root
WorkingDirectory=$BACKEND_DIR
ExecStart=/usr/bin/python3 $BACKEND_DIR/attention_backend.py
Restart=always
RestartSec=3
Environment=PUBLIC_HOST=$PUBLIC_IP
Environment=SERVER_HOST=0.0.0.0
Environment=SERVER_PORT=8000

# 日志配置
StandardOutput=journal
StandardError=journal
SyslogIdentifier=attention-system

[Install]
WantedBy=multi-user.target
EOF

# 重新加载systemd并启用服务
sudo systemctl daemon-reload
sudo systemctl enable attention-system

echo "✅ 系统服务配置完成"

# 6. 检查MySQL
echo ""
echo "6️⃣  检查MySQL数据库..."

if ! systemctl is-active --quiet mysql && ! systemctl is-active --quiet mysqld; then
    echo "⚠️  MySQL服务未运行，尝试启动..."
    sudo systemctl start mysql 2>/dev/null || sudo systemctl start mysqld 2>/dev/null || echo "❌ MySQL启动失败"
fi

# 检查数据库连接
if command -v mysql &> /dev/null; then
    echo "✅ MySQL已安装"
    
    # 创建数据库
    mysql -u root -p123456 -e "CREATE DATABASE IF NOT EXISTS LLM_Teach_assist CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;" 2>/dev/null || echo "⚠️  数据库创建可能失败，请手动检查"
else
    echo "❌ MySQL未安装，请先安装MySQL"
fi

# 7. 创建启动脚本
echo ""
echo "7️⃣  创建便捷启动脚本..."

cat > start_cloud_system.sh << 'EOF'
#!/bin/bash
# 启动云端注意力分析系统

echo "🌍 启动课堂注意力分析系统(云端版)..."

# 加载环境变量
if [ -f .env ]; then
    export $(cat .env | grep -v '^#' | xargs)
fi

# 启动系统服务
sudo systemctl start attention-system

# 显示状态
echo ""
echo "📊 系统状态:"
sudo systemctl status attention-system --no-pager -l

echo ""
echo "🌍 访问地址:"
echo "  📊 注意力仪表板: http://$PUBLIC_HOST:8000"
echo "  📡 数据接收API: http://$PUBLIC_HOST:8000/api/attention"
echo "  ⚕️ 健康检查: http://$PUBLIC_HOST:8000/health"

echo ""
echo "📝 日志查看:"
echo "  sudo journalctl -u attention-system -f"
EOF

chmod +x start_cloud_system.sh

# 创建停止脚本
cat > stop_cloud_system.sh << 'EOF'
#!/bin/bash
# 停止云端注意力分析系统

echo "🛑 停止课堂注意力分析系统..."
sudo systemctl stop attention-system
echo "✅ 系统已停止"
EOF

chmod +x stop_cloud_system.sh

echo "✅ 便捷脚本创建完成"

# 8. 华为云安全组提醒
echo ""
echo "8️⃣  华为云安全组配置提醒..."
echo "⚠️  请在华为云控制台配置安全组规则:"
echo "   1. 登录华为云控制台"
echo "   2. 进入 云服务器ECS → 安全组"
echo "   3. 找到您的安全组，点击 '配置规则'"
echo "   4. 添加入方向规则:"
echo "      - 端口: 8000"
echo "      - 协议: TCP"
echo "      - 源地址: 0.0.0.0/0 (或指定IP段)"
echo "      - 描述: 注意力分析系统"

# 部署完成
echo ""
echo "🎉 云端部署完成!"
echo "========================================"
echo "🌍 公网访问地址:"
echo "  📊 注意力仪表板: http://$PUBLIC_IP:8000"
echo "  📡 数据接收API: http://$PUBLIC_IP:8000/api/attention"
echo "  ⚕️ 健康检查: http://$PUBLIC_IP:8000/health"
echo ""
echo "🚀 启动系统:"
echo "  ./start_cloud_system.sh"
echo ""
echo "🛑 停止系统:"
echo "  ./stop_cloud_system.sh"
echo ""
echo "📝 查看日志:"
echo "  sudo journalctl -u attention-system -f"
echo ""
echo "⚠️  重要提醒:"
echo "  1. 请确保华为云安全组已开放8000端口"
echo "  2. 请确保MySQL数据库正常运行"
echo "  3. 如有问题请查看系统日志"
echo "========================================" 