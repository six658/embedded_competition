#!/usr/bin/env python3
"""
课堂注意力分析系统启动脚本
支持本地和云端部署
"""

import os
import sys
import subprocess
import time

def load_env_file():
    """加载环境变量文件"""
    env_file = os.path.join(os.path.dirname(__file__), '.env')
    if os.path.exists(env_file):
        print("📋 加载环境配置文件...")
        with open(env_file, 'r') as f:
            for line in f:
                line = line.strip()
                if line and not line.startswith('#') and '=' in line:
                    key, value = line.split('=', 1)
                    os.environ[key] = value
        print("✅ 环境变量加载完成")

def detect_deployment_type():
    """检测部署类型"""
    public_host = os.getenv('PUBLIC_HOST', 'localhost')
    if public_host not in ['localhost', '127.0.0.1']:
        return 'cloud', public_host
    return 'local', 'localhost'

def check_cloud_requirements():
    """检查云端部署要求"""
    print("🌍 检查云端部署环境...")
    
    # 检查是否在云端服务器上
    try:
        import requests
        # 尝试获取云厂商元数据
        response = requests.get('http://169.254.169.254/latest/meta-data/instance-id', timeout=2)
        if response.status_code == 200:
            print("✅ 检测到云端环境")
            return True
    except:
        pass
    
    print("⚠️  未检测到云端环境，但将以云端模式启动")
    return True

def main():
    """主函数"""
    print("🎓 课堂注意力分析系统启动器")
    print("=" * 50)
    
    # 加载环境变量
    load_env_file()
    
    # 检测部署类型
    deployment_type, host = detect_deployment_type()
    
    if deployment_type == 'cloud':
        print(f"🌍 云端部署模式 - 公网IP: {host}")
        if not check_cloud_requirements():
            print("❌ 云端环境检查失败")
            return
    else:
        print("🏠 本地部署模式")
    
    # 获取脚本目录
    script_dir = os.path.dirname(os.path.abspath(__file__))
    backend_dir = os.path.join(script_dir, 'backend')
    
    # 检查必需文件
    required_files = [
        'backend/attention_backend.py',
        'backend/attention_database.py',
        'backend/config.py',
        'frontend/attention_dashboard.html'
    ]
    
    missing_files = []
    for file_path in required_files:
        full_path = os.path.join(script_dir, file_path)
        if not os.path.exists(full_path):
            missing_files.append(file_path)
    
    if missing_files:
        print("❌ 缺少必需文件:")
        for file_path in missing_files:
            print(f"  - {file_path}")
        print("\n请确保所有必需文件都存在。")
        return
    
    print("✅ 系统文件检查完成")
    
    # 检查Python模块
    required_modules = ['mysql.connector']
    missing_modules = []
    
    for module in required_modules:
        try:
            __import__(module)
        except ImportError:
            missing_modules.append(module)
    
    if missing_modules:
        print("❌ 缺少必需的Python模块:")
        for module in missing_modules:
            print(f"  - {module}")
        print("\n请运行以下命令安装:")
        print("pip install mysql-connector-python")
        
        # 云端部署时尝试自动安装
        if deployment_type == 'cloud':
            print("\n🔧 尝试自动安装依赖...")
            try:
                subprocess.run([sys.executable, '-m', 'pip', 'install', 'mysql-connector-python'], check=True)
                print("✅ 依赖安装成功")
            except subprocess.CalledProcessError:
                print("❌ 自动安装失败，请手动安装")
                return
        else:
            return
    
    print("✅ Python模块检查完成")
    
    # 切换到backend目录
    os.chdir(backend_dir)
    
    # 设置环境变量
    if deployment_type == 'cloud':
        os.environ['PUBLIC_HOST'] = host
        os.environ['SERVER_HOST'] = '0.0.0.0'
    
    # 启动服务
    print("\n🚀 启动课堂注意力分析系统...")
    print("📍 工作目录:", backend_dir)
    
    if deployment_type == 'cloud':
        port = os.getenv('SERVER_PORT', '8000')
        print(f"🌍 云端访问地址:")
        print(f"  📊 注意力仪表板: http://{host}:{port}")
        print(f"  📡 数据接收API: http://{host}:{port}/api/attention")
        print(f"  ⚕️ 健康检查: http://{host}:{port}/health")
        print("\n⚠️  确保华为云安全组已开放8000端口！")
    else:
        print("🌐 本地访问地址: http://localhost:8000")
        print("📊 仪表板: http://localhost:8000/attention_dashboard.html")
    
    print("\n按 Ctrl+C 停止服务")
    print("=" * 50)
    
    try:
        # 启动后端服务
        subprocess.run([sys.executable, 'attention_backend.py'], check=True)
    except KeyboardInterrupt:
        print("\n👋 系统已停止")
    except Exception as e:
        print(f"\n❌ 启动失败: {e}")
        if deployment_type == 'cloud':
            print("云端部署故障排除:")
            print("1. 检查MySQL数据库是否运行: sudo systemctl status mysql")
            print("2. 检查防火墙设置: sudo ufw status")
            print("3. 检查华为云安全组配置")
            print("4. 查看详细日志: sudo journalctl -u attention-system -f")
        else:
            print("请检查数据库连接和系统配置")

if __name__ == "__main__":
    main() 