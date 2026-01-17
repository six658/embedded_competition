#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
文档处理模块 - 处理PPT/PDF上传，提取内容，调用AI分析
"""

import os
import io
import json
import asyncio
from datetime import datetime
from typing import Dict, List, Optional, Tuple
import tempfile
import zipfile
import xml.etree.ElementTree as ET

# 文档处理库
try:
    import PyPDF2
    from pptx import Presentation
    import python-docx
except ImportError:
    print("⚠️ 文档处理库未安装，请运行: pip install PyPDF2 python-pptx python-docx")

# AI处理库
try:
    import openai
    from openai import AsyncOpenAI
except ImportError:
    print("⚠️ OpenAI库未安装，请运行: pip install openai")

import aiohttp
import aiofiles
from pathlib import Path

class DocumentProcessor:
    """文档处理器"""
    
    def __init__(self, upload_dir: str = "uploads", ai_api_key: str = None):
        """
        初始化文档处理器
        
        Args:
            upload_dir: 上传文件存储目录
            ai_api_key: AI API密钥
        """
        self.upload_dir = Path(upload_dir)
        self.upload_dir.mkdir(exist_ok=True)
        
        # 支持的文件类型
        self.supported_types = {
            '.pdf': 'PDF文档',
            '.ppt': 'PowerPoint演示文稿',
            '.pptx': 'PowerPoint演示文稿',
            '.doc': 'Word文档',
            '.docx': 'Word文档'
        }
        
        # 初始化AI客户端
        self.ai_api_key = ai_api_key or os.getenv('OPENAI_API_KEY')
        if self.ai_api_key:
            self.ai_client = AsyncOpenAI(api_key=self.ai_api_key)
        else:
            self.ai_client = None
            print("⚠️ 未设置AI API密钥，AI分析功能将不可用")
    
    async def save_uploaded_file(self, file_content: bytes, filename: str) -> Tuple[str, str]:
        """
        保存上传的文件
        
        Args:
            file_content: 文件内容
            filename: 文件名
            
        Returns:
            (file_path, file_id) 文件路径和文件ID
        """
        # 生成唯一文件ID
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        file_id = f"{timestamp}_{filename}"
        
        # 保存文件
        file_path = self.upload_dir / file_id
        async with aiofiles.open(file_path, 'wb') as f:
            await f.write(file_content)
        
        return str(file_path), file_id
    
    def extract_text_from_pdf(self, file_path: str) -> str:
        """从PDF提取文本"""
        try:
            with open(file_path, 'rb') as file:
                pdf_reader = PyPDF2.PdfReader(file)
                text = ""
                for page in pdf_reader.pages:
                    text += page.extract_text() + "\n"
                return text.strip()
        except Exception as e:
            print(f"❌ PDF文本提取失败: {e}")
            return ""
    
    def extract_text_from_pptx(self, file_path: str) -> str:
        """从PPTX提取文本"""
        try:
            presentation = Presentation(file_path)
            text = ""
            
            for slide_num, slide in enumerate(presentation.slides, 1):
                text += f"\n=== 幻灯片 {slide_num} ===\n"
                
                # 提取文本框内容
                for shape in slide.shapes:
                    if hasattr(shape, "text"):
                        text += shape.text + "\n"
                
                # 提取表格内容
                for shape in slide.shapes:
                    if shape.has_table:
                        table = shape.table
                        for row in table.rows:
                            row_text = []
                            for cell in row.cells:
                                row_text.append(cell.text.strip())
                            text += " | ".join(row_text) + "\n"
            
            return text.strip()
        except Exception as e:
            print(f"❌ PPTX文本提取失败: {e}")
            return ""
    
    def extract_text_from_docx(self, file_path: str) -> str:
        """从DOCX提取文本"""
        try:
            from docx import Document
            doc = Document(file_path)
            text = ""
            
            for paragraph in doc.paragraphs:
                text += paragraph.text + "\n"
            
            # 提取表格内容
            for table in doc.tables:
                for row in table.rows:
                    row_text = []
                    for cell in row.cells:
                        row_text.append(cell.text.strip())
                    text += " | ".join(row_text) + "\n"
            
            return text.strip()
        except Exception as e:
            print(f"❌ DOCX文本提取失败: {e}")
            return ""
    
    def extract_document_content(self, file_path: str) -> Dict:
        """
        提取文档内容
        
        Args:
            file_path: 文件路径
            
        Returns:
            包含提取内容的字典
        """
        file_ext = Path(file_path).suffix.lower()
        
        content = {
            'file_path': file_path,
            'file_type': file_ext,
            'text_content': '',
            'metadata': {
                'file_size': os.path.getsize(file_path),
                'extracted_at': datetime.now().isoformat(),
                'page_count': 0,
                'word_count': 0
            }
        }
        
        # 根据文件类型提取内容
        if file_ext == '.pdf':
            content['text_content'] = self.extract_text_from_pdf(file_path)
        elif file_ext in ['.ppt', '.pptx']:
            content['text_content'] = self.extract_text_from_pptx(file_path)
        elif file_ext in ['.doc', '.docx']:
            content['text_content'] = self.extract_text_from_docx(file_path)
        else:
            raise ValueError(f"不支持的文件类型: {file_ext}")
        
        # 计算基本统计信息
        if content['text_content']:
            content['metadata']['word_count'] = len(content['text_content'].split())
            content['metadata']['char_count'] = len(content['text_content'])
        
        return content
    
    async def analyze_with_ai(self, text_content: str, document_type: str = "教学文档") -> Dict:
        """
        使用AI分析文档内容
        
        Args:
            text_content: 文档文本内容
            document_type: 文档类型描述
            
        Returns:
            AI分析结果
        """
        if not self.ai_client:
            return {
                'error': 'AI API未配置',
                'message': '请设置OPENAI_API_KEY环境变量'
            }
        
        try:
            # 构建分析提示词
            system_prompt = """你是一位专业的教育分析师，专门分析教学文档。请对提供的文档内容进行深入分析，并提供以下信息：

1. **课程主题和目标**：概括文档的核心主题和学习目标
2. **重点知识点**：列出3-5个关键知识点
3. **难点分析**：识别学生可能遇到的理解难点
4. **教学建议**：为教师提供具体的教学策略建议
5. **学生练习题**：根据内容生成3-5道练习题，包含选择题、判断题、简答题
6. **注意力关注点**：标识在教学过程中需要特别关注学生注意力的时间段或知识点

请用中文回答，格式要清晰，便于教师使用。"""

            user_prompt = f"""请分析以下{document_type}的内容：

{text_content[:8000]}  # 限制长度避免超出token限制

请按照要求的格式提供详细的分析结果。"""

            # 调用AI API
            response = await self.ai_client.chat.completions.create(
                model="gpt-3.5-turbo",
                messages=[
                    {"role": "system", "content": system_prompt},
                    {"role": "user", "content": user_prompt}
                ],
                max_tokens=2000,
                temperature=0.7
            )
            
            ai_analysis = response.choices[0].message.content
            
            # 解析AI响应并结构化
            return self._parse_ai_response(ai_analysis)
            
        except Exception as e:
            return {
                'error': 'AI分析失败',
                'message': str(e)
            }
    
    def _parse_ai_response(self, ai_response: str) -> Dict:
        """解析AI响应并结构化"""
        try:
            # 尝试解析结构化的AI响应
            result = {
                'course_topic': '',
                'learning_objectives': [],
                'key_points': [],
                'difficult_points': [],
                'teaching_suggestions': [],
                'practice_questions': [],
                'attention_focus_points': [],
                'raw_analysis': ai_response
            }
            
            # 简单的文本解析（实际项目中可以使用更复杂的NLP方法）
            lines = ai_response.split('\n')
            current_section = None
            
            for line in lines:
                line = line.strip()
                if not line:
                    continue
                
                # 识别章节
                if '课程主题' in line or '学习目标' in line:
                    current_section = 'objectives'
                elif '重点知识点' in line or '关键知识点' in line:
                    current_section = 'key_points'
                elif '难点' in line:
                    current_section = 'difficult_points'
                elif '教学建议' in line or '教学策略' in line:
                    current_section = 'teaching_suggestions'
                elif '练习题' in line or '习题' in line:
                    current_section = 'practice_questions'
                elif '注意力' in line:
                    current_section = 'attention_focus_points'
                elif line.startswith(('1.', '2.', '3.', '4.', '5.', '-', '•')):
                    # 列表项
                    if current_section:
                        result[current_section].append(line)
            
            return result
            
        except Exception as e:
            return {
                'error': '响应解析失败',
                'message': str(e),
                'raw_analysis': ai_response
            }
    
    async def process_document(self, file_content: bytes, filename: str) -> Dict:
        """
        处理上传的文档
        
        Args:
            file_content: 文件内容
            filename: 文件名
            
        Returns:
            处理结果
        """
        try:
            # 检查文件类型
            file_ext = Path(filename).suffix.lower()
            if file_ext not in self.supported_types:
                return {
                    'status': 'error',
                    'message': f'不支持的文件类型: {file_ext}',
                    'supported_types': list(self.supported_types.keys())
                }
            
            # 保存文件
            file_path, file_id = await self.save_uploaded_file(file_content, filename)
            
            # 提取内容
            content = self.extract_document_content(file_path)
            
            # AI分析
            ai_analysis = None
            if content['text_content']:
                ai_analysis = await self.analyze_with_ai(
                    content['text_content'], 
                    self.supported_types[file_ext]
                )
            
            # 组装结果
            result = {
                'status': 'success',
                'file_id': file_id,
                'file_name': filename,
                'file_type': self.supported_types[file_ext],
                'processing_time': datetime.now().isoformat(),
                'content': {
                    'text_length': len(content['text_content']),
                    'word_count': content['metadata']['word_count'],
                    'has_content': bool(content['text_content'])
                },
                'ai_analysis': ai_analysis,
                'metadata': content['metadata']
            }
            
            # 保存处理结果
            await self._save_processing_result(file_id, result)
            
            return result
            
        except Exception as e:
            return {
                'status': 'error',
                'message': f'文档处理失败: {str(e)}'
            }
    
    async def _save_processing_result(self, file_id: str, result: Dict):
        """保存处理结果到文件"""
        try:
            result_path = self.upload_dir / f"{file_id}_analysis.json"
            async with aiofiles.open(result_path, 'w', encoding='utf-8') as f:
                await f.write(json.dumps(result, ensure_ascii=False, indent=2))
        except Exception as e:
            print(f"⚠️ 保存处理结果失败: {e}")
    
    async def get_processing_result(self, file_id: str) -> Optional[Dict]:
        """获取处理结果"""
        try:
            result_path = self.upload_dir / f"{file_id}_analysis.json"
            if result_path.exists():
                async with aiofiles.open(result_path, 'r', encoding='utf-8') as f:
                    content = await f.read()
                    return json.loads(content)
            return None
        except Exception as e:
            print(f"❌ 获取处理结果失败: {e}")
            return None
    
    def get_uploaded_files(self) -> List[Dict]:
        """获取已上传文件列表"""
        files = []
        try:
            for file_path in self.upload_dir.glob("*"):
                if file_path.suffix.lower() in self.supported_types and not file_path.name.endswith('_analysis.json'):
                    stat = file_path.stat()
                    files.append({
                        'file_id': file_path.name,
                        'file_name': file_path.name,
                        'file_size': stat.st_size,
                        'upload_time': datetime.fromtimestamp(stat.st_ctime).isoformat(),
                        'file_type': self.supported_types.get(file_path.suffix.lower(), '未知')
                    })
        except Exception as e:
            print(f"❌ 获取文件列表失败: {e}")
        
        return sorted(files, key=lambda x: x['upload_time'], reverse=True)

# 使用示例
if __name__ == "__main__":
    async def test_document_processor():
        """测试文档处理器"""
        processor = DocumentProcessor()
        
        # 测试支持的文件类型
        print("📋 支持的文件类型:", processor.supported_types)
        
        # 测试文件列表
        files = processor.get_uploaded_files()
        print("📁 已上传文件:", len(files))
    
    asyncio.run(test_document_processor()) 