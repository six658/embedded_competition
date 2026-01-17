#!/usr/bin/env python3
"""
依赖安装脚本
"""

import subprocess
import sys

def install_package(package):
    """安装Python包"""
    try:
        subprocess.check_call([sys.executable, '-m', 'pip', 'install', package])
        return True
    except subprocess.CalledProcessError:
        return False

def main():
    """主函数"""
    print("🔧 安装注意力分析系统依赖...")
    
    packages = [
        'Flask==3.0.0',
        'mysql-connector-python==8.2.0', 
        'requests==2.31.0',
        'flask-cors==4.0.0'
    ]
    
    for package in packages:
        print(f"📦 安装 {package}...")
        if install_package(package):
            print(f"✅ {package} 安装成功")
        else:
            print(f"❌ {package} 安装失败")
    
    print("\n✅ 依赖安装完成！")
    print("现在可以运行: python3 simple_start.py")

if __name__ == "__main__":
    main() 