#!/usr/bin/env python3
"""
简化版主仪表板智能分析助手
集成DeepSeek API，提供实时课堂分析和教学建议
"""

import os
import json
import datetime
from typing import Dict, List, Optional, Generator
import mysql.connector
from db_helper import get_connection

class SimpleDashboardAssistant:
    """简化版主仪表板智能分析助手"""
    
    def __init__(self):
        # DeepSeek API配置
        self.api_key = "sk-c2e6cacc1e1e43a990c598764fe1dfeb"
        try:
            from openai import OpenAI
            self.client = OpenAI(
                api_key=self.api_key,
                base_url="https://api.deepseek.com"
            )
            self.ai_available = True
            print("✅ DeepSeek API客户端初始化成功")
        except Exception as e:
            print(f"⚠️ DeepSeek API不可用: {e}")
            self.client = None
            self.ai_available = False
        
        self.model = "deepseek-chat"
        
    def get_simple_classroom_data(self) -> Dict:
        """获取简化的课堂数据"""
        connection = get_connection()
        if not connection:
            return {"error": "数据库连接失败"}
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取学生信息
            cursor.execute("SELECT student_id, student_name FROM students WHERE status = 'active'")
            students_info = cursor.fetchall()
            
            # 为每个学生获取最近数据
            active_students = 0
            total_attention = 0
            attention_distribution = {"high": 0, "medium": 0, "low": 0}
            students_data = []
            
            for student in students_info:
                student_id = student["student_id"]
                try:
                    # 获取最近30分钟的数据
                    cursor.execute(f"""
                        SELECT 
                            AVG(score) as avg_score,
                            COUNT(*) as record_count,
                            MAX(timestamp) as last_update
                        FROM attention_records_{student_id}
                        WHERE timestamp > DATE_SUB(NOW(), INTERVAL 30 MINUTE)
                    """)
                    
                    result = cursor.fetchone()
                    if result and result["record_count"] > 0:
                        avg_score = float(result["avg_score"])
                        active_students += 1
                        total_attention += avg_score
                        
                        # 分类注意力水平
                        if avg_score >= 80:
                            attention_distribution["high"] += 1
                        elif avg_score >= 60:
                            attention_distribution["medium"] += 1
                        else:
                            attention_distribution["low"] += 1
                        
                        students_data.append({
                            "student_id": student_id,
                            "student_name": student["student_name"],
                            "avg_attention": round(avg_score, 1),
                            "record_count": result["record_count"],
                            "last_update": result["last_update"]
                        })
                        
                except Exception as e:
                    # 跳过有问题的表
                    continue
            
            # 计算总体统计
            avg_attention = round(total_attention / active_students, 1) if active_students > 0 else 0
            
            classroom_stats = {
                "total_students": len(students_info),
                "active_students": active_students,
                "average_attention": avg_attention,
                "attention_distribution": attention_distribution,
                "timestamp": datetime.datetime.now().isoformat()
            }
            
            return {
                "classroom_stats": classroom_stats,
                "students_data": students_data,
                "success": True
            }
            
        except Exception as e:
            return {"error": f"获取课堂数据失败: {e}"}
        finally:
            if cursor:
                cursor.close()
            if connection:
                connection.close()
    
    def generate_analysis_text(self, classroom_data: Dict) -> str:
        """生成分析文本"""
        if not self.ai_available:
            return self._generate_basic_analysis(classroom_data)
        
        stats = classroom_data.get("classroom_stats", {})
        students = classroom_data.get("students_data", [])
        
        prompt = f"""
你是一个专业的课堂教学分析助手。请基于以下课堂数据提供简洁的分析和建议：

课堂状况：
- 总学生数：{stats.get('total_students', 0)}人
- 活跃学生：{stats.get('active_students', 0)}人
- 平均注意力：{stats.get('average_attention', 0)}%
- 高注意力学生：{stats.get('attention_distribution', {}).get('high', 0)}人
- 中注意力学生：{stats.get('attention_distribution', {}).get('medium', 0)}人
- 低注意力学生：{stats.get('attention_distribution', {}).get('low', 0)}人

请提供：
1. 课堂状态评估（1-2句话）
2. 主要问题分析（如有）
3. 3个具体的教学建议
4. 推荐的课堂互动方式

请用简洁、实用的语言回答。
"""
        
        try:
            response = self.client.chat.completions.create(
                model=self.model,
                messages=[
                    {"role": "system", "content": "你是一个专业的课堂教学分析助手，提供简洁实用的教学建议。"},
                    {"role": "user", "content": prompt}
                ],
                max_tokens=800,
                temperature=0.7
            )
            
            return response.choices[0].message.content
            
        except Exception as e:
            return f"AI分析暂时不可用: {e}\n\n{self._generate_basic_analysis(classroom_data)}"
    
    def _generate_basic_analysis(self, classroom_data: Dict) -> str:
        """生成基础分析（无AI时使用）"""
        stats = classroom_data.get("classroom_stats", {})
        avg_attention = stats.get("average_attention", 0)
        active_students = stats.get("active_students", 0)
        total_students = stats.get("total_students", 0)
        
        analysis = "## 📊 课堂状态分析\n\n"
        
        # 状态评估
        if avg_attention >= 80:
            analysis += "### ✅ 课堂状态：优秀\n"
            analysis += "当前课堂注意力水平很高，学生参与度良好。\n\n"
        elif avg_attention >= 60:
            analysis += "### ⚠️ 课堂状态：正常\n"
            analysis += "课堂注意力处于正常水平，有提升空间。\n\n"
        else:
            analysis += "### 🚨 课堂状态：需要调整\n"
            analysis += "当前注意力水平较低，建议调整教学策略。\n\n"
        
        # 参与度分析
        participation_rate = (active_students / total_students * 100) if total_students > 0 else 0
        analysis += f"### 👥 参与度分析\n"
        analysis += f"- 活跃度：{participation_rate:.1f}% ({active_students}/{total_students})\n"
        analysis += f"- 平均注意力：{avg_attention}%\n\n"
        
        # 建议
        analysis += "### 💡 教学建议\n"
        if avg_attention < 50:
            analysis += "1. 🛑 暂停当前内容，进行快速互动\n"
            analysis += "2. 🎯 检查知识点难度是否合适\n"
            analysis += "3. 🔄 考虑用不同方式重新讲解\n"
        elif avg_attention < 70:
            analysis += "1. ⏰ 适当放慢讲解节奏\n"
            analysis += "2. 🙋 增加提问互动频次\n"
            analysis += "3. 👀 关注低注意力学生\n"
        else:
            analysis += "1. 📈 可以适当增加内容深度\n"
            analysis += "2. 🎮 增加挑战性练习\n"
            analysis += "3. 🌟 保持当前教学节奏\n"
        
        return analysis

# 全局实例
simple_dashboard_assistant = SimpleDashboardAssistant() 