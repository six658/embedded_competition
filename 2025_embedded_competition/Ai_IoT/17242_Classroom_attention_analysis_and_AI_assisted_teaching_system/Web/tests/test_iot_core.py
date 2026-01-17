#!/usr/bin/env python3
"""
华为云IoT集成功能测试脚本
"""

import json
import requests
import time

def test_system_integration():
    """测试系统集成功能"""
    print("🧪 测试华为云IoT集成功能...")
    
    base_url = "http://localhost:8000"
    
    # 1. 健康检查
    print("\n1️⃣ 健康检查...")
    try:
        response = requests.get(f"{base_url}/health")
        if response.status_code == 200:
            health_data = response.json()
            print(f"✅ 系统健康: {health_data['status']}")
            print(f"📊 数据库状态: {health_data['database']}")
        else:
            print(f"❌ 健康检查失败: {response.status_code}")
            return False
    except Exception as e:
        print(f"❌ 健康检查异常: {e}")
        return False
    
    # 2. 发送注意力数据测试
    print("\n2️⃣ 测试注意力数据发送...")
    test_cases = [
        {"student_id": "20224001", "score": 85},
        {"student_id": "20224002", "score": 92},
        {"student_id": "20224001", "score": 78}
    ]
    
    results = []
    for i, test_data in enumerate(test_cases, 1):
        print(f"\n📡 测试{i}: 学生{test_data['student_id']}, 得分{test_data['score']}")
        try:
            response = requests.post(
                f"{base_url}/api/attention",
                headers={"Content-Type": "application/json"},
                json=test_data
            )
            
            if response.status_code == 200:
                result = response.json()
                processed = result.get('processed', False)
                iot_sent = result.get('iot_command_sent', False)
                
                print(f"✅ 数据处理: {'成功' if processed else '失败'}")
                print(f"📱 IoT命令: {'已发送' if iot_sent else '未发送'}")
                
                results.append({
                    'test_case': i,
                    'data_processed': processed,
                    'iot_command_sent': iot_sent,
                    'response': result
                })
                
                # 等待一秒避免请求过快
                time.sleep(1)
            else:
                print(f"❌ 请求失败: {response.status_code}")
                print(f"❌ 错误信息: {response.text}")
                
        except Exception as e:
            print(f"❌ 请求异常: {e}")
    
    # 3. 查询数据验证
    print("\n3️⃣ 验证数据存储...")
    try:
        response = requests.get(f"{base_url}/api/attention/summary?hours=1")
        if response.status_code == 200:
            summary = response.json()
            print(f"📊 课堂概览:")
            print(f"  👥 学生数量: {summary.get('total_students', 0)}")
            print(f"  📝 记录数量: {summary.get('total_records', 0)}")
            print(f"  📈 平均注意力: {summary.get('average_attention', 0):.1f}")
        else:
            print(f"❌ 查询失败: {response.status_code}")
    except Exception as e:
        print(f"❌ 查询异常: {e}")
    
    # 4. 总结结果
    print("\n📋 测试结果总结:")
    total_tests = len(results)
    successful_data = sum(1 for r in results if r['data_processed'])
    successful_iot = sum(1 for r in results if r['iot_command_sent'])
    
    print(f"  📊 总测试数: {total_tests}")
    print(f"  ✅ 数据处理成功: {successful_data}/{total_tests}")
    print(f"  📱 IoT命令成功: {successful_iot}/{total_tests}")
    
    # IoT功能状态分析
    if successful_iot == 0:
        print("\n⚠️ IoT命令下发功能分析:")
        print("  可能原因:")
        print("  1. 华为云IoT SDK未正确导入")
        print("  2. 华为云IoT客户端初始化失败")
        print("  3. 网络连接问题")
        print("  4. 设备ID映射配置问题")
        print("  5. 华为云认证信息错误")
    elif successful_iot == total_tests:
        print("\n🎉 IoT命令下发功能完全正常!")
    else:
        print(f"\n🔄 IoT命令下发部分成功: {successful_iot}/{total_tests}")
    
    return successful_data == total_tests

def test_api_endpoints():
    """测试所有API端点"""
    print("\n🔗 API端点测试...")
    base_url = "http://localhost:8000"
    
    endpoints = [
        ("GET", "/health", "健康检查"),
        ("GET", "/api/attention/stats", "学生统计"),
        ("GET", "/api/attention/summary", "课堂概览"),
        ("GET", "/api/attention/records?limit=5", "注意力记录"),
        ("GET", "/api/attention/timeline?hours=1", "时间线分析")
    ]
    
    for method, endpoint, description in endpoints:
        print(f"\n🔗 {description}: {method} {endpoint}")
        try:
            if method == "GET":
                response = requests.get(f"{base_url}{endpoint}")
            else:
                response = requests.post(f"{base_url}{endpoint}")
            
            if response.status_code == 200:
                data = response.json()
                print(f"✅ 成功: {response.status_code}")
                
                # 显示关键信息
                if 'count' in data:
                    print(f"  📊 数据数量: {data['count']}")
                elif 'total_students' in data:
                    print(f"  👥 学生数: {data['total_students']}")
                elif 'status' in data:
                    print(f"  📊 状态: {data['status']}")
            else:
                print(f"❌ 失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 异常: {e}")

if __name__ == "__main__":
    print("🎓 课堂注意力分析系统 - 华为云IoT集成测试")
    print("=" * 60)
    
    # 主要集成测试
    success = test_system_integration()
    
    # API端点测试
    test_api_endpoints()
    
    print("\n" + "=" * 60)
    if success:
        print("🎉 系统集成测试完成！数据处理功能正常")
    else:
        print("⚠️ 系统测试完成，但存在一些问题")
    
    print("📝 注意: IoT命令下发功能需要华为云IoT平台配置")
    print("🔗 系统访问地址: http://124.71.189.122:8000") 