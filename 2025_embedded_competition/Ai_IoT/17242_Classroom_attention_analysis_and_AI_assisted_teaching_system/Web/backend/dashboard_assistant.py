#!/usr/bin/env python3
"""
主仪表板智能分析助手
集成DeepSeek API，提供实时课堂分析和教学建议
"""

import os
import json
import datetime
import asyncio
from typing import Dict, List, Optional, Generator
from openai import OpenAI
import mysql.connector
from db_helper import get_connection

class DashboardAssistant:
    """主仪表板智能分析助手"""
    
    def __init__(self):
        # DeepSeek API配置
        self.api_key = "sk-c2e6cacc1e1e43a990c598764fe1dfeb"
        try:
            # 简化客户端初始化，避免版本兼容性问题
            os.environ["OPENAI_API_KEY"] = self.api_key
            os.environ["OPENAI_BASE_URL"] = "https://api.deepseek.com"
            
            # 使用最简单的初始化方式避免版本兼容性问题
            self.client = OpenAI(
                api_key=self.api_key,
                base_url="https://api.deepseek.com"
            )
            self.model = "deepseek-chat"  # 使用DeepSeek-V3-0324
            print("✅ DeepSeek API客户端初始化成功")
        except Exception as e:
            print(f"⚠️ DeepSeek客户端初始化失败: {str(e)}")
            print("⚠️ 将使用备用分析模式")
            self.client = None
            self.model = "deepseek-chat"
        
    def get_real_time_classroom_data(self) -> Dict:
        """获取实时课堂数据"""
        connection = get_connection()
        if not connection:
            return {"error": "数据库连接失败"}
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取学生信息
            cursor.execute("SELECT student_id, student_name FROM students")
            students_info = cursor.fetchall()
            
            # 获取最近30分钟的注意力数据
            recent_data = []
            students_with_data = []
            
            for student in students_info:
                student_id = student["student_id"]
                try:
                    cursor.execute(f"""
                        SELECT 
                            '{student_id}' as student_id,
                            AVG(score) as avg_score,
                            COUNT(*) as record_count,
                            MAX(timestamp) as last_update,
                            TIMESTAMPDIFF(MINUTE, MAX(timestamp), NOW()) as minutes_since_last
                        FROM attention_records_{student_id}
                        WHERE timestamp > DATE_SUB(NOW(), INTERVAL 30 MINUTE)
                    """)
                    
                    result = cursor.fetchone()
                    if result and result["record_count"] > 0:
                        students_with_data.append({
                            "user_id": student_id,
                            "real_name": student["student_name"],
                            "total_records": result["record_count"],
                            "avg_attention": result["avg_score"],
                            "last_update": result["last_update"],
                            "minutes_since_last": result["minutes_since_last"]
                        })
                        
                        # 获取详细记录
                        cursor.execute(f"""
                            SELECT '{student_id}' as student_id, score, timestamp
                            FROM attention_records_{student_id}
                            WHERE timestamp > DATE_SUB(NOW(), INTERVAL 30 MINUTE)
                            ORDER BY timestamp DESC
                            LIMIT 50
                        """)
                        records = cursor.fetchall()
                        recent_data.extend(records)
                        
                except Exception as e:
                    # 如果表不存在或查询失败，跳过
                    continue
            
            # 计算课堂统计数据
            classroom_stats = {
                "total_students": len(students_info),
                "active_students": len([s for s in students_with_data if s["minutes_since_last"] <= 5]),
                "average_attention": 0,
                "attention_distribution": {"high": 0, "medium": 0, "low": 0, "offline": 0},
                "last_update": datetime.datetime.now().isoformat()
            }
            
            if students_with_data:
                total_attention = sum(float(s["avg_attention"]) for s in students_with_data if s["avg_attention"])
                active_count = len([s for s in students_with_data if s["avg_attention"]])
                if active_count > 0:
                    classroom_stats["average_attention"] = round(total_attention / active_count, 1)
                
                # 分析注意力分布
                for student in students_with_data:
                    avg_attention = float(student["avg_attention"]) if student["avg_attention"] else 0
                    if student["minutes_since_last"] > 10:
                        classroom_stats["attention_distribution"]["offline"] += 1
                    elif avg_attention >= 80:
                        classroom_stats["attention_distribution"]["high"] += 1
                    elif avg_attention >= 60:
                        classroom_stats["attention_distribution"]["medium"] += 1
                    else:
                        classroom_stats["attention_distribution"]["low"] += 1
            
            return {
                "students": students_with_data,
                "attention_records": recent_data,
                "classroom_stats": classroom_stats,
                "timestamp": datetime.datetime.now().isoformat()
            }
            
        except mysql.connector.Error as e:
            return {"error": f"获取课堂数据失败: {e}"}
        finally:
            cursor.close()
            connection.close()
    
    def generate_intelligent_analysis(self, classroom_data: Dict) -> Generator[str, None, None]:
        """生成智能课堂分析（流式输出）"""
        
        # 构建分析提示词
        stats = classroom_data.get("classroom_stats", {})
        students = classroom_data.get("students", [])
        
        prompt = f"""
你是一个专业的课堂教学分析助手。请基于以下实时课堂数据，为教师提供专业的教学分析和建议：

【当前课堂数据】
- 总学生数：{stats.get('total_students', 0)}人
- 在线学生数：{stats.get('active_students', 0)}人  
- 平均注意力：{stats.get('average_attention', 0)}%
- 注意力分布：
  * 高注意力(80%+)：{stats.get('attention_distribution', {}).get('high', 0)}人
  * 中注意力(60-79%)：{stats.get('attention_distribution', {}).get('medium', 0)}人
  * 低注意力(<60%)：{stats.get('attention_distribution', {}).get('low', 0)}人
  * 离线：{stats.get('attention_distribution', {}).get('offline', 0)}人

【学生详细情况】
"""
        
        for student in students[:5]:  # 只显示前5个学生的数据
            avg_attention = float(student["avg_attention"]) if student["avg_attention"] else 0
            minutes_since = student["minutes_since_last"] or 0
            prompt += f"- {student['real_name']}({student['user_id']})：平均注意力{avg_attention:.1f}%，{minutes_since}分钟前最后活动\n"
        
        prompt += """
请按以下格式提供分析：

1. 【课堂状态评估】
   - 总体评价当前课堂状态
   - 识别主要问题和亮点

2. 【注意力分析】
   - 分析注意力分布的含义
   - 识别需要关注的学生

3. 【即时建议】
   - 提供3-5个具体的教学调整建议
   - 建议优先级排序

4. 【互动策略】
   - 推荐适合当前状况的课堂互动方式
   - 如何重新调动学生积极性

请用简洁专业的语言，重点关注实用性和可操作性。
"""
        
        try:
            # 调用DeepSeek API进行流式响应
            response = self.client.chat.completions.create(
                model=self.model,
                messages=[
                    {"role": "system", "content": "你是一个专业的课堂教学分析助手，擅长分析学生注意力数据并提供实用的教学建议。"},
                    {"role": "user", "content": prompt}
                ],
                stream=True,
                temperature=0.7,
                max_tokens=1500
            )
            
            for chunk in response:
                if chunk.choices[0].delta.content is not None:
                    yield chunk.choices[0].delta.content
                    
        except Exception as e:
            yield f"⚠️ AI分析服务暂时不可用: {str(e)}\n\n"
            yield self._generate_fallback_analysis(classroom_data)
    
    def _generate_fallback_analysis(self, classroom_data: Dict) -> str:
        """当AI服务不可用时的备用分析"""
        stats = classroom_data.get("classroom_stats", {})
        avg_attention = stats.get("average_attention", 0)
        active_students = stats.get("active_students", 0)
        total_students = stats.get("total_students", 0)
        
        analysis = "## 📊 课堂状态分析\n\n"
        
        # 基础状态评估
        if avg_attention >= 80:
            analysis += "### ✅ 课堂状态：优秀\n当前课堂注意力水平很高，学生参与度良好。\n\n"
        elif avg_attention >= 60:
            analysis += "### ⚠️ 课堂状态：正常\n课堂注意力处于正常水平，有一定提升空间。\n\n"
        else:
            analysis += "### 🚨 课堂状态：需要调整\n当前注意力水平较低，建议立即调整教学策略。\n\n"
        
        # 参与度分析
        participation_rate = (active_students / total_students * 100) if total_students > 0 else 0
        analysis += f"### 👥 参与度分析\n"
        analysis += f"- 在线率：{participation_rate:.1f}% ({active_students}/{total_students})\n"
        
        if participation_rate < 50:
            analysis += "- 建议：检查网络连接或技术问题\n"
        elif participation_rate < 80:
            analysis += "- 建议：关注离线学生，确保他们能跟上进度\n"
        
        # 即时建议
        analysis += "\n### 💡 即时建议\n"
        if avg_attention < 50:
            analysis += "1. 🛑 暂停当前内容，进行互动环节\n"
            analysis += "2. 🎯 检查知识点难度是否过高\n"
            analysis += "3. 🔄 考虑重新讲解关键概念\n"
        elif avg_attention < 70:
            analysis += "1. ⏰ 适当放慢讲解节奏\n"
            analysis += "2. 🙋 增加提问和互动频次\n"
            analysis += "3. 👀 关注注意力较低的学生\n"
        else:
            analysis += "1. 📈 可以适当增加内容难度\n"
            analysis += "2. 🎮 增加挑战性问题或活动\n"
            analysis += "3. 🌟 保持当前良好的教学节奏\n"
        
        return analysis
    
    def generate_personalized_suggestions(self, student_id: str) -> str:
        """为特定学生生成个性化建议"""
        connection = get_connection()
        if not connection:
            return "无法连接数据库"
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取学生最近的表现数据
            table_name = f"attention_records_{student_id}"
            cursor.execute(f"""
                SELECT 
                    AVG(score) as avg_score,
                    MIN(score) as min_score,
                    MAX(score) as max_score,
                    COUNT(*) as record_count,
                    STDDEV(score) as score_variance
                FROM {table_name}
                WHERE timestamp > DATE_SUB(NOW(), INTERVAL 7 DAY)
            """)
            
            student_stats = cursor.fetchone()
            
            if not student_stats or student_stats["record_count"] == 0:
                return f"学生 {student_id} 最近7天无学习数据"
            
            # 获取学生基本信息
            cursor.execute("SELECT real_name FROM students WHERE user_id = %s", (student_id,))
            student_info = cursor.fetchone()
            student_name = student_info["real_name"] if student_info else student_id
            
            avg_score = float(student_stats["avg_score"])
            variance = float(student_stats["score_variance"]) if student_stats["score_variance"] else 0
            
            # 生成个性化建议
            suggestions = f"## 🎯 {student_name} 个性化学习建议\n\n"
            suggestions += f"### 📊 近期表现分析\n"
            suggestions += f"- 平均注意力：{avg_score:.1f}%\n"
            suggestions += f"- 注意力波动：{'较大' if variance > 20 else '正常' if variance > 10 else '较小'}\n"
            suggestions += f"- 数据记录：{student_stats['record_count']}次\n\n"
            
            suggestions += "### 💡 个性化建议\n"
            
            if avg_score >= 80:
                suggestions += "🌟 **优秀表现**\n"
                suggestions += "- 继续保持当前的学习状态\n"
                suggestions += "- 可以挑战更高难度的内容\n"
                suggestions += "- 考虑帮助其他同学提高\n"
            elif avg_score >= 60:
                suggestions += "📈 **稳步提升**\n"
                suggestions += "- 课前预习能帮助更好理解内容\n"
                suggestions += "- 多做课堂笔记，加深记忆\n"
                suggestions += "- 积极参与课堂讨论\n"
            else:
                suggestions += "⚠️ **需要改进**\n"
                suggestions += "- 确保充足的睡眠和休息\n"
                suggestions += "- 课前预习，降低理解难度\n"
                suggestions += "- 有疑问及时向老师求助\n"
                suggestions += "- 考虑调整学习环境\n"
            
            if variance > 20:
                suggestions += "\n🔄 **注意力稳定性建议**\n"
                suggestions += "- 建立固定的学习节奏\n"
                suggestions += "- 避免学习期间的干扰因素\n"
                suggestions += "- 使用番茄工作法等时间管理技巧\n"
            
            return suggestions
            
        except mysql.connector.Error as e:
            return f"获取学生数据失败: {e}"
        finally:
            cursor.close()
            connection.close()
    
    def analyze_class_trends(self, days: int = 7) -> str:
        """分析班级趋势"""
        connection = get_connection()
        if not connection:
            return "无法连接数据库"
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取最近几天的数据趋势
            cursor.execute("""
                SELECT 
                    DATE(timestamp) as date,
                    AVG(score) as daily_avg,
                    COUNT(*) as record_count,
                    COUNT(DISTINCT student_id) as active_students
                FROM (
                    SELECT * FROM attention_records_20224001
                    UNION ALL
                    SELECT * FROM attention_records_20224002
                ) all_records
                WHERE timestamp > DATE_SUB(NOW(), INTERVAL %s DAY)
                GROUP BY DATE(timestamp)
                ORDER BY date DESC
            """, (days,))
            
            daily_trends = cursor.fetchall()
            
            if not daily_trends:
                return "最近没有足够的数据进行趋势分析"
            
            # 分析趋势
            trend_analysis = "## 📈 班级学习趋势分析\n\n"
            trend_analysis += f"### 📅 最近{days}天概况\n"
            
            for i, day in enumerate(daily_trends):
                date_str = day["date"].strftime("%m-%d")
                avg_score = float(day["daily_avg"])
                trend_analysis += f"- {date_str}: 平均注意力 {avg_score:.1f}%，活跃学生 {day['active_students']}人\n"
            
            # 计算趋势方向
            if len(daily_trends) >= 3:
                recent_avg = sum(float(d["daily_avg"]) for d in daily_trends[:3]) / 3
                earlier_avg = sum(float(d["daily_avg"]) for d in daily_trends[-3:]) / 3
                
                trend_analysis += f"\n### 📊 趋势分析\n"
                if recent_avg > earlier_avg + 5:
                    trend_analysis += "🚀 **上升趋势** - 班级整体注意力在提升\n"
                    trend_analysis += "- 当前教学方法效果良好，建议继续保持\n"
                elif recent_avg < earlier_avg - 5:
                    trend_analysis += "📉 **下降趋势** - 需要关注注意力下滑\n"
                    trend_analysis += "- 建议调整教学策略或检查课程难度\n"
                else:
                    trend_analysis += "➡️ **稳定趋势** - 班级注意力保持稳定\n"
                    trend_analysis += "- 可以考虑增加一些新的互动元素\n"
            
            return trend_analysis
            
        except mysql.connector.Error as e:
            return f"趋势分析失败: {e}"
        finally:
            cursor.close()
            connection.close()

# 全局智能助手实例
dashboard_assistant = DashboardAssistant() 