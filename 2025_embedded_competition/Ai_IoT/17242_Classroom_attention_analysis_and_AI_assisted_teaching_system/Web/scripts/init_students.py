#!/usr/bin/env python3
"""
学生初始化脚本
用于注册学生并创建对应的数据表
"""

import sys
import os

# 添加backend目录到路径
backend_path = os.path.join(os.path.dirname(__file__), 'backend')
sys.path.insert(0, backend_path)

try:
    from attention_database import AttentionDatabaseManager
except ImportError:
    # 如果上面的导入失败，尝试直接导入
    from backend.attention_database import AttentionDatabaseManager
import logging

# 配置日志
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

def main():
    """初始化学生数据"""
    # 初始化数据库管理器
    db_manager = AttentionDatabaseManager()
    
    try:
        # 连接数据库
        if not db_manager.connect():
            logger.error("❌ 数据库连接失败")
            return False
        
        print("🔗 数据库连接成功")
        
        # 创建基础表结构
        if not db_manager.create_attention_tables():
            logger.error("❌ 创建基础表失败")
            return False
        
        print("✅ 基础表结构创建成功")
        
        # 学生信息列表
        students = [
            {
                'student_id': '20224001',
                'student_name': '张三',
                'class_id': 'CS2022'
            },
            {
                'student_id': '20224002', 
                'student_name': '李四',
                'class_id': 'CS2022'
            }
        ]
        
        # 注册学生
        for student in students:
            success = db_manager.register_student(
                student_id=student['student_id'],
                student_name=student['student_name'],
                class_id=student['class_id']
            )
            
            if success:
                print(f"✅ 学生 {student['student_name']}({student['student_id']}) 注册成功")
            else:
                print(f"❌ 学生 {student['student_name']}({student['student_id']}) 注册失败")
        
        # 显示注册结果
        print("\n📋 当前注册的学生列表:")
        students_list = db_manager.get_students_list()
        for student in students_list:
            print(f"  🎓 {student['student_name']} ({student['student_id']}) - {student['class_id']} - 状态: {student['status']}")
        
        print(f"\n🎉 初始化完成! 共注册了 {len(students_list)} 个学生")
        print("\n💡 现在可以开始接收注意力数据了！")
        print("\n📝 数据表结构:")
        print("  - students: 学生信息主表")
        print("  - attention_records_20224001: 张三的注意力数据表")
        print("  - attention_records_20224002: 李四的注意力数据表") 
        print("  - class_sessions: 课堂会话表")
        print("  - attention_stats: 统计汇总表")
        
        return True
        
    except Exception as e:
        logger.error(f"❌ 初始化过程中发生错误: {e}")
        return False
        
    finally:
        db_manager.disconnect()

def test_insert_sample_data():
    """插入一些测试数据"""
    db_manager = AttentionDatabaseManager()
    
    try:
        if not db_manager.connect():
            return False
            
        print("\n🧪 插入测试数据...")
        
        # 为两个学生插入测试数据
        import random
        from datetime import datetime, timedelta
        
        base_time = datetime.now()
        
        for i in range(10):  # 插入10条测试数据
            # 张三的数据
            score1 = random.randint(60, 95)
            timestamp1 = base_time - timedelta(minutes=i*2)
            db_manager.insert_attention_record(
                student_id='20224001',
                score=score1,
                source_ip='127.0.0.1',
                raw_data={'test': True, 'iteration': i}
            )
            
            # 李四的数据
            score2 = random.randint(50, 90)
            timestamp2 = base_time - timedelta(minutes=i*2+1)
            db_manager.insert_attention_record(
                student_id='20224002', 
                score=score2,
                source_ip='127.0.0.1',
                raw_data={'test': True, 'iteration': i}
            )
        
        print("✅ 测试数据插入完成")
        
        # 显示统计信息
        print("\n📊 学生统计信息:")
        stats = db_manager.get_student_attention_stats()
        for stat in stats:
            print(f"  👤 {stat['student_name']}: 平均注意力 {stat['avg_score']}, 记录数 {stat['record_count']}")
        
        return True
        
    except Exception as e:
        logger.error(f"❌ 测试数据插入失败: {e}")
        return False
        
    finally:
        db_manager.disconnect()

if __name__ == "__main__":
    print("🚀 开始初始化学生数据库...")
    
    # 执行初始化
    if main():
        # 询问是否插入测试数据
        response = input("\n❓ 是否插入一些测试数据？(y/n): ").strip().lower()
        if response in ['y', 'yes', '是']:
            test_insert_sample_data()
    
    print("\n🏁 初始化脚本执行完成！") 