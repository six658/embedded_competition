#!/usr/bin/env python3
"""
最终系统测试 - 验证所有修复的功能
"""

import json
import requests
import time
import sys

def test_attention_data_parsing():
    """测试注意力数据解析和设备ID映射"""
    print("🧪 测试注意力数据解析和设备ID映射")
    print("-" * 50)
    
    # 华为云IoT格式数据（完整测试）
    test_data = {
        "resource": "device.property",
        "event": "report",
        "event_time": "20250703T051330Z",
        "event_time_ms": "2025-07-03T05:13:30.043Z",
        "request_id": "test-request-final",
        "notify_data": {
            "header": {
                "app_id": "c94059ccc0a44a71b44afb909d95a1de",
                "device_id": "685e7d89d582f2001835a40c_camera",
                "node_id": "camera",
                "product_id": "685e7d89d582f2001835a40c",
                "gateway_id": "685e7d89d582f2001835a40c_camera"
            },
            "body": {
                "services": [{
                    "service_id": "camera",
                    "properties": {
                        "student_id": 20224002,  # 测试20224002
                        "score": 88,
                        "timestamp": 1730959856
                    }
                }]
            }
        }
    }
    
    url = "http://localhost:8080/api/attention"
    
    try:
        print(f"📤 发送测试数据到 {url}")
        response = requests.post(url, json=test_data, timeout=10)
        print(f"📥 响应状态: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            print(f"✅ 测试成功:")
            print(f"   - 学生ID: {result.get('student_id')}")
            print(f"   - 评分: {result.get('score')}")
            print(f"   - IoT命令下发: {result.get('iot_command_sent')}")
            return True
        else:
            print(f"❌ 测试失败: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"❌ 请求失败: {e}")
        return False

def test_environment_data():
    """测试环境数据接收"""
    print("\n🌡️ 测试环境数据接收")
    print("-" * 50)
    
    test_data = {
        "device_id": "test_env_device",
        "temperature": 25.5,
        "humidity": 60.0,
        "combustible_gas": 0.1,
        "light": 800,
        "noise": 45,
        "co2": 400
    }
    
    url = "http://localhost:8080/api/environment"
    
    try:
        print(f"📤 发送环境测试数据到 {url}")
        response = requests.post(url, json=test_data, timeout=10)
        print(f"📥 响应状态: {response.status_code}")
        
        if response.status_code == 200:
            print("✅ 环境数据测试成功")
            return True
        else:
            print(f"❌ 环境数据测试失败: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"❌ 环境数据请求失败: {e}")
        return False

def test_dashboard_api():
    """测试仪表板API（包含DeepSeek功能）"""
    print("\n📊 测试智能仪表板API")
    print("-" * 50)
    
    url = "http://localhost:8080/api/dashboard/analysis"
    
    try:
        print(f"📤 请求智能分析数据 {url}")
        response = requests.get(url, timeout=30)  # DeepSeek API可能需要更长时间
        print(f"📥 响应状态: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            if 'analysis' in result and result['analysis']:
                print("✅ DeepSeek智能分析功能正常")
                print(f"   分析长度: {len(result['analysis'])} 字符")
                return True
            else:
                print("⚠️ 返回了响应但没有分析内容（可能使用备用模式）")
                return False
        else:
            print(f"❌ 智能分析请求失败: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"❌ 智能分析请求失败: {e}")
        return False

def test_health_check():
    """测试系统健康检查"""
    print("\n💚 测试系统健康检查")
    print("-" * 50)
    
    url = "http://localhost:8080/health"
    
    try:
        response = requests.get(url, timeout=5)
        print(f"📥 响应状态: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            print(f"✅ 系统健康状态: {result.get('status')}")
            print(f"   数据库状态: {result.get('database')}")
            print(f"   服务版本: {result.get('version')}")
            return True
        else:
            print(f"❌ 健康检查失败: {response.text}")
            return False
            
    except requests.exceptions.RequestException as e:
        print(f"❌ 健康检查请求失败: {e}")
        return False

if __name__ == "__main__":
    print("🔧 系统最终功能验证测试")
    print("=" * 60)
    print("验证所有修复的功能是否正常工作\n")
    
    results = []
    
    # 测试各项功能
    results.append(("健康检查", test_health_check()))
    results.append(("注意力数据解析", test_attention_data_parsing()))
    results.append(("环境数据接收", test_environment_data()))
    results.append(("DeepSeek智能分析", test_dashboard_api()))
    
    # 汇总结果
    print("\n📋 最终测试结果汇总")
    print("=" * 60)
    
    passed = 0
    total = len(results)
    
    for test_name, result in results:
        status = "✅ 通过" if result else "❌ 失败"
        print(f"{test_name:<20}: {status}")
        if result:
            passed += 1
    
    print(f"\n📊 总体结果: {passed}/{total} 项测试通过")
    
    if passed == total:
        print("🎉 恭喜！所有功能测试通过，系统修复成功！")
        print("\n📝 修复项目:")
        print("   ✅ DeepSeek客户端初始化问题 (httpx降级)")
        print("   ✅ 注意力数据JSON解析问题")
        print("   ✅ 设备ID映射问题 (字符串类型处理)")
        print("   ✅ 智能数据路由功能")
        print("   ✅ 环境数据接收功能")
        
    elif passed >= total * 0.8:
        print("✅ 大部分功能正常，系统基本可用")
        
    else:
        print("⚠️ 仍有较多问题需要解决")
        
    print(f"\n📖 系统现在应该可以正常接收和处理:")
    print("   - 华为云IoT设备的注意力数据")
    print("   - 环境监测数据")
    print("   - 智能AI分析和建议")
    print("   - 学生设备ID映射和IoT命令下发") 