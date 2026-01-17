#!/usr/bin/env python3
"""
AI智能教学分析系统 - 快速启动脚本
一键启动完整的AI教学分析系统
"""

import os
import sys
import subprocess
import webbrowser
import time
from pathlib import Path

def print_banner():
    """打印系统横幅"""
    banner = """
╔══════════════════════════════════════════════════════════════╗
║                🤖 AI智能教学分析系统 v2.0                    ║
║                                                              ║
║    📊 实时课堂数据分析    🧠 DeepSeek AI驱动               ║
║    👤 学生画像分析        🎯 教学策略推荐                  ║
║    🔥 注意力热力图        📈 趋势预测分析                  ║
║    🤔 困惑度分析          💡 智能优化建议                  ║
║                                                              ║
║           🏫 服务器: 124.71.189.122:8000                    ║
║           🌟 Powered by DeepSeek AI & Huawei IoT            ║
╚══════════════════════════════════════════════════════════════╝
    """
    print(banner)

def check_dependencies():
    """检查依赖项"""
    print("🔍 检查系统依赖...")
    
    required_packages = ['requests', 'openai']
    missing_packages = []
    
    for package in required_packages:
        try:
            __import__(package)
            print(f"✅ {package} - 已安装")
        except ImportError:
            missing_packages.append(package)
            print(f"❌ {package} - 未安装")
    
    if missing_packages:
        print(f"\n⚠️ 缺少依赖包: {', '.join(missing_packages)}")
        print("正在安装依赖...")
        
        for package in missing_packages:
            try:
                subprocess.check_call([sys.executable, '-m', 'pip', 'install', package])
                print(f"✅ {package} - 安装成功")
            except subprocess.CalledProcessError:
                print(f"❌ {package} - 安装失败")
                return False
    
    print("✅ 所有依赖项检查完成")
    return True

def start_backend():
    """启动后端服务"""
    print("\n🚀 启动AI教学分析后端服务...")
    
    backend_path = Path("backend/attention_backend.py")
    if not backend_path.exists():
        print("❌ 后端文件不存在，请检查文件路径")
        return None
    
    try:
        # 启动后端进程
        process = subprocess.Popen(
            [sys.executable, str(backend_path)],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True
        )
        
        print("✅ 后端服务启动中...")
        print("📡 监听端口: 8000")
        print("🔗 服务地址: http://124.71.189.122:8000")
        
        return process
        
    except Exception as e:
        print(f"❌ 后端启动失败: {e}")
        return None

def wait_for_server(url="http://124.71.189.122:8000", timeout=30):
    """等待服务器启动"""
    print(f"\n⏳ 等待服务器启动 (超时: {timeout}秒)...")
    
    import requests
    
    for i in range(timeout):
        try:
            response = requests.get(f"{url}/health", timeout=2)
            if response.status_code == 200:
                print("✅ 服务器启动成功!")
                return True
        except:
            pass
        
        print(f"⏳ 等待中... ({i+1}/{timeout})")
        time.sleep(1)
    
    print("❌ 服务器启动超时")
    return False

def open_browser():
    """打开浏览器"""
    print("\n🌐 打开AI教学分析系统...")
    
    urls_to_try = [
        "http://124.71.189.122:8000/index.html",
        "http://124.71.189.122:8000",
        "http://localhost:8000",
        "http://127.0.0.1:8000"
    ]
    
    for url in urls_to_try:
        try:
            webbrowser.open(url)
            print(f"✅ 浏览器已打开: {url}")
            break
        except:
            continue
    else:
        print("⚠️ 无法自动打开浏览器，请手动访问:")
        print("   http://124.71.189.122:8000")

def show_system_info():
    """显示系统信息"""
    print("\n" + "="*60)
    print("📋 AI智能教学分析系统功能概览")
    print("="*60)
    
    features = [
        ("🧠 AI智能分析助手", "实时课堂分析，DeepSeek AI驱动"),
        ("👤 AI学生画像分析", "个性化学习行为分析与建议"),
        ("🔥 AI注意力热力图", "座位级可视化分析"),
        ("🎯 AI教学策略推荐", "智能教学方法优化"),
        ("🤔 AI困惑度分析", "知识理解图谱生成"),
        ("📈 AI趋势预测", "学习效果预测与评估"),
        ("📊 实时数据监控", "课堂状态实时追踪"),
        ("🔗 华为云IoT集成", "设备命令下发支持")
    ]
    
    for name, desc in features:
        print(f"{name:20} - {desc}")
    
    print("="*60)
    print("🎯 系统状态:")
    print("   • 后端服务: http://124.71.189.122:8000")
    print("   • AI分析: DeepSeek API集成")
    print("   • 数据库: MySQL连接")
    print("   • IoT平台: 华为云IoT")
    print("="*60)

def show_quick_test_commands():
    """显示快速测试命令"""
    print("\n🧪 快速测试命令:")
    print("="*60)
    
    commands = [
        ("python test_ai_system.py", "完整AI功能测试"),
        ("python quick_ai_test.py", "快速AI分析测试"),
        ("python test_dashboard_assistant.py", "仪表板助手测试"),
        ("curl http://124.71.189.122:8000/health", "健康检查"),
        ("curl http://124.71.189.122:8000/api/attention/summary", "数据概览")
    ]
    
    for cmd, desc in commands:
        print(f"• {cmd}")
        print(f"  └─ {desc}")
    
    print("="*60)

def main():
    """主函数"""
    print_banner()
    
    print("🎓 欢迎使用AI智能教学分析系统!")
    print("⏰ 启动时间:", time.strftime('%Y-%m-%d %H:%M:%S'))
    
    # 检查依赖项
    if not check_dependencies():
        print("❌ 依赖项检查失败，无法启动系统")
        return
    
    # 显示启动选项
    print("\n📋 启动选项:")
    print("1. 🚀 启动完整系统 (后端 + 前端)")
    print("2. 🌐 仅打开前端页面")
    print("3. 🧪 运行系统测试")
    print("4. 📊 显示系统信息")
    print("5. ❌ 退出")
    
    while True:
        choice = input("\n请选择操作 (1-5): ").strip()
        
        if choice == "1":
            # 启动完整系统
            backend_process = start_backend()
            if backend_process:
                if wait_for_server():
                    open_browser()
                    show_system_info()
                    show_quick_test_commands()
                    
                    print("\n🎯 系统已启动! 按 Ctrl+C 停止服务")
                    try:
                        backend_process.wait()
                    except KeyboardInterrupt:
                        print("\n🛑 正在停止服务...")
                        backend_process.terminate()
                        print("✅ 服务已停止")
                else:
                    print("❌ 服务器启动失败")
            break
            
        elif choice == "2":
            # 仅打开前端
            open_browser()
            show_system_info()
            break
            
        elif choice == "3":
            # 运行测试
            print("\n🧪 启动系统测试...")
            try:
                subprocess.run([sys.executable, "test_ai_system.py"])
            except FileNotFoundError:
                print("❌ 测试文件不存在")
            break
            
        elif choice == "4":
            # 显示系统信息
            show_system_info()
            show_quick_test_commands()
            
        elif choice == "5":
            print("👋 再见!")
            break
            
        else:
            print("❌ 无效选择，请输入 1-5")

if __name__ == "__main__":
    main() 