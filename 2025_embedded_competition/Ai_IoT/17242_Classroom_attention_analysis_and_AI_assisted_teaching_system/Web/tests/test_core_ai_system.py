#!/usr/bin/env python3
"""
AI教学分析系统完整测试脚本
测试所有AI功能模块
"""

import requests
import json
import time
from datetime import datetime

class AISystemTester:
    def __init__(self, base_url="http://124.71.189.122:8000"):
        self.base_url = base_url
        self.session = requests.Session()
    
    def test_health_check(self):
        """测试系统健康状态"""
        print("🔍 测试系统健康状态...")
        try:
            response = self.session.get(f"{self.base_url}/health", timeout=10)
            if response.status_code == 200:
                data = response.json()
                print(f"✅ 系统状态: {data.get('status', 'unknown')}")
                print(f"📊 数据库: {data.get('database', 'unknown')}")
                return True
            else:
                print(f"❌ 健康检查失败: {response.status_code}")
                return False
        except Exception as e:
            print(f"❌ 健康检查异常: {e}")
            return False
    
    def test_attention_summary(self):
        """测试注意力数据概览"""
        print("\n📊 测试注意力数据概览...")
        try:
            response = self.session.get(f"{self.base_url}/api/attention/summary", timeout=10)
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    summary = data.get('data', {})
                    print(f"✅ 总学生数: {summary.get('total_students', 0)}")
                    print(f"✅ 活跃学生: {summary.get('total_active_students', 0)}")
                    print(f"✅ 平均注意力: {summary.get('average_attention', 0)}%")
                    return summary
                else:
                    print(f"❌ 数据获取失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 测试异常: {e}")
        return None
    
    def test_ai_analysis(self):
        """测试AI智能分析"""
        print("\n🧠 测试AI智能分析...")
        try:
            response = self.session.get(f"{self.base_url}/api/dashboard/analysis", timeout=30)
            if response.status_code == 200:
                print("✅ AI分析响应成功")
                content = response.text
                if len(content) > 100:
                    print(f"✅ AI分析内容: {content[:200]}...")
                    return True
                else:
                    print(f"⚠️ AI分析内容较短: {content}")
            else:
                print(f"❌ AI分析失败: {response.status_code}")
                print(f"响应内容: {response.text}")
        except Exception as e:
            print(f"❌ AI分析异常: {e}")
        return False
    
    def test_student_analysis(self, student_id="20224001"):
        """测试学生个性化分析"""
        print(f"\n👤 测试学生个性化分析 (ID: {student_id})...")
        try:
            response = self.session.get(f"{self.base_url}/api/dashboard/student/{student_id}", timeout=15)
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    print(f"✅ 学生分析成功: {student_id}")
                    analysis = data.get('analysis', '')
                    if len(analysis) > 50:
                        print(f"✅ 分析内容: {analysis[:150]}...")
                        return True
                    else:
                        print(f"⚠️ 分析内容较短: {analysis}")
                else:
                    print(f"❌ 学生分析失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 学生分析异常: {e}")
        return False
    
    def test_teaching_strategy(self):
        """测试教学策略推荐"""
        print("\n🎯 测试教学策略推荐...")
        try:
            # 测试POST请求
            strategy_data = {
                "strategy_type": "interactive",
                "difficulty": "intermediate"
            }
            
            response = self.session.post(
                f"{self.base_url}/api/dashboard/teaching-strategy",
                json=strategy_data,
                timeout=15
            )
            
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    print(f"✅ 教学策略生成成功")
                    strategy = data.get('strategy', '')
                    print(f"✅ 策略类型: {data.get('strategy_type')}")
                    print(f"✅ 难度级别: {data.get('difficulty')}")
                    if len(strategy) > 100:
                        print(f"✅ 策略内容: {strategy[:200]}...")
                        return True
                    else:
                        print(f"⚠️ 策略内容较短: {strategy}")
                else:
                    print(f"❌ 策略生成失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
                print(f"响应内容: {response.text}")
        except Exception as e:
            print(f"❌ 策略测试异常: {e}")
        return False
    
    def test_confusion_analysis(self):
        """测试困惑度分析"""
        print("\n🤔 测试困惑度分析...")
        try:
            response = self.session.get(f"{self.base_url}/api/dashboard/confusion-analysis", timeout=15)
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    print(f"✅ 困惑度分析成功")
                    print(f"✅ 困惑度等级: {data.get('confusion_level')}")
                    print(f"✅ 分析结果: {data.get('analysis')}")
                    recommendations = data.get('recommendations', [])
                    print(f"✅ 建议数量: {len(recommendations)}")
                    return True
                else:
                    print(f"❌ 困惑度分析失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 困惑度分析异常: {e}")
        return False
    
    def test_heatmap_analysis(self):
        """测试热力图分析"""
        print("\n🔥 测试热力图分析...")
        try:
            response = self.session.get(f"{self.base_url}/api/dashboard/heatmap-analysis", timeout=15)
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    print(f"✅ 热力图分析成功")
                    heatmap_data = data.get('heatmap_data', {})
                    layout = heatmap_data.get('classroom_layout', {})
                    print(f"✅ 教室布局: {layout.get('rows')}x{layout.get('cols')}")
                    print(f"✅ 总座位数: {layout.get('total_seats')}")
                    
                    occupied = heatmap_data.get('occupied_seats', [])
                    print(f"✅ 占用座位: {len(occupied)}个")
                    
                    recommendations = data.get('recommendations', [])
                    print(f"✅ 推荐建议: {len(recommendations)}条")
                    return True
                else:
                    print(f"❌ 热力图分析失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 热力图分析异常: {e}")
        return False
    
    def test_trends_analysis(self):
        """测试趋势分析"""
        print("\n📈 测试趋势分析...")
        try:
            response = self.session.get(f"{self.base_url}/api/dashboard/trends?days=7", timeout=15)
            if response.status_code == 200:
                data = response.json()
                if data.get('status') == 'success':
                    print(f"✅ 趋势分析成功")
                    print(f"✅ 分析天数: {data.get('days')}")
                    trends = data.get('trends', '')
                    if len(trends) > 50:
                        print(f"✅ 趋势内容: {trends[:150]}...")
                        return True
                    else:
                        print(f"⚠️ 趋势内容较短: {trends}")
                else:
                    print(f"❌ 趋势分析失败: {data.get('message', 'unknown')}")
            else:
                print(f"❌ API调用失败: {response.status_code}")
        except Exception as e:
            print(f"❌ 趋势分析异常: {e}")
        return False
    
    def run_all_tests(self):
        """运行所有测试"""
        print("🚀 开始AI教学分析系统完整测试")
        print("=" * 60)
        
        results = {}
        
        # 基础测试
        results['health'] = self.test_health_check()
        results['summary'] = self.test_attention_summary() is not None
        
        # AI功能测试
        results['ai_analysis'] = self.test_ai_analysis()
        results['student_analysis'] = self.test_student_analysis()
        results['teaching_strategy'] = self.test_teaching_strategy()
        results['confusion_analysis'] = self.test_confusion_analysis()
        results['heatmap_analysis'] = self.test_heatmap_analysis()
        results['trends_analysis'] = self.test_trends_analysis()
        
        # 测试第二个学生
        print(f"\n👤 测试第二个学生...")
        results['student_analysis_2'] = self.test_student_analysis("20224002")
        
        # 生成测试报告
        print("\n" + "=" * 60)
        print("📋 测试结果汇总")
        print("=" * 60)
        
        passed = 0
        total = len(results)
        
        for test_name, result in results.items():
            status = "✅ 通过" if result else "❌ 失败"
            print(f"{test_name:20} : {status}")
            if result:
                passed += 1
        
        print("=" * 60)
        print(f"🎯 测试完成: {passed}/{total} 通过")
        
        if passed == total:
            print("🎉 所有测试通过！AI教学分析系统运行正常")
        elif passed >= total * 0.8:
            print("⚠️ 大部分测试通过，系统基本正常")
        else:
            print("❌ 多数测试失败，系统可能存在问题")
        
        return results

def main():
    """主函数"""
    print("🎓 AI智能教学分析系统 - 完整功能测试")
    print(f"⏰ 测试时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print()
    
    # 提示用户确认服务器地址
    server_url = input("请输入服务器地址 (默认: http://124.71.189.122:8000): ").strip()
    if not server_url:
        server_url = "http://124.71.189.122:8000"
    
    print(f"🔗 测试服务器: {server_url}")
    print()
    
    # 创建测试器并运行测试
    tester = AISystemTester(server_url)
    results = tester.run_all_tests()
    
    # 保存测试结果
    timestamp = datetime.now().strftime('%Y%m%d_%H%M%S')
    report_file = f"ai_system_test_report_{timestamp}.json"
    
    try:
        with open(report_file, 'w', encoding='utf-8') as f:
            test_report = {
                'timestamp': datetime.now().isoformat(),
                'server_url': server_url,
                'results': results,
                'summary': {
                    'total_tests': len(results),
                    'passed_tests': sum(1 for r in results.values() if r),
                    'success_rate': sum(1 for r in results.values() if r) / len(results) * 100
                }
            }
            json.dump(test_report, f, ensure_ascii=False, indent=2)
        
        print(f"\n📄 测试报告已保存: {report_file}")
    except Exception as e:
        print(f"\n⚠️ 测试报告保存失败: {e}")
    
    print("\n🏁 测试完成!")

if __name__ == "__main__":
    main() 