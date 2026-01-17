#!/usr/bin/env python3

import sys
sys.path.append('./backend')

from config import config
import mysql.connector
import datetime

# DeepSeek API配置
try:
    from openai import OpenAI
    client = OpenAI(
        api_key="sk-c2e6cacc1e1e43a990c598764fe1dfeb",
        base_url="https://api.deepseek.com"
    )
    ai_available = True
    print("✅ DeepSeek API客户端初始化成功")
except Exception as e:
    print(f"⚠️ DeepSeek API不可用: {e}")
    client = None
    ai_available = False

def get_classroom_data():
    """获取课堂数据"""
    try:
        conn = mysql.connector.connect(**config.get_db_config())
        cursor = conn.cursor(dictionary=True)
        
        # 获取活跃学生
        cursor.execute("SELECT student_id, student_name FROM students WHERE status = 'active'")
        students = cursor.fetchall()
        
        active_students = 0
        total_attention = 0
        student_details = []
        
        for student in students:
            student_id = student["student_id"]
            try:
                # 获取最近30分钟数据
                cursor.execute(f"""
                    SELECT 
                        AVG(score) as avg_score,
                        COUNT(*) as record_count,
                        MAX(timestamp) as last_update
                    FROM attention_records_{student_id}
                    WHERE timestamp > DATE_SUB(NOW(), INTERVAL 30 MINUTE)
                """)
                
                result = cursor.fetchone()
                if result and result["record_count"] and result["record_count"] > 0:
                    avg_score = float(result["avg_score"])
                    active_students += 1
                    total_attention += avg_score
                    
                    student_details.append({
                        "name": student["student_name"],
                        "id": student_id,
                        "attention": round(avg_score, 1),
                        "records": result["record_count"]
                    })
                    
            except Exception as e:
                continue
        
        avg_attention = round(total_attention / active_students, 1) if active_students > 0 else 0
        
        return {
            "total_students": len(students),
            "active_students": active_students,
            "average_attention": avg_attention,
            "student_details": student_details
        }
        
    except Exception as e:
        return {"error": str(e)}
    finally:
        if 'cursor' in locals():
            cursor.close()
        if 'conn' in locals():
            conn.close()

def generate_ai_analysis(classroom_data):
    """生成AI分析"""
    if not ai_available:
        return generate_basic_analysis(classroom_data)
    
    prompt = f"""
你是课堂教学分析助手。基于以下数据提供简洁分析：

课堂情况：
- 总学生：{classroom_data['total_students']}人
- 活跃学生：{classroom_data['active_students']}人  
- 平均注意力：{classroom_data['average_attention']}%

学生详情：
{chr(10).join([f"- {s['name']}({s['id']})：{s['attention']}%" for s in classroom_data['student_details']])}

请提供：
1. 简洁的状态评估
2. 主要发现
3. 3个教学建议

用简洁专业的语言回答。
"""
    
    try:
        response = client.chat.completions.create(
            model="deepseek-chat",
            messages=[
                {"role": "system", "content": "你是专业的教学分析助手，提供简洁实用的建议。"},
                {"role": "user", "content": prompt}
            ],
            max_tokens=500,
            temperature=0.7
        )
        return response.choices[0].message.content
    except Exception as e:
        return f"AI分析错误: {e}\n\n{generate_basic_analysis(classroom_data)}"

def generate_basic_analysis(classroom_data):
    """基础分析"""
    avg = classroom_data.get('average_attention', 0)
    active = classroom_data.get('active_students', 0)
    total = classroom_data.get('total_students', 0)
    
    if avg >= 80:
        status = "优秀 ✅"
        suggestions = ["保持当前节奏", "可增加挑战内容", "鼓励学生互助"]
    elif avg >= 60:
        status = "正常 ⚠️"
        suggestions = ["适当放慢节奏", "增加互动环节", "关注低注意力学生"]
    else:
        status = "需要调整 🚨"
        suggestions = ["暂停并互动", "检查内容难度", "重新组织讲解"]
    
    return f"""
📊 课堂状态：{status}
📈 平均注意力：{avg}%
👥 参与度：{active}/{total}人

💡 建议：
{chr(10).join([f"{i+1}. {s}" for i, s in enumerate(suggestions)])}
"""

def main():
    print("🧠 智能课堂分析助手测试")
    print("=" * 40)
    
    print("\n1. 获取课堂数据...")
    data = get_classroom_data()
    
    if "error" in data:
        print(f"❌ 错误: {data['error']}")
        return
    
    print("✅ 数据获取成功")
    print(f"📊 课堂概况: {data['active_students']}/{data['total_students']}人在线, 平均注意力{data['average_attention']}%")
    
    print("\n2. 生成AI分析...")
    analysis = generate_ai_analysis(data)
    print("📝 分析结果:")
    print("-" * 30)
    print(analysis)
    print("-" * 30)
    
    print("\n🎯 测试完成!")

if __name__ == "__main__":
    main() 