#!/usr/bin/env python3
"""
智能学情分析模块
生成注意力热力图、困惑度分析、教学建议等
"""

import json
import datetime
import statistics
from typing import Dict, List, Optional, Tuple
import mysql.connector
from db_helper import get_connection
import requests
import random

class IntelligentAnalyzer:
    """智能学情分析器"""
    
    def __init__(self):
        self.llm_api_url = "https://api.openai.com/v1/chat/completions"  # 可替换为其他大模型API
        self.api_key = "your-api-key"  # 需要配置API密钥
    
    def generate_attention_heatmap(self, class_id: str, time_minutes: int = 30) -> Dict:
        """生成课堂注意力热力图数据"""
        connection = get_connection()
        if not connection:
            return {"error": "数据库连接失败"}
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取座位布局
            cursor.execute("""
                SELECT cl.*, u.real_name, 
                       COALESCE(AVG(ast.score), 0) as avg_attention,
                       COUNT(ast.score) as data_points
                FROM classroom_layout cl
                LEFT JOIN users u ON cl.user_id = u.user_id
                LEFT JOIN attention_stats ast ON u.user_id = ast.student_id 
                    AND ast.timestamp > DATE_SUB(NOW(), INTERVAL %s MINUTE)
                WHERE cl.class_id = %s AND cl.is_active = TRUE
                GROUP BY cl.layout_id
                ORDER BY cl.row_number, cl.col_number
            """, (time_minutes, class_id))
            
            seats = cursor.fetchall()
            
            # 构建热力图数据
            heatmap_data = {
                "seats": [],
                "statistics": {
                    "total_seats": len(seats),
                    "occupied_seats": 0,
                    "average_attention": 0,
                    "high_attention_seats": 0,
                    "low_attention_seats": 0
                },
                "time_range": time_minutes,
                "generated_at": datetime.datetime.now().isoformat()
            }
            
            total_attention = 0
            active_seats = 0
            
            for seat in seats:
                seat_data = {
                    "seat_number": seat["seat_number"],
                    "row": seat["row_number"],
                    "col": seat["col_number"],
                    "user_id": seat["user_id"],
                    "student_name": seat["real_name"],
                    "attention_score": float(seat["avg_attention"]) if seat["avg_attention"] else 0,
                    "data_points": seat["data_points"],
                    "status": "online" if seat["data_points"] > 0 else "offline" if seat["user_id"] else "empty"
                }
                
                # 计算注意力等级
                if seat_data["attention_score"] >= 80:
                    seat_data["attention_level"] = "high"
                    heatmap_data["statistics"]["high_attention_seats"] += 1
                elif seat_data["attention_score"] >= 60:
                    seat_data["attention_level"] = "medium"
                elif seat_data["attention_score"] > 0:
                    seat_data["attention_level"] = "low"
                    heatmap_data["statistics"]["low_attention_seats"] += 1
                else:
                    seat_data["attention_level"] = "no_data"
                
                if seat["user_id"]:
                    heatmap_data["statistics"]["occupied_seats"] += 1
                    if seat["data_points"] > 0:
                        total_attention += seat_data["attention_score"]
                        active_seats += 1
                
                heatmap_data["seats"].append(seat_data)
            
            # 计算整体统计
            if active_seats > 0:
                heatmap_data["statistics"]["average_attention"] = round(total_attention / active_seats, 1)
            
            return heatmap_data
            
        except mysql.connector.Error as e:
            return {"error": f"生成热力图失败: {e}"}
        finally:
            cursor.close()
            connection.close()
    
    def analyze_confusion_patterns(self, class_id: str, time_minutes: int = 30) -> Dict:
        """分析知识困惑模式"""
        connection = get_connection()
        if not connection:
            return {"error": "数据库连接失败"}
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取注意力数据分布
            cursor.execute("""
                SELECT 
                    student_id,
                    AVG(score) as avg_score,
                    STDDEV(score) as score_variance,
                    COUNT(*) as total_records,
                    SUM(CASE WHEN score < 50 THEN 1 ELSE 0 END) as low_attention_count,
                    MAX(timestamp) as last_activity
                FROM attention_stats 
                WHERE timestamp > DATE_SUB(NOW(), INTERVAL %s MINUTE)
                GROUP BY student_id
            """, (time_minutes,))
            
            student_data = cursor.fetchall()
            
            confusion_analysis = {
                "patterns": [],
                "overall_confusion_level": "low",
                "recommended_actions": [],
                "statistics": {
                    "total_students": len(student_data),
                    "confused_students": 0,
                    "need_attention_students": 0
                }
            }
            
            for student in student_data:
                student_id = student["student_id"]
                avg_score = float(student["avg_score"]) if student["avg_score"] else 0
                variance = float(student["score_variance"]) if student["score_variance"] else 0
                low_attention_rate = (student["low_attention_count"] / student["total_records"]) * 100
                
                # 判断困惑程度
                confusion_level = "low"
                confusion_indicators = []
                
                if avg_score < 50:
                    confusion_level = "high"
                    confusion_indicators.append("平均注意力过低")
                    confusion_analysis["statistics"]["confused_students"] += 1
                elif avg_score < 70:
                    confusion_level = "medium"
                    confusion_indicators.append("注意力偏低")
                    confusion_analysis["statistics"]["need_attention_students"] += 1
                
                if variance > 20:
                    confusion_indicators.append("注意力波动较大")
                    if confusion_level == "low":
                        confusion_level = "medium"
                
                if low_attention_rate > 30:
                    confusion_indicators.append("低注意力频次过高")
                    if confusion_level != "high":
                        confusion_level = "medium"
                
                confusion_analysis["patterns"].append({
                    "student_id": student_id,
                    "confusion_level": confusion_level,
                    "avg_attention": round(avg_score, 1),
                    "attention_variance": round(variance, 1),
                    "low_attention_rate": round(low_attention_rate, 1),
                    "indicators": confusion_indicators
                })
            
            # 生成整体困惑程度和建议
            if confusion_analysis["statistics"]["confused_students"] > len(student_data) * 0.3:
                confusion_analysis["overall_confusion_level"] = "high"
                confusion_analysis["recommended_actions"].extend([
                    "建议暂停讲解，进行互动问答",
                    "检查当前知识点是否需要重新讲解",
                    "考虑增加实例演示或练习"
                ])
            elif confusion_analysis["statistics"]["need_attention_students"] > len(student_data) * 0.2:
                confusion_analysis["overall_confusion_level"] = "medium"
                confusion_analysis["recommended_actions"].extend([
                    "可以适当放慢讲解节奏",
                    "增加与学生的互动频次",
                    "关注注意力较低的学生"
                ])
            else:
                confusion_analysis["recommended_actions"].extend([
                    "当前课堂状态良好",
                    "可以适当增加难度或进度"
                ])
            
            return confusion_analysis
            
        except mysql.connector.Error as e:
            return {"error": f"分析困惑模式失败: {e}"}
        finally:
            cursor.close()
            connection.close()
    
    def generate_teaching_suggestions(self, heatmap_data: Dict, confusion_data: Dict = None) -> Dict:
        """基于分析结果生成教学建议"""
        suggestions = {
            "immediate_actions": [],
            "teaching_strategies": [],
            "interaction_suggestions": [],
            "content_adjustments": [],
            "priority_level": "normal"
        }
        
        # 基于注意力热力图的建议
        avg_attention = heatmap_data.get("statistics", {}).get("average_attention", 0)
        low_attention_seats = heatmap_data.get("statistics", {}).get("low_attention_seats", 0)
        total_active = heatmap_data.get("statistics", {}).get("occupied_seats", 1)
        
        if avg_attention < 50:
            suggestions["priority_level"] = "urgent"
            suggestions["immediate_actions"].extend([
                "🚨 立即暂停当前讲解",
                "📋 进行快速课堂互动或小测验",
                "🔄 重新梳理当前知识点"
            ])
        elif avg_attention < 70:
            suggestions["priority_level"] = "high"
            suggestions["immediate_actions"].extend([
                "⚠️ 适当调整讲解节奏",
                "🙋 增加提问互动频次",
                "👀 关注注意力较低的学生"
            ])
        
        # 交互建议
        if low_attention_seats > total_active * 0.3:
            suggestions["interaction_suggestions"].extend([
                "🎲 组织小组讨论活动",
                "🏃 安排短暂的课堂休息",
                "🎮 使用游戏化教学元素",
                "📱 利用课堂投票或问答工具"
            ])
        
        suggestions["generated_at"] = datetime.datetime.now().isoformat()
        suggestions["based_on"] = {
            "average_attention": avg_attention,
            "active_students": total_active
        }
        
        return suggestions
    
    def get_student_personal_analysis(self, student_id: str, days: int = 7) -> Dict:
        """获取学生个人学情分析"""
        connection = get_connection()
        if not connection:
            return {"error": "数据库连接失败"}
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            # 获取学生基本信息
            cursor.execute("""
                SELECT user_id, real_name, class_id, seat_number
                FROM users WHERE user_id = %s
            """, (student_id,))
            
            student_info = cursor.fetchone()
            if not student_info:
                return {"error": "学生不存在"}
            
            # 获取注意力数据
            cursor.execute("""
                SELECT 
                    DATE(timestamp) as date,
                    AVG(score) as daily_avg,
                    MIN(score) as daily_min,
                    MAX(score) as daily_max,
                    COUNT(*) as record_count,
                    SUM(CASE WHEN score >= 80 THEN 1 ELSE 0 END) as high_attention_count,
                    SUM(CASE WHEN score < 50 THEN 1 ELSE 0 END) as low_attention_count
                FROM attention_stats 
                WHERE student_id = %s AND timestamp > DATE_SUB(NOW(), INTERVAL %s DAY)
                GROUP BY DATE(timestamp)
                ORDER BY date DESC
            """, (student_id, days))
            
            daily_stats = cursor.fetchall()
            
            # 获取最近的注意力记录
            cursor.execute("""
                SELECT score, timestamp
                FROM attention_stats 
                WHERE student_id = %s AND timestamp > DATE_SUB(NOW(), INTERVAL 2 HOUR)
                ORDER BY timestamp DESC
                LIMIT 20
            """, (student_id,))
            
            recent_records = cursor.fetchall()
            
            # 计算分析结果
            analysis = {
                "student_info": student_info,
                "performance_summary": {},
                "daily_trends": [],
                "recent_activity": [],
                "learning_insights": [],
                "recommendations": []
            }
            
            # 计算总体表现
            if daily_stats:
                all_scores = []
                total_records = 0
                high_attention_total = 0
                low_attention_total = 0
                
                for day in daily_stats:
                    all_scores.append(float(day["daily_avg"]))
                    total_records += day["record_count"]
                    high_attention_total += day["high_attention_count"]
                    low_attention_total += day["low_attention_count"]
                    
                    analysis["daily_trends"].append({
                        "date": day["date"].strftime("%Y-%m-%d"),
                        "average_attention": round(float(day["daily_avg"]), 1),
                        "min_attention": day["daily_min"],
                        "max_attention": day["daily_max"],
                        "record_count": day["record_count"],
                        "high_attention_rate": round((day["high_attention_count"] / day["record_count"]) * 100, 1)
                    })
                
                analysis["performance_summary"] = {
                    "overall_average": round(statistics.mean(all_scores), 1),
                    "trend": "improving" if len(all_scores) > 1 and all_scores[0] > all_scores[-1] else "stable",
                    "total_records": total_records,
                    "high_attention_rate": round((high_attention_total / total_records) * 100, 1) if total_records > 0 else 0,
                    "low_attention_rate": round((low_attention_total / total_records) * 100, 1) if total_records > 0 else 0
                }
                
                # 生成学习洞察
                avg_score = analysis["performance_summary"]["overall_average"]
                if avg_score >= 80:
                    analysis["learning_insights"].append("🌟 注意力表现优秀，学习状态良好")
                    analysis["recommendations"].extend([
                        "保持当前的学习节奏",
                        "可以挑战更有难度的内容",
                        "帮助其他同学提高注意力"
                    ])
                elif avg_score >= 60:
                    analysis["learning_insights"].append("📈 注意力表现正常，还有提升空间")
                    analysis["recommendations"].extend([
                        "尝试在课前预习相关内容",
                        "课堂上可以多做笔记",
                        "积极参与课堂互动"
                    ])
                else:
                    analysis["learning_insights"].append("⚠️ 注意力需要提升，建议调整学习方法")
                    analysis["recommendations"].extend([
                        "确保充足的睡眠时间",
                        "课前预习，提高理解度",
                        "如有疑问及时向老师求助",
                        "尝试使用注意力训练方法"
                    ])
            
            # 处理最近活动
            for record in recent_records:
                analysis["recent_activity"].append({
                    "score": record["score"],
                    "time": record["timestamp"].strftime("%H:%M:%S"),
                    "level": "high" if record["score"] >= 80 else "medium" if record["score"] >= 60 else "low"
                })
            
            return analysis
            
        except mysql.connector.Error as e:
            return {"error": f"获取学生分析失败: {e}"}
        finally:
            cursor.close()
            connection.close()
    
    def simulate_llm_response(self, prompt: str) -> str:
        """模拟大模型响应（实际项目中应该调用真实的LLM API）"""
        # 这里使用预设的响应来模拟大模型
        responses = [
            "建议适当放慢讲解节奏，增加互动环节，让学生有更多时间消化知识点。",
            "当前课堂氛围较好，可以适当增加一些挑战性问题来维持学生的参与度。",
            "注意到部分学生注意力下降，建议插入一个5分钟的小组讨论环节。",
            "可以结合实际案例来解释当前概念，提高学生的理解和兴趣。",
            "建议在下一个知识点前进行快速回顾，确保所有学生跟上进度。"
        ]
        return random.choice(responses)

# 全局智能分析器实例
intelligent_analyzer = IntelligentAnalyzer() 