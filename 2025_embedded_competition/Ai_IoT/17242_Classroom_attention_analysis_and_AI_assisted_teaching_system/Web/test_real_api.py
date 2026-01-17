#!/usr/bin/env python3
"""
测试真实的DEEPSEEK和OpenRouter API密钥
"""

import httpx
import json
import time

# API密钥配置
DEEPSEEK_API_KEY = "sk-d5b73f0b245547608a682ec917be065c"
OPENROUTER_API_KEY = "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"

def test_deepseek_api():
    """测试官方DEEPSEEK API"""
    print("🔑 测试官方DEEPSEEK API...")
    
    try:
        # 测试内容
        test_content = "汇编程序设计实验：学习MOV、ADD、SUB指令的使用"
        
        # 构建请求
        headers = {
            "Authorization": f"Bearer {DEEPSEEK_API_KEY}",
            "Content-Type": "application/json"
        }
        
        payload = {
            "model": "deepseek-chat",
            "messages": [
                {
                    "role": "system",
                    "content": "你是一位资深的教育专家，擅长分析教学文档并提供专业建议。"
                },
                {
                    "role": "user",
                    "content": f"请分析这个教学内容：{test_content}\n\n请提供：1.课程主题 2.学习目标 3.教学建议"
                }
            ],
            "max_tokens": 800,
            "temperature": 0.7
        }
        
        print("   📡 发送请求到 api.deepseek.com...")
        start_time = time.time()
        
        with httpx.Client(timeout=30.0) as client:
            response = client.post(
                "https://api.deepseek.com/v1/chat/completions",
                json=payload,
                headers=headers
            )
        
        end_time = time.time()
        print(f"   ⏱️ 响应时间: {end_time - start_time:.2f}秒")
        print(f"   📊 状态码: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            content = result.get("choices", [{}])[0].get("message", {}).get("content", "")
            usage = result.get("usage", {})
            
            print("   ✅ 官方DEEPSEEK API调用成功！")
            print(f"   📝 使用token: {usage.get('total_tokens', 'N/A')}")
            print("   🤖 AI分析结果：")
            print(f"   {content}")
            return True
        else:
            print(f"   ❌ API调用失败: {response.status_code}")
            print(f"   📄 错误信息: {response.text}")
            return False
            
    except Exception as e:
        print(f"   ❌ 异常: {e}")
        return False

def test_openrouter_api():
    """测试OpenRouter API"""
    print("\n🔄 测试OpenRouter API...")
    
    try:
        # 测试内容
        test_content = "数据结构课程：学习链表、栈、队列的基本操作"
        
        # 构建请求
        headers = {
            "Authorization": f"Bearer {OPENROUTER_API_KEY}",
            "Content-Type": "application/json",
            "HTTP-Referer": "http://124.71.189.122:8000",
            "X-Title": "TeachAs_Code文档分析系统"
        }
        
        payload = {
            "model": "deepseek/deepseek-chat",
            "messages": [
                {
                    "role": "system",
                    "content": "你是一位资深的教育专家，擅长分析教学文档并提供专业建议。"
                },
                {
                    "role": "user",
                    "content": f"请分析这个教学内容：{test_content}\n\n请提供：1.课程主题 2.学习目标 3.教学建议"
                }
            ],
            "max_tokens": 800,
            "temperature": 0.7
        }
        
        print("   📡 发送请求到 openrouter.ai...")
        start_time = time.time()
        
        with httpx.Client(timeout=30.0) as client:
            response = client.post(
                "https://openrouter.ai/api/v1/chat/completions",
                json=payload,
                headers=headers
            )
        
        end_time = time.time()
        print(f"   ⏱️ 响应时间: {end_time - start_time:.2f}秒")
        print(f"   📊 状态码: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            content = result.get("choices", [{}])[0].get("message", {}).get("content", "")
            usage = result.get("usage", {})
            
            print("   ✅ OpenRouter API调用成功！")
            print(f"   📝 使用token: {usage.get('total_tokens', 'N/A')}")
            print("   🤖 AI分析结果：")
            print(f"   {content}")
            return True
        else:
            print(f"   ❌ API调用失败: {response.status_code}")
            print(f"   📄 错误信息: {response.text}")
            return False
            
    except Exception as e:
        print(f"   ❌ 异常: {e}")
        return False

def main():
    print("=" * 80)
    print("🧪 TeachAs_Code - 真实API密钥测试")
    print("=" * 80)
    
    # 测试官方DEEPSEEK API
    deepseek_success = test_deepseek_api()
    
    # 测试OpenRouter API
    openrouter_success = test_openrouter_api()
    
    # 总结
    print("\n" + "=" * 80)
    print("📋 测试结果总结：")
    print(f"   官方DEEPSEEK API: {'✅ 成功' if deepseek_success else '❌ 失败'}")
    print(f"   OpenRouter API: {'✅ 成功' if openrouter_success else '❌ 失败'}")
    
    if deepseek_success and openrouter_success:
        print("\n🎉 太棒了！两个API都可以正常使用！")
        print("💡 现在您的文档分析功能将使用真正的AI大模型")
        print("🔧 系统将优先使用官方DEEPSEEK API，OpenRouter作为备用")
    elif deepseek_success:
        print("\n✅ 官方DEEPSEEK API可用！")
        print("💡 文档分析将使用官方DEEPSEEK模型")
    elif openrouter_success:
        print("\n✅ OpenRouter API可用！")
        print("💡 文档分析将使用OpenRouter的DEEPSEEK模型")
    else:
        print("\n⚠️ 两个API都不可用，系统将使用备用智能分析")
    
    print("=" * 80)
    return deepseek_success or openrouter_success

if __name__ == "__main__":
    success = main()
    if success:
        print("\n🚀 现在可以启动系统测试文档分析功能了！")
    else:
        print("\n🔧 请检查API密钥配置或网络连接") 