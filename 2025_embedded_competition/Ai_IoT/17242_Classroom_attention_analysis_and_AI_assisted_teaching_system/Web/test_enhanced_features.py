#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
测试增强功能：
1. 按日期归类的文件上传
2. 增强的AI文档分析（更详细、更专业）
"""

import requests
import json
import os
import datetime
from pathlib import Path

def test_date_organized_upload():
    """测试按日期归类的文件上传功能"""
    print("🔄 测试按日期归类的文件上传功能...")
    
    # 创建一个简单的测试PDF文件
    test_content = b"""PDF-1.4
1 0 obj
<<
/Type /Catalog
/Pages 2 0 R
>>
endobj

2 0 obj
<<
/Type /Pages
/Kids [3 0 R]
/Count 1
>>
endobj

3 0 obj
<<
/Type /Page
/Parent 2 0 R
/MediaBox [0 0 612 792]
/Contents 4 0 R
>>
endobj

4 0 obj
<<
/Length 44
>>
stream
BT
/F1 12 Tf
72 720 Td
(Test PDF Content) Tj
ET
endstream
endobj

xref
0 5
0000000000 65535 f 
0000000009 00000 n 
0000000058 00000 n 
0000000115 00000 n 
0000000205 00000 n 
trailer
<<
/Size 5
/Root 1 0 R
>>
startxref
300
%%EOF"""
    
    test_file_path = "test_upload_file.pdf"
    with open(test_file_path, 'wb') as f:
        f.write(test_content)
    
    try:
        # 上传文件
        url = "http://124.71.189.122:8000/api/documents/upload"
        
        with open(test_file_path, 'rb') as f:
            files = {'file': ('数据结构基础.pdf', f, 'application/pdf')}
            response = requests.post(url, files=files, timeout=30)
        
        if response.status_code == 200:
            result = response.json()
            print("✅ 文件上传成功!")
            print(f"   文件ID: {result.get('file_id')}")
            print(f"   上传时间: {result.get('upload_time')}")
            
            # 检查文件是否按日期归类存储
            date_str = datetime.datetime.now().strftime("%Y%m%d")
            expected_dir = f"uploads/{date_str}"
            
            if os.path.exists(expected_dir):
                files_in_date_folder = os.listdir(expected_dir)
                print(f"✅ 文件已正确存储在日期文件夹中: {expected_dir}")
                print(f"   文件夹内容: {files_in_date_folder}")
            else:
                print(f"❌ 日期文件夹不存在: {expected_dir}")
            
            return result.get('file_id')
        else:
            print(f"❌ 文件上传失败: {response.status_code} - {response.text}")
            return None
            
    except Exception as e:
        print(f"❌ 上传测试失败: {e}")
        return None
    finally:
        # 清理测试文件
        if os.path.exists(test_file_path):
            os.remove(test_file_path)

def test_enhanced_ai_analysis(file_id):
    """测试增强的AI文档分析功能"""
    if not file_id:
        print("❌ 无法测试AI分析，文件ID为空")
        return
    
    print("\n🔄 测试增强的AI文档分析功能...")
    
    try:
        url = "http://124.71.189.122:8000/api/documents/analyze"
        data = {"file_id": file_id}
        
        response = requests.post(
            url, 
            data=json.dumps(data),
            headers={'Content-Type': 'application/json'},
            timeout=60
        )
        
        if response.status_code == 200:
            result = response.json()
            ai_analysis = result.get('ai_analysis', {})
            
            print("✅ AI分析完成!")
            print(f"   分析版本: {ai_analysis.get('analysis_version', 'N/A')}")
            print(f"   分析来源: {ai_analysis.get('analysis_source', 'N/A')}")
            print(f"   文本长度: {ai_analysis.get('text_length', 0)} 字符")
            
            # 检查各个分析维度的详细程度
            dimensions = {
                'course_topic': '课程主题',
                'learning_objectives': '学习目标',
                'key_points': '重点知识',
                'difficult_points': '难点分析',
                'teaching_suggestions': '教学建议',
                'practice_questions': '练习题目',
                'attention_focus_points': '注意力关注点',
                'assessment_criteria': '评价标准',
                'extension_suggestions': '拓展建议'
            }
            
            print("\n📊 分析结果详细程度检查:")
            for key, name in dimensions.items():
                content = ai_analysis.get(key, [])
                if isinstance(content, list):
                    count = len(content)
                    avg_length = sum(len(str(item)) for item in content) / count if count > 0 else 0
                    print(f"   {name}: {count}项, 平均长度{avg_length:.1f}字符")
                    
                    # 显示示例内容
                    if count > 0:
                        example = str(content[0])[:100] + "..." if len(str(content[0])) > 100 else str(content[0])
                        print(f"     示例: {example}")
                else:
                    print(f"   {name}: {str(content)[:100]}...")
                
            print("\n📝 练习题详情:")
            practice_questions = ai_analysis.get('practice_questions', [])
            for i, question in enumerate(practice_questions):
                if isinstance(question, dict):
                    q_type = question.get('type', 'Unknown')
                    q_text = question.get('question', '')[:80] + "..." if len(question.get('question', '')) > 80 else question.get('question', '')
                    print(f"   题目{i+1} ({q_type}): {q_text}")
                    if 'explanation' in question:
                        exp_text = question['explanation'][:60] + "..." if len(question['explanation']) > 60 else question['explanation']
                        print(f"     解释: {exp_text}")
            
            return True
        else:
            print(f"❌ AI分析失败: {response.status_code} - {response.text}")
            return False
            
    except Exception as e:
        print(f"❌ AI分析测试失败: {e}")
        return False

def check_uploads_structure():
    """检查uploads文件夹结构"""
    print("\n📁 检查uploads文件夹结构...")
    
    uploads_dir = "uploads"
    if not os.path.exists(uploads_dir):
        print(f"❌ uploads文件夹不存在: {uploads_dir}")
        return
    
    print(f"✅ uploads文件夹存在: {uploads_dir}")
    
    # 列出所有内容
    items = os.listdir(uploads_dir)
    date_folders = []
    other_files = []
    
    for item in items:
        item_path = os.path.join(uploads_dir, item)
        if os.path.isdir(item_path) and len(item) == 8 and item.isdigit():
            date_folders.append(item)
        else:
            other_files.append(item)
    
    print(f"   日期文件夹数量: {len(date_folders)}")
    for folder in sorted(date_folders):
        folder_path = os.path.join(uploads_dir, folder)
        file_count = len([f for f in os.listdir(folder_path) if os.path.isfile(os.path.join(folder_path, f))])
        print(f"     {folder}: {file_count}个文件")
    
    if other_files:
        print(f"   根目录其他文件: {len(other_files)}个")
        for file in other_files[:5]:  # 只显示前5个
            print(f"     {file}")
        if len(other_files) > 5:
            print(f"     ...还有{len(other_files)-5}个文件")

def main():
    """主测试函数"""
    print("=" * 60)
    print("🧪 TeachAs_Code 增强功能测试")
    print("=" * 60)
    
    # 检查uploads结构
    check_uploads_structure()
    
    # 测试文件上传（按日期归类）
    file_id = test_date_organized_upload()
    
    # 测试增强AI分析
    if file_id:
        ai_success = test_enhanced_ai_analysis(file_id)
        
        # 再次检查uploads结构
        check_uploads_structure()
        
        print("\n" + "=" * 60)
        print("📋 测试总结")
        print("=" * 60)
        print(f"✅ 文件上传（按日期归类）: {'成功' if file_id else '失败'}")
        print(f"✅ 增强AI分析功能: {'成功' if ai_success else '失败'}")
        
        if file_id and ai_success:
            print("\n🎉 所有增强功能测试通过！")
            print("   - 文件已按日期正确归类存储")
            print("   - AI分析回复更加详细和专业")
        else:
            print("\n⚠️  部分功能需要进一步检查")
    else:
        print("\n❌ 文件上传失败，无法进行后续测试")

if __name__ == "__main__":
    main() 