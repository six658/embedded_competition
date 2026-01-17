#!/usr/bin/env python3
"""
测试时间戳和数据路由修复
"""

import json
import requests
import time
from datetime import datetime

def print_with_timestamp(message):
    """带时间戳的打印函数"""
    timestamp = datetime.now().strftime('%Y-%m-%d %H:%M:%S')
    print(f"[{timestamp}] {message}")

def test_environment_api():
    """测试环境数据API"""
    print_with_timestamp("🧪 测试环境数据API...")
    
    url = "http://localhost:8000/api/environment"
    test_data = {
        "test": True,
        "device_id": "6863ec64d582f200183702db_em_monitor", 
        "temperature": 25.5,
        "humidity": 60.0,
        "timestamp": datetime.now().isoformat()
    }
    
    try:
        print_with_timestamp(f"发送数据到: {url}")
        print_with_timestamp(f"数据内容: {json.dumps(test_data, indent=2)}")
        
        response = requests.post(url, json=test_data, timeout=5)
        print_with_timestamp(f"响应状态码: {response.status_code}")
        print_with_timestamp(f"响应内容: {response.text}")
        
        return response.status_code == 200
        
    except requests.exceptions.RequestException as e:
        print_with_timestamp(f"❌ 请求失败: {e}")
        return False

def test_attention_api_with_env_data():
    """测试注意力API接收环境数据（应该被重定向）"""
    print_with_timestamp("🧪 测试注意力API接收环境数据...")
    
    url = "http://localhost:8000/api/attention"
    # 模拟华为云IoT发送的环境数据格式
    huawei_env_data = {
        "resource": "device.property",
        "event": "report",
        "event_time": "20250703T021205Z",
        "notify_data": {
            "header": {
                "device_id": "6863ec64d582f200183702db_em_monitor",
                "app_id": "c94059ccc0a44a71b44afb909d95a1de"
            },
            "body": {
                "services": [{
                    "service_id": "Environment",
                    "properties": {
                        "temperature": 32.1,
                        "humidity": 45.2,
                        "combustibleGas": 0
                    }
                }]
            }
        }
    }
    
    try:
        print_with_timestamp(f"发送环境数据到注意力API: {url}")
        print_with_timestamp("期望: 应该被智能重定向到环境数据处理")
        
        response = requests.post(url, json=huawei_env_data, timeout=5)
        print_with_timestamp(f"响应状态码: {response.status_code}")
        print_with_timestamp(f"响应内容: {response.text}")
        
        return response.status_code == 200
        
    except requests.exceptions.RequestException as e:
        print_with_timestamp(f"❌ 请求失败: {e}")
        return False

def test_health_check():
    """测试健康检查"""
    print_with_timestamp("🩺 测试系统健康检查...")
    
    try:
        response = requests.get("http://localhost:8000/health", timeout=5)
        print_with_timestamp(f"健康检查状态: {response.status_code}")
        
        if response.status_code == 200:
            health_data = response.json()
            print_with_timestamp(f"系统状态: {health_data.get('status')}")
            print_with_timestamp(f"数据库状态: {health_data.get('database')}")
            return True
        else:
            print_with_timestamp("❌ 系统健康检查失败")
            return False
            
    except requests.exceptions.RequestException as e:
        print_with_timestamp(f"❌ 健康检查失败: {e}")
        return False

def main():
    """主测试函数"""
    print_with_timestamp("="*60)
    print_with_timestamp("时间戳和数据路由修复验证测试")
    print_with_timestamp("="*60)
    
    # 测试系统健康
    health_ok = test_health_check()
    print_with_timestamp("")
    
    if not health_ok:
        print_with_timestamp("❌ 系统未启动或健康检查失败，停止测试")
        return
    
    # 测试环境数据API
    env_test_ok = test_environment_api()
    print_with_timestamp("")
    
    # 等待1秒
    time.sleep(1)
    
    # 测试注意力API的环境数据重定向
    redirect_test_ok = test_attention_api_with_env_data()
    print_with_timestamp("")
    
    # 总结结果
    print_with_timestamp("📊 测试结果总结:")
    print_with_timestamp(f"✅ 系统健康检查: {'通过' if health_ok else '失败'}")
    print_with_timestamp(f"✅ 环境数据API: {'通过' if env_test_ok else '失败'}")
    print_with_timestamp(f"✅ 数据路由重定向: {'通过' if redirect_test_ok else '失败'}")
    print_with_timestamp("")
    
    if all([health_ok, env_test_ok, redirect_test_ok]):
        print_with_timestamp("🎉 所有测试通过！修复生效！")
    else:
        print_with_timestamp("⚠️ 部分测试失败，需要进一步检查")
    
    print_with_timestamp("")
    print_with_timestamp("💡 观察要点:")
    print_with_timestamp("1. 所有日志输出都应该包含时间戳格式: [YYYY-MM-DD HH:MM:SS]")
    print_with_timestamp("2. 环境数据应该被正确处理而不是产生错误")
    print_with_timestamp("3. 发送到注意力API的环境数据应该被智能重定向")
    print_with_timestamp("="*60)

if __name__ == "__main__":
    main() 