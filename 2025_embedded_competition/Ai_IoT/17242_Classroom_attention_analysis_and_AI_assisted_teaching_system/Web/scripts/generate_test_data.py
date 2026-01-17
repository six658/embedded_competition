#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import sys
import os
sys.path.append(os.path.join(os.path.dirname(__file__), 'backend'))

from attention_database import AttentionDatabaseManager
import datetime
import random
from datetime import timedelta

def generate_fresh_test_data():
    """生成最新的测试数据"""
    
    # 初始化数据库连接
    db = AttentionDatabaseManager()
    if not db.connect():
        print("❌ 数据库连接失败")
        return False
    
    try:
        # 确保测试数据表存在
        db.create_test_data_table()
        
        cursor = db.connection.cursor()
        
        # 清除旧的测试数据
        cursor.execute("DELETE FROM test_attention_data WHERE data_type = 'test'")
        print("🗑️ 清除旧的测试数据")
        
        # 定义测试学生
        test_students = [
            {'id': '20224001', 'name': '张三'},
            {'id': '20224002', 'name': '李四'},
            {'id': '20224003', 'name': '王五'},
            {'id': '20224004', 'name': '赵六'},
            {'id': '20224005', 'name': '钱七'}
        ]
        
        # 生成测试数据 - 最近2小时
        current_time = datetime.datetime.now()
        start_time = current_time - timedelta(hours=2)
        
        # 每5分钟生成一次数据
        interval_minutes = 5
        total_intervals = int(2 * 60 / interval_minutes)  # 2小时 = 24个时间点
        
        print(f"🎯 开始生成测试数据: 2小时, {len(test_students)}个学生, {total_intervals}个时间点")
        
        total_records = 0
        
        for i in range(total_intervals):
            timestamp = start_time + timedelta(minutes=i * interval_minutes)
            
            for student in test_students:
                # 模拟不同的注意力模式
                base_score = 75  # 基础分数
                
                # 添加时间趋势
                time_progress = i / total_intervals  # 0-1
                if time_progress < 0.3:  # 前30%时间
                    time_factor = 10
                elif time_progress < 0.7:  # 中间40%时间
                    time_factor = -5
                else:  # 后30%时间
                    time_factor = 5
                
                # 添加个人特征
                if student['id'] == '20224001':  # 张三 - 学霸型
                    personal_factor = 15
                elif student['id'] == '20224002':  # 李四 - 普通型
                    personal_factor = 0
                elif student['id'] == '20224003':  # 王五 - 波动型
                    personal_factor = random.randint(-10, 10)
                elif student['id'] == '20224004':  # 赵六 - 下降型
                    personal_factor = -5 - int(time_progress * 10)
                else:  # 钱七 - 上升型
                    personal_factor = int(time_progress * 15) - 5
                
                # 添加随机波动
                random_factor = random.randint(-8, 8)
                
                # 计算最终分数
                final_score = base_score + time_factor + personal_factor + random_factor
                final_score = max(20, min(100, final_score))  # 限制在20-100之间
                
                # 插入测试数据
                cursor.execute("""
                    INSERT INTO test_attention_data 
                    (student_id, student_name, score, timestamp, data_type, session_id)
                    VALUES (%s, %s, %s, %s, 'test', 'test_session_001')
                """, (student['id'], student['name'], final_score, timestamp))
                
                total_records += 1
        
        db.connection.commit()
        cursor.close()
        
        print(f"✅ 测试图表数据生成完成: {total_records} 条记录")
        print(f"📅 时间范围: {start_time.strftime('%H:%M')} - {current_time.strftime('%H:%M')}")
        
        return True
        
    except Exception as e:
        print(f"❌ 生成测试数据失败: {e}")
        import traceback
        traceback.print_exc()
        return False
    finally:
        db.disconnect()

if __name__ == "__main__":
    print("🎓 开始生成最新的测试数据...")
    success = generate_fresh_test_data()
    if success:
        print("🎉 测试数据生成成功！现在可以访问前端页面查看图表了")
    else:
        print("❌ 测试数据生成失败") 