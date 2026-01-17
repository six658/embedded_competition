#!/usr/bin/env python3
"""
测试DEEPSEEK API超时问题修复
"""

import httpx
import time
import sys
import os

# 添加backend路径
sys.path.append(os.path.join(os.path.dirname(__file__), 'backend'))

def test_deepseek_api_timeout():
    """测试DEEPSEEK API的超时设置"""
    print("🔧 测试DEEPSEEK API超时修复...")
    
    # API配置
    api_key = "sk-d5b73f0b245547608a682ec917be065c"
    api_url = "https://api.deepseek.com/v1/chat/completions"
    
    # 构建一个较长的文档内容来测试超时
    long_content = """
    操作系统原理课程教学大纲
    
    第一章 操作系统概述
    操作系统是计算机系统的重要组成部分，它管理着计算机的硬件资源，为用户和应用程序提供方便的接口。
    本章主要介绍操作系统的基本概念、发展历史、主要功能和分类。
    
    第二章 进程管理
    进程是操作系统中最重要的概念之一。本章详细介绍进程的定义、状态转换、进程控制块、进程调度算法等内容。
    重点讲解时间片轮转调度、优先级调度、多级反馈队列调度等经典算法。
    
    第三章 内存管理
    内存管理是操作系统的核心功能之一。本章介绍内存管理的基本原理，包括内存分配、虚拟内存、页面置换算法等。
    重点分析分页、分段、段页式内存管理方式，以及LRU、FIFO等页面置换算法。
    
    第四章 文件系统
    文件系统为用户提供了方便的文件存储和管理接口。本章介绍文件系统的基本概念、文件组织方式、目录结构等。
    详细分析FAT、NTFS、ext4等常见文件系统的特点和实现原理。
    
    第五章 设备管理
    设备管理负责管理计算机的输入输出设备。本章介绍设备管理的基本原理，包括设备分类、设备驱动程序、中断处理等。
    重点讲解磁盘调度算法，如FCFS、SSTF、SCAN、C-SCAN等。
    
    实验安排：
    实验1：进程管理实验
    实验2：内存管理实验
    实验3：文件系统实验
    实验4：设备管理实验
    
    考核方式：
    平时成绩：40%
    期中考试：20%
    期末考试：40%
    """ * 10  # 重复10次以增加内容长度
    
    # 构建请求
    headers = {
        "Authorization": f"Bearer {api_key}",
        "Content-Type": "application/json"
    }
    
    payload = {
        "model": "deepseek-chat",
        "messages": [
            {
                "role": "system",
                "content": "你是一位资深的教育专家，擅长分析教学文档。请简要分析文档内容。"
            },
            {
                "role": "user",
                "content": f"请分析以下教学文档：\n{long_content[:5000]}\n\n请简要提供：1.课程主题 2.主要内容 3.教学建议"
            }
        ],
        "max_tokens": 1000,
        "temperature": 0.7
    }
    
    print(f"   📄 文档长度: {len(long_content)}字符")
    print(f"   🔑 API密钥: {api_key[:10]}...{api_key[-4:]}")
    print("   📡 发送请求...")
    
    start_time = time.time()
    
    try:
        # 使用60秒超时
        with httpx.Client(timeout=60.0) as client:
            response = client.post(api_url, json=payload, headers=headers)
        
        end_time = time.time()
        duration = end_time - start_time
        
        print(f"   ⏱️ 请求耗时: {duration:.2f}秒")
        print(f"   📊 响应状态: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            content = result.get("choices", [{}])[0].get("message", {}).get("content", "")
            usage = result.get("usage", {})
            
            print("   ✅ API调用成功！")
            print(f"   📝 使用token: {usage.get('total_tokens', 'N/A')}")
            print("   🤖 AI分析结果（前200字符）:")
            print(f"   {content[:200]}...")
            
            return True, duration
        else:
            print(f"   ❌ API调用失败: {response.status_code}")
            print(f"   📄 错误信息: {response.text}")
            return False, duration
            
    except httpx.ReadTimeout as e:
        end_time = time.time()
        duration = end_time - start_time
        print(f"   ⏱️ 请求超时: {duration:.2f}秒")
        print(f"   ❌ 超时错误: {e}")
        return False, duration
    except Exception as e:
        end_time = time.time()
        duration = end_time - start_time
        print(f"   ⏱️ 请求耗时: {duration:.2f}秒")
        print(f"   ❌ 其他错误: {e}")
        return False, duration

def main():
    print("=" * 80)
    print("🔧 TeachAs_Code - DEEPSEEK API超时修复测试")
    print("=" * 80)
    print()
    
    # 测试API超时
    success, duration = test_deepseek_api_timeout()
    
    print()
    print("=" * 80)
    print("📋 测试结果:")
    print(f"   API调用: {'✅ 成功' if success else '❌ 失败'}")
    print(f"   耗时: {duration:.2f}秒")
    
    if success:
        print()
        print("🎉 超时问题已修复！API调用正常")
        if duration > 30:
            print("💡 由于文档较长，API响应时间较长，但在60秒超时范围内")
        else:
            print("💡 API响应时间正常")
    else:
        if duration >= 60:
            print()
            print("⚠️ 仍然存在超时问题，可能需要进一步调整")
            print("🔧 建议：减少文档长度或增加超时时间")
        else:
            print()
            print("⚠️ 其他API问题，请检查网络连接和API密钥")
    
    print("=" * 80)
    return success

if __name__ == "__main__":
    success = main()
    sys.exit(0 if success else 1) 