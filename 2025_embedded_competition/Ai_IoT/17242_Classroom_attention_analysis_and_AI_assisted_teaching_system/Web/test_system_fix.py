#!/usr/bin/env python3
"""
测试系统修复后的功能
"""

import requests
import json
import time
import subprocess

def check_system_status():
    """检查系统状态"""
    print("🔍 检查系统状态...")
    
    # 检查进程
    try:
        result = subprocess.run(['ps', 'aux'], capture_output=True, text=True)
        attention_processes = [line for line in result.stdout.split('\n') 
                             if 'attention_backend.py' in line and 'python' in line]
        
        if attention_processes:
            print(f"✅ 发现 {len(attention_processes)} 个注意力系统进程")
            for proc in attention_processes:
                print(f"   {proc}")
        else:
            print("❌ 未发现注意力系统进程")
            return False
    except Exception as e:
        print(f"❌ 检查进程失败: {e}")
        return False
    
    # 检查端口
    try:
        result = subprocess.run(['netstat', '-tulpn'], capture_output=True, text=True)
        port_8000 = [line for line in result.stdout.split('\n') if ':8000' in line and 'LISTEN' in line]
        
        if port_8000:
            print("✅ 端口8000正在监听")
            for port in port_8000:
                print(f"   {port}")
        else:
            print("❌ 端口8000未在监听")
            return False
    except Exception as e:
        print(f"❌ 检查端口失败: {e}")
        return False
    
    return True

def test_health_check():
    """测试健康检查"""
    print("\n🏥 测试健康检查...")
    try:
        response = requests.get('http://localhost:8000/health', timeout=5)
        if response.status_code == 200:
            data = response.json()
            print(f"✅ 健康检查成功: {data}")
            return True
        else:
            print(f"❌ 健康检查失败: {response.status_code}")
            return False
    except Exception as e:
        print(f"❌ 健康检查错误: {e}")
        return False

def test_environment_data():
    """测试环境数据接收"""
    print("\n🌡️ 测试环境数据接收...")
    
    env_data = {
        "services": [{
            "service_id": "Environment",
            "properties": {
                "temperature": 25.5,
                "humidity": 65.2,
                "combustibleGas": 0.1
            }
        }]
    }
    
    try:
        response = requests.post(
            'http://localhost:8000/api/attention',
            json=env_data,
            headers={'Content-Type': 'application/json'},
            timeout=10
        )
        
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {response.text}")
        
        if response.status_code == 200:
            print("✅ 环境数据接收成功")
            return True
        else:
            print(f"❌ 环境数据接收失败: {response.status_code}")
            return False
    except Exception as e:
        print(f"❌ 环境数据测试错误: {e}")
        return False

def test_student_attention_data():
    """测试学生注意力数据接收"""
    print("\n👨‍🎓 测试学生注意力数据接收...")
    
    attention_data = {
        "student_id": "TEST001",
        "score": 85,
        "timestamp": "2025-07-06T16:00:00"
    }
    
    try:
        response = requests.post(
            'http://localhost:8000/api/attention',
            json=attention_data,
            headers={'Content-Type': 'application/json'},
            timeout=10
        )
        
        print(f"响应状态码: {response.status_code}")
        print(f"响应内容: {response.text}")
        
        if response.status_code == 200:
            data = response.json()
            print("✅ 学生注意力数据接收成功")
            print(f"   学生ID: {data.get('student_id')}")
            print(f"   分数: {data.get('score')}")
            print(f"   IoT命令发送: {data.get('iot_command_sent')}")
            return True
        else:
            print(f"❌ 学生注意力数据接收失败: {response.status_code}")
            return False
    except Exception as e:
        print(f"❌ 学生注意力数据测试错误: {e}")
        return False

def restart_system():
    """重启系统"""
    print("\n🔄 重启系统...")
    
    # 停止现有进程
    try:
        subprocess.run(['pkill', '-f', 'attention_backend.py'], timeout=5)
        print("🛑 已停止现有进程")
        time.sleep(2)
    except Exception as e:
        print(f"⚠️ 停止进程可能失败: {e}")
    
    # 启动新进程
    try:
        process = subprocess.Popen(['python3', 'backend/attention_backend.py'], 
                                 cwd='/root/TeachAs_Code')
        print(f"🚀 系统重启成功, PID: {process.pid}")
        time.sleep(3)  # 等待启动
        return True
    except Exception as e:
        print(f"❌ 系统重启失败: {e}")
        return False

def main():
    """主测试函数"""
    print("🎯 课堂注意力分析系统修复验证测试")
    print("=" * 50)
    
    # 检查系统状态
    if not check_system_status():
        print("\n⚠️ 系统未运行，尝试重启...")
        if not restart_system():
            print("❌ 无法启动系统，退出测试")
            return
    
    time.sleep(2)
    
    # 测试健康检查
    if not test_health_check():
        print("❌ 健康检查失败，退出测试")
        return
    
    # 测试环境数据接收（修复的功能）
    env_success = test_environment_data()
    
    # 测试学生注意力数据接收
    attention_success = test_student_attention_data()
    
    # 总结
    print("\n" + "=" * 50)
    print("📊 测试结果总结:")
    print(f"   🌡️ 环境数据接收: {'✅ 成功' if env_success else '❌ 失败'}")
    print(f"   👨‍🎓 学生注意力数据接收: {'✅ 成功' if attention_success else '❌ 失败'}")
    
    if env_success and attention_success:
        print("\n🎉 所有测试通过！系统修复成功！")
        print("📡 华为云IoT平台现在可以正常发送:")
        print("   🌡️ 环境数据 (温度、湿度、可燃气体等)")
        print("   👨‍🎓 学生注意力评分数据 (会转发给设备)")
    else:
        print("\n⚠️ 部分测试失败，需要进一步调试")

if __name__ == "__main__":
    main() 