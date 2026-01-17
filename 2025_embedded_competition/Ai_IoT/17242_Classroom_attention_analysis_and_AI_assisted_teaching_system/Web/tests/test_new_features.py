#!/usr/bin/env python3
"""
测试新功能：学生注意力图表和环境监测
"""

import requests
import json
import time
import random
from datetime import datetime

# API基础URL
BASE_URL = "http://localhost:8000"

def test_student_chart_functionality():
    """测试学生图表功能"""
    print("🎯 测试学生注意力图表功能")
    
    # 1. 生成一些测试数据
    student_id = "20240001"
    print(f"📊 为学生 {student_id} 生成测试数据...")
    
    for i in range(10):
        score = random.randint(60, 95)
        attention_data = {
            "student_id": student_id,
            "score": score
        }
        
        try:
            response = requests.post(f"{BASE_URL}/api/attention", 
                                   json=attention_data, 
                                   timeout=5)
            if response.status_code == 200:
                print(f"  ✅ 数据 {i+1}: 学生{student_id}, 评分{score}")
            else:
                print(f"  ❌ 数据 {i+1}: {response.status_code}")
            time.sleep(0.5)
        except Exception as e:
            print(f"  ❌ 发送数据失败: {e}")
    
    # 2. 测试学生详细信息API
    print(f"\n📈 测试学生详细信息API...")
    try:
        response = requests.get(f"{BASE_URL}/api/attention/student/{student_id}?hours=24", timeout=10)
        if response.status_code == 200:
            data = response.json()
            print(f"  ✅ 获取学生详情成功")
            print(f"    - 记录数量: {len(data.get('records', []))}")
            print(f"    - 平均分数: {data.get('stats', {}).get('avg_score', 0):.1f}")
            print(f"    - 最高分数: {data.get('stats', {}).get('max_score', 0)}")
            print(f"    - 最低分数: {data.get('stats', {}).get('min_score', 0)}")
        else:
            print(f"  ❌ 获取学生详情失败: {response.status_code}")
            print(f"    响应: {response.text}")
    except Exception as e:
        print(f"  ❌ API调用失败: {e}")

def test_environment_monitoring():
    """测试环境监测功能"""
    print("\n🌡️ 测试环境监测功能")
    
    # 1. 生成环境数据
    print("📊 生成环境测试数据...")
    
    for i in range(5):
        env_data = {
            "temperature": round(random.uniform(20, 28), 1),
            "humidity": round(random.uniform(40, 70), 1),
            "combustibleGas": round(random.uniform(10, 200), 1)
        }
        
        try:
            response = requests.post(f"{BASE_URL}/api/iot", 
                                   json=env_data, 
                                   timeout=5)
            if response.status_code == 200:
                print(f"  ✅ 环境数据 {i+1}: 温度{env_data['temperature']}°C, 湿度{env_data['humidity']}%, 气体{env_data['combustibleGas']}ppm")
            else:
                print(f"  ❌ 环境数据 {i+1}: {response.status_code}")
            time.sleep(0.5)
        except Exception as e:
            print(f"  ❌ 发送环境数据失败: {e}")
    
    # 2. 测试最新环境数据API
    print(f"\n🌡️ 测试最新环境数据API...")
    try:
        response = requests.get(f"{BASE_URL}/api/environment/latest", timeout=10)
        if response.status_code == 200:
            data = response.json()
            env_data = data.get('data')
            if env_data:
                print(f"  ✅ 获取最新环境数据成功")
                print(f"    - 温度: {env_data.get('temperature', '--')}°C")
                print(f"    - 湿度: {env_data.get('humidity', '--')}%")
                print(f"    - 可燃气体: {env_data.get('combustible_gas', '--')}ppm")
                print(f"    - 状态: {env_data.get('status', '--')}")
            else:
                print(f"  ⚠️ 暂无环境数据")
        else:
            print(f"  ❌ 获取最新环境数据失败: {response.status_code}")
    except Exception as e:
        print(f"  ❌ API调用失败: {e}")
    
    # 3. 测试环境历史数据API
    print(f"\n📊 测试环境历史数据API...")
    try:
        response = requests.get(f"{BASE_URL}/api/environment/history?hours=6&limit=20", timeout=10)
        if response.status_code == 200:
            data = response.json()
            history = data.get('data', [])
            print(f"  ✅ 获取环境历史数据成功")
            print(f"    - 记录数量: {len(history)}")
            if history:
                latest = history[0]
                print(f"    - 最新记录时间: {latest.get('timestamp', '')}")
                print(f"    - 温度范围: {min([r.get('temperature', 0) for r in history if r.get('temperature')]):.1f}°C - {max([r.get('temperature', 0) for r in history if r.get('temperature')]):.1f}°C")
        else:
            print(f"  ❌ 获取环境历史数据失败: {response.status_code}")
            print(f"    响应: {response.text}")
    except Exception as e:
        print(f"  ❌ API调用失败: {e}")

def test_frontend_pages():
    """测试前端页面"""
    print("\n🌐 测试前端页面访问")
    
    pages = [
        ("注意力仪表板", "/attention_dashboard.html"),
        ("环境监测页面", "/environment_monitor.html"),
        ("教师仪表板", "/teacher_dashboard.html")
    ]
    
    for name, path in pages:
        try:
            response = requests.get(f"{BASE_URL}{path}", timeout=10)
            if response.status_code == 200:
                print(f"  ✅ {name}: 加载成功")
            else:
                print(f"  ❌ {name}: HTTP {response.status_code}")
        except Exception as e:
            print(f"  ❌ {name}: {e}")

def test_system_health():
    """测试系统健康状态"""
    print("\n🏥 测试系统健康状态")
    
    try:
        response = requests.get(f"{BASE_URL}/health", timeout=10)
        if response.status_code == 200:
            data = response.json()
            print(f"  ✅ 系统状态: {data.get('status')}")
            print(f"  📊 数据库: {data.get('database')}")
            print(f"  📋 版本: {data.get('version')}")
        else:
            print(f"  ❌ 健康检查失败: {response.status_code}")
    except Exception as e:
        print(f"  ❌ 健康检查异常: {e}")

def main():
    """主测试函数"""
    print("🚀 开始测试新功能...")
    print(f"⏰ 测试时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print("=" * 60)
    
    # 检查系统健康状态
    test_system_health()
    
    # 测试学生图表功能
    test_student_chart_functionality()
    
    # 测试环境监测功能
    test_environment_monitoring()
    
    # 测试前端页面
    test_frontend_pages()
    
    print("\n" + "=" * 60)
    print("✅ 测试完成！")
    print("\n📖 使用说明:")
    print("1. 打开浏览器访问:")
    print(f"   - 注意力分析: {BASE_URL}/attention_dashboard.html")
    print(f"   - 环境监测: {BASE_URL}/environment_monitor.html")
    print("2. 点击学生头像查看详细注意力曲线图")
    print("3. 环境监测页面查看温湿度和气体监测数据")
    print("4. 系统支持实时更新和自动刷新")

if __name__ == "__main__":
    main() 