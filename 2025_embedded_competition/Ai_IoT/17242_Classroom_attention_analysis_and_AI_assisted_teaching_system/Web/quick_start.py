#!/usr/bin/env python3
"""
AI智能教学分析系统 - 快速启动脚本
最简单的启动方式
"""

import os
import sys
import subprocess
import time
from pathlib import Path

def main():
    print("🚀 启动AI智能教学分析系统...")
    
    # 切换到项目目录
    project_dir = Path(__file__).parent
    os.chdir(project_dir)
    
    # 检查后端文件
    backend_file = "backend/attention_backend.py"
    if not Path(backend_file).exists():
        print(f"❌ 后端文件不存在: {backend_file}")
        return
    
    print("📡 启动后端服务...")
    print("🌐 服务地址: http://localhost:8000")
    print("💡 按 Ctrl+C 停止服务")
    print("-" * 50)
    
    try:
        # 直接运行后端
        subprocess.run([sys.executable, backend_file])
    except KeyboardInterrupt:
        print("\n🛑 服务已停止")
    except Exception as e:
        print(f"❌ 启动失败: {e}")

if __name__ == "__main__":
    main() 