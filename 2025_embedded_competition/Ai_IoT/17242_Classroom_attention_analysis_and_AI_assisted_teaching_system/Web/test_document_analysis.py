#!/usr/bin/env python3
"""
文档分析功能测试脚本
测试DEEPSEEK AI分析功能的多层次备用机制
"""

import sys
import os
import datetime

# 添加backend路径
sys.path.append(os.path.join(os.path.dirname(__file__), 'backend'))

def test_document_analysis():
    """测试文档分析功能"""
    print("🧪 开始测试文档分析功能...")
    
    # 模拟汇编程序设计课程文档内容
    test_content = """
    汇编程序设计实验1
    
    实验目的：
    1. 熟悉汇编语言程序设计环境
    2. 掌握基本的汇编语言指令
    3. 学会使用调试工具
    
    实验内容：
    1. 编写简单的汇编程序
    2. 使用MOV、ADD、SUB等基本指令
    3. 实现数据的输入输出
    4. 调试程序并分析结果
    
    重点内容：
    - 寄存器的使用
    - 内存寻址方式
    - 程序流程控制
    - 系统调用
    
    难点分析：
    - 理解机器语言与汇编语言的关系
    - 掌握不同寻址方式的应用
    - 调试技巧的运用
    """
    
    try:
        # 导入后端模块
        from attention_backend import AttentionBackendHandler
        
        # 创建处理器实例
        handler = AttentionBackendHandler(None, None, None)
        
        print("📄 测试文档内容：")
        print(f"   文档类型：汇编程序设计实验")
        print(f"   内容长度：{len(test_content)}字符")
        print()
        
        # 测试文档分析
        print("🤖 开始AI分析...")
        analysis_result = handler._analyze_document_with_ai(test_content)
        
        print("✅ 分析完成！")
        print()
        
        # 显示分析结果
        print("📊 分析结果：")
        print(f"   分析来源：{analysis_result.get('analysis_source', '未知')}")
        print(f"   课程主题：{analysis_result.get('course_topic', '未识别')}")
        print(f"   生成时间：{analysis_result.get('generated_time', '未知')}")
        
        if analysis_result.get('ai_model'):
            print(f"   AI模型：{analysis_result.get('ai_model')}")
        
        print()
        print("🎯 学习目标：")
        for i, obj in enumerate(analysis_result.get('learning_objectives', []), 1):
            print(f"   {i}. {obj}")
        
        print()
        print("🔑 重点知识：")
        for i, point in enumerate(analysis_result.get('key_points', []), 1):
            print(f"   {i}. {point}")
        
        print()
        print("📚 教学建议：")
        for i, suggestion in enumerate(analysis_result.get('teaching_suggestions', []), 1):
            print(f"   {i}. {suggestion}")
        
        print()
        print("⏰ 注意力关注点：")
        for i, point in enumerate(analysis_result.get('attention_focus_points', []), 1):
            print(f"   {i}. {point}")
        
        # 检查练习题
        questions = analysis_result.get('practice_questions', [])
        if questions:
            print()
            print("📝 练习题：")
            for i, q in enumerate(questions, 1):
                print(f"   {i}. {q.get('type', '未知类型')}: {q.get('question', '无题目')}")
                if q.get('options'):
                    for opt in q['options']:
                        print(f"      {opt}")
                    print(f"      答案: {q.get('answer', '无答案')}")
        
        print()
        print("🎉 文档分析功能测试完成！")
        return True
        
    except Exception as e:
        print(f"❌ 测试失败: {e}")
        import traceback
        traceback.print_exc()
        return False

def test_api_availability():
    """测试API可用性"""
    print("🌐 测试API连接性...")
    
    try:
        import httpx
        
        # 测试OpenRouter免费API
        print("   测试OpenRouter免费DEEPSEEK API...")
        
        headers = {
            "Content-Type": "application/json",
            "HTTP-Referer": "http://124.71.189.122:8000",
            "X-Title": "TeachAs_Code测试"
        }
        
        payload = {
            "model": "deepseek/deepseek-chat-v3-0324:free",
            "messages": [
                {
                    "role": "user",
                    "content": "你好，请回复'测试成功'"
                }
            ],
            "max_tokens": 50
        }
        
        with httpx.Client(timeout=10.0) as client:
            response = client.post(
                "https://openrouter.ai/api/v1/chat/completions",
                json=payload,
                headers=headers
            )
            
        if response.status_code == 200:
            result = response.json()
            content = result.get("choices", [{}])[0].get("message", {}).get("content", "")
            print(f"   ✅ OpenRouter API响应: {content}")
            return True
        else:
            print(f"   ❌ OpenRouter API失败: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"   ❌ API测试异常: {e}")
        return False

if __name__ == "__main__":
    print("=" * 60)
    print("📚 TeachAs_Code 文档分析功能测试")
    print("=" * 60)
    print()
    
    # 测试API连接
    api_ok = test_api_availability()
    print()
    
    # 测试文档分析
    analysis_ok = test_document_analysis()
    print()
    
    # 总结
    print("=" * 60)
    print("📋 测试总结：")
    print(f"   API连接: {'✅ 通过' if api_ok else '❌ 失败'}")
    print(f"   文档分析: {'✅ 通过' if analysis_ok else '❌ 失败'}")
    
    if api_ok and analysis_ok:
        print()
        print("🎉 所有测试通过！文档分析功能正常工作")
        print("💡 现在可以上传文档体验真正的AI分析功能了！")
    else:
        print()
        print("⚠️ 部分功能需要检查，但备用分析机制仍然可用")
    
    print("=" * 60) 