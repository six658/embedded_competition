#!/usr/bin/env python3
"""
注意力数据库管理器 (分表版本)
专门处理学生课堂注意力数据的存储和分析
支持按学生分表，提高大数据量查询性能
"""

import mysql.connector
import datetime
import json
import logging
from typing import Dict, List, Optional, Any, Tuple
from decimal import Decimal
from connection_pool import get_connection_pool

logger = logging.getLogger(__name__)

class AttentionDatabaseManager:
    """注意力数据库管理器 - 分表版本"""
    
    def __init__(self, host='localhost', port=3306, user='root', password='123456', database='LLM_Teach_assist'):
        self.host = host
        self.port = port
        self.user = user
        self.password = password
        self.database = database
        self.connection = None
        
        # 初始化连接池
        self.connection_pool = get_connection_pool(
            host=host, port=port, user=user, 
            password=password, database=database
        )
        
    def _convert_decimal_to_float(self, data):
        """转换Decimal类型为float，解决JSON序列化问题"""
        if isinstance(data, dict):
            return {key: self._convert_decimal_to_float(value) for key, value in data.items()}
        elif isinstance(data, list):
            return [self._convert_decimal_to_float(item) for item in data]
        elif isinstance(data, Decimal):
            return float(data)
        else:
            return data
    
    def connect(self) -> bool:
        """从连接池获取数据库连接"""
        try:
            self.connection = self.connection_pool.get_connection()
            if self.connection:
                logger.debug("🔗 从连接池获取连接成功")
                return True
            else:
                logger.error("❌ 从连接池获取连接失败")
                return False
        except Exception as e:
            logger.error(f"❌ 连接池获取连接错误: {e}")
            return False
    
    def disconnect(self):
        """归还连接到连接池"""
        if self.connection:
            try:
                self.connection_pool.return_connection(self.connection)
                self.connection = None
                logger.debug("🔒 连接已归还到连接池")
            except Exception as e:
                logger.error(f"❌ 归还连接失败: {e}")
    
    def create_attention_tables(self) -> bool:
        """创建注意力相关数据表"""
        try:
            cursor = self.connection.cursor()
            
            # 1. 学生信息主表
            students_sql = """
            CREATE TABLE IF NOT EXISTS students (
                id INT AUTO_INCREMENT PRIMARY KEY,
                student_id VARCHAR(20) UNIQUE NOT NULL COMMENT '学生学号',
                student_name VARCHAR(50) COMMENT '学生姓名',
                class_id VARCHAR(20) COMMENT '班级号',
                device_id VARCHAR(100) COMMENT 'IoT设备ID',
                status ENUM('active', 'inactive') DEFAULT 'active' COMMENT '状态',
                table_name VARCHAR(50) COMMENT '对应的数据表名',
                total_records INT DEFAULT 0 COMMENT '总记录数',
                avg_attention DECIMAL(5,2) COMMENT '平均注意力',
                last_update DATETIME COMMENT '最后更新时间',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                INDEX idx_student_id (student_id),
                INDEX idx_class_id (class_id),
                INDEX idx_device_id (device_id),
                INDEX idx_status (status)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='学生信息主表'
            """
            
            # 2. 课堂会话表
            class_sessions_sql = """
            CREATE TABLE IF NOT EXISTS class_sessions (
                id INT AUTO_INCREMENT PRIMARY KEY,
                session_id VARCHAR(50) UNIQUE NOT NULL COMMENT '课堂会话ID',
                class_name VARCHAR(100) COMMENT '课程名称',
                teacher_name VARCHAR(50) COMMENT '教师姓名',
                start_time DATETIME COMMENT '开始时间',
                end_time DATETIME COMMENT '结束时间',
                status ENUM('active', 'completed', 'paused') DEFAULT 'active' COMMENT '状态',
                student_count INT DEFAULT 0 COMMENT '学生数量',
                avg_attention DECIMAL(5,2) COMMENT '平均注意力',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                INDEX idx_session_id (session_id),
                INDEX idx_start_time (start_time),
                INDEX idx_status (status)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='课堂会话表'
            """
            
            # 3. 注意力统计汇总表
            attention_stats_sql = """
            CREATE TABLE IF NOT EXISTS attention_stats (
                id INT AUTO_INCREMENT PRIMARY KEY,
                student_id VARCHAR(20) NOT NULL COMMENT '学生学号',
                date DATE NOT NULL COMMENT '统计日期',
                hour INT COMMENT '小时(0-23)，NULL表示全天统计',
                avg_score DECIMAL(5,2) COMMENT '平均注意力',
                min_score INT COMMENT '最低注意力',
                max_score INT COMMENT '最高注意力',
                record_count INT COMMENT '记录数量',
                low_attention_count INT DEFAULT 0 COMMENT '低注意力次数(<60)',
                high_attention_count INT DEFAULT 0 COMMENT '高注意力次数(>=80)',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                UNIQUE KEY uk_student_date_hour (student_id, date, hour),
                INDEX idx_date (date),
                INDEX idx_student_id (student_id)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='注意力统计汇总表'
            """
            
            # 4. 系统配置表
            system_config_sql = """
            CREATE TABLE IF NOT EXISTS system_config (
                id INT AUTO_INCREMENT PRIMARY KEY,
                config_key VARCHAR(50) UNIQUE NOT NULL COMMENT '配置键',
                config_value TEXT COMMENT '配置值',
                description VARCHAR(200) COMMENT '配置说明',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='系统配置表'
            """
            
            # 5. 环境数据表
            environment_data_sql = """
            CREATE TABLE IF NOT EXISTS environment_data (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,
                device_id VARCHAR(50) COMMENT '设备ID',
                temperature DECIMAL(5,2) COMMENT '温度(摄氏度)',
                humidity DECIMAL(5,2) COMMENT '湿度(%)',
                combustible_gas DECIMAL(8,2) COMMENT '可燃气体浓度(ppm)',
                light DECIMAL(8,2) COMMENT '光照强度(lux)',
                noise DECIMAL(5,2) COMMENT '噪声(dB)',
                co2 DECIMAL(8,2) COMMENT 'CO2浓度(ppm)',
                timestamp DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3) COMMENT '采集时间',
                source_ip VARCHAR(45) COMMENT '数据来源IP',
                raw_data JSON COMMENT '原始数据',
                status ENUM('normal', 'warning', 'alarm') DEFAULT 'normal' COMMENT '状态',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                INDEX idx_device_id (device_id),
                INDEX idx_timestamp (timestamp),
                INDEX idx_status (status),
                INDEX idx_temperature (temperature),
                INDEX idx_humidity (humidity),
                INDEX idx_combustible_gas (combustible_gas)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='环境数据表'
            """
            
            # 执行创建表语句
            tables = [
                ("students", students_sql),
                ("class_sessions", class_sessions_sql),
                ("attention_stats", attention_stats_sql),
                ("system_config", system_config_sql),
                ("environment_data", environment_data_sql)
            ]
            
            for table_name, sql in tables:
                cursor.execute(sql)
                logger.info(f"✅ 数据表 {table_name} 创建成功")
            
            self.connection.commit()
            cursor.close()
            return True
            
        except Exception as e:
            logger.error(f"❌ 创建注意力数据表失败: {e}")
            return False
    
    def _get_student_table_name(self, student_id: str) -> str:
        """获取学生对应的数据表名"""
        return f"attention_records_{student_id}"
    
    def create_student_table(self, student_id: str) -> bool:
        """为学生创建专用的注意力记录表"""
        try:
            cursor = self.connection.cursor()
            table_name = self._get_student_table_name(student_id)
            
            sql = f"""
            CREATE TABLE IF NOT EXISTS {table_name} (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,
                score INT NOT NULL COMMENT '注意力评分(0-100)',
                timestamp DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3) COMMENT '记录时间',
                source_ip VARCHAR(45) COMMENT '数据来源IP',
                raw_data JSON COMMENT '原始数据',
                session_id VARCHAR(50) COMMENT '课堂会话ID',
                device_id VARCHAR(50) COMMENT '设备ID',
                confidence DECIMAL(5,2) COMMENT '置信度',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                INDEX idx_timestamp (timestamp),
                INDEX idx_score (score),
                INDEX idx_session_id (session_id),
                INDEX idx_device_id (device_id)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='学生{student_id}注意力记录表'
            """
            
            cursor.execute(sql)
            self.connection.commit()
            cursor.close()
            
            logger.info(f"✅ 学生表 {table_name} 创建成功")
            return True
            
        except Exception as e:
            logger.error(f"❌ 创建学生表失败: {e}")
            return False
    
    def register_student(self, student_id: str, student_name: str, class_id: str = None, device_id: str = None) -> bool:
        """注册学生并创建对应数据表"""
        try:
            # 1. 创建学生专用表
            if not self.create_student_table(student_id):
                return False
            
            # 2. 插入或更新学生信息
            cursor = self.connection.cursor()
            table_name = self._get_student_table_name(student_id)
            
            sql = """
            INSERT INTO students (student_id, student_name, class_id, device_id, table_name, status)
            VALUES (%s, %s, %s, %s, %s, 'active')
            ON DUPLICATE KEY UPDATE 
                student_name = VALUES(student_name),
                class_id = VALUES(class_id),
                device_id = VALUES(device_id),
                table_name = VALUES(table_name),
                status = 'active',
                updated_at = CURRENT_TIMESTAMP
            """
            
            cursor.execute(sql, (student_id, student_name, class_id, device_id, table_name))
            self.connection.commit()
            cursor.close()
            
            logger.info(f"✅ 学生 {student_name}({student_id}) 注册成功，设备ID: {device_id}")
            return True
            
        except Exception as e:
            logger.error(f"❌ 注册学生失败: {e}")
            return False
    
    def insert_attention_record(self, student_id: str, score: int, source_ip: str = None, 
                              raw_data: dict = None, session_id: str = None, 
                              device_id: str = None, confidence: float = None) -> bool:
        """插入注意力记录到学生专用表"""
        try:
            # 检查学生是否存在，不存在则先注册
            if not self._student_exists(student_id):
                logger.warning(f"学生 {student_id} 不存在，尝试自动注册")
                if not self.register_student(student_id, f"学生{student_id}"):
                    return False
            
            # 如果没有提供session_id，自动关联当前活跃的课堂会话
            if not session_id:
                session_id = self.get_current_session_id()
            
            cursor = self.connection.cursor()
            table_name = self._get_student_table_name(student_id)
            
            sql = f"""
            INSERT INTO {table_name} (score, source_ip, raw_data, session_id, device_id, confidence)
            VALUES (%s, %s, %s, %s, %s, %s)
            """
            
            raw_data_json = json.dumps(raw_data, ensure_ascii=False) if raw_data else None
            cursor.execute(sql, (score, source_ip, raw_data_json, session_id, device_id, confidence))
            
            # 更新学生主表统计信息
            self._update_student_stats(student_id)
            
            self.connection.commit()
            cursor.close()
            
            logger.info(f"✅ 注意力记录已保存: 学生{student_id}, 评分{score}")
            return True
            
        except Exception as e:
            logger.error(f"❌ 插入注意力记录失败: {e}")
            return False
    
    def _student_exists(self, student_id: str) -> bool:
        """检查学生是否存在"""
        try:
            cursor = self.connection.cursor()
            sql = "SELECT COUNT(*) FROM students WHERE student_id = %s AND status = 'active'"
            cursor.execute(sql, (student_id,))
            count = cursor.fetchone()[0]
            cursor.close()
            return count > 0
        except Exception as e:
            logger.error(f"❌ 检查学生存在性失败: {e}")
            return False
    
    def _update_student_stats(self, student_id: str):
        """更新学生主表的统计信息"""
        try:
            cursor = self.connection.cursor()
            table_name = self._get_student_table_name(student_id)
            
            # 计算统计信息
            stats_sql = f"""
            SELECT 
                COUNT(*) as total_records,
                AVG(score) as avg_attention,
                MAX(timestamp) as last_update
            FROM {table_name}
            """
            
            cursor.execute(stats_sql)
            stats = cursor.fetchone()
            
            if stats:
                # 更新学生主表
                update_sql = """
                UPDATE students 
                SET total_records = %s, avg_attention = %s, last_update = %s, updated_at = CURRENT_TIMESTAMP
                WHERE student_id = %s
                """
                cursor.execute(update_sql, (stats[0], stats[1], stats[2], student_id))
            
            cursor.close()
            
        except Exception as e:
            logger.error(f"❌ 更新学生统计失败: {e}")
    
    def get_recent_attention_records(self, student_id: str = None, limit: int = 50) -> List[Dict]:
        """获取最近的注意力记录"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            records = []
            
            if student_id:
                # 查询指定学生
                if not self._student_exists(student_id):
                    return []
                    
                table_name = self._get_student_table_name(student_id)
                sql = f"""
                SELECT 
                    id,
                    '{student_id}' as student_id,
                    score,
                    timestamp,
                    source_ip,
                    session_id,
                    device_id,
                    confidence
                FROM {table_name}
                ORDER BY timestamp DESC
                LIMIT %s
                """
                cursor.execute(sql, (limit,))
                records = cursor.fetchall()
                
                # 添加学生姓名
                for record in records:
                    record['student_name'] = self._get_student_name(student_id)
                    
            else:
                # 查询所有活跃学生，每人取部分记录
                active_students = self._get_active_students()
                per_student_limit = max(1, limit // len(active_students)) if active_students else limit
                
                for student in active_students:
                    table_name = self._get_student_table_name(student['student_id'])
                    sql = f"""
                    SELECT 
                        id,
                        '{student['student_id']}' as student_id,
                        score,
                        timestamp,
                        source_ip,
                        session_id,
                        device_id,
                        confidence
                    FROM {table_name}
                    ORDER BY timestamp DESC
                    LIMIT %s
                    """
                    cursor.execute(sql, (per_student_limit,))
                    student_records = cursor.fetchall()
                    
                    # 添加学生姓名
                    for record in student_records:
                        record['student_name'] = student['student_name']
                    
                    records.extend(student_records)
                
                # 按时间排序
                records.sort(key=lambda x: x['timestamp'], reverse=True)
                records = records[:limit]
            
            cursor.close()
            
            # 转换时间格式
            for record in records:
                if record['timestamp']:
                    record['timestamp'] = record['timestamp'].isoformat()
            
            return records
            
        except Exception as e:
            logger.error(f"❌ 获取注意力记录失败: {e}")
            return []
    
    def _get_active_students(self) -> List[Dict]:
        """获取活跃学生列表"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            sql = """
            SELECT student_id, student_name, class_id, table_name
            FROM students 
            WHERE status = 'active'
            ORDER BY last_update DESC
            """
            cursor.execute(sql)
            students = cursor.fetchall()
            cursor.close()
            return students
        except Exception as e:
            logger.error(f"❌ 获取活跃学生失败: {e}")
            return []
    
    def _get_student_name(self, student_id: str) -> str:
        """获取学生姓名"""
        try:
            cursor = self.connection.cursor()
            sql = "SELECT student_name FROM students WHERE student_id = %s"
            cursor.execute(sql, (student_id,))
            result = cursor.fetchone()
            cursor.close()
            return result[0] if result and result[0] else f"学生{student_id}"
        except Exception as e:
            logger.error(f"❌ 获取学生姓名失败: {e}")
            return f"学生{student_id}"
    
    def get_student_attention_stats(self, student_id: str = None, hours: int = 24) -> List[Dict]:
        """获取学生注意力统计"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            stats = []
            
            if student_id:
                # 查询指定学生
                if self._student_exists(student_id):
                    stats = self._get_single_student_stats(student_id, hours)
            else:
                # 查询所有活跃学生
                active_students = self._get_active_students()
                for student in active_students:
                    student_stats = self._get_single_student_stats(student['student_id'], hours)
                    if student_stats:
                        stats.extend(student_stats)
                
                # 按平均注意力排序
                stats.sort(key=lambda x: x.get('avg_score', 0), reverse=True)
            
            cursor.close()
            return stats
            
        except Exception as e:
            logger.error(f"❌ 获取学生统计失败: {e}")
            return []
    
    def _get_single_student_stats(self, student_id: str, hours: int) -> List[Dict]:
        """获取单个学生的统计信息"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            table_name = self._get_student_table_name(student_id)
            
            sql = f"""
            SELECT 
                '{student_id}' as student_id,
                COUNT(*) as record_count,
                AVG(score) as avg_score,
                MIN(score) as min_score,
                MAX(score) as max_score,
                SUM(CASE WHEN score < 60 THEN 1 ELSE 0 END) as low_attention_count,
                SUM(CASE WHEN score >= 80 THEN 1 ELSE 0 END) as high_attention_count,
                MAX(timestamp) as last_record_time
            FROM {table_name}
            WHERE timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)
            """
            
            cursor.execute(sql, (hours,))
            stats = cursor.fetchone()
            cursor.close()
            
            if stats and stats['record_count'] > 0:
                # 添加学生姓名
                stats['student_name'] = self._get_student_name(student_id)
                
                # 转换时间格式
                if stats['last_record_time']:
                    stats['last_record_time'] = stats['last_record_time'].isoformat()
                
                # 转换数据类型
                stats = self._convert_decimal_to_float(stats)
                
                # 格式化数据
                if stats.get('avg_score'):
                    stats['avg_score'] = round(stats['avg_score'], 2)
                
                # 计算百分比
                total = stats['record_count']
                stats['low_attention_rate'] = round((stats['low_attention_count'] or 0) / total * 100, 2)
                stats['high_attention_rate'] = round((stats['high_attention_count'] or 0) / total * 100, 2)
                
                return [stats]
            
            return []
            
        except Exception as e:
            logger.error(f"❌ 获取学生 {student_id} 统计失败: {e}")
            return []
    
    def get_class_attention_summary(self, hours: int = 24) -> Dict:
        """获取课堂注意力概览"""
        try:
            active_students = self._get_active_students()
            if not active_students:
                return {}
            
            all_stats = []
            total_records = 0
            total_students = len(active_students)
            all_scores = []
            high_attention_total = 0
            low_attention_total = 0
            first_record = None
            last_record = None
            
            # 汇总所有学生数据
            for student in active_students:
                student_stats = self._get_single_student_stats(student['student_id'], hours)
                if student_stats:
                    stat = student_stats[0]
                    total_records += stat['record_count']
                    high_attention_total += stat['high_attention_count']
                    low_attention_total += stat['low_attention_count']
                    
                    # 收集所有分数用于计算整体平均值
                    cursor = self.connection.cursor()
                    table_name = self._get_student_table_name(student['student_id'])
                    sql = f"""
                    SELECT score, timestamp 
                    FROM {table_name}
                    WHERE timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)
                    ORDER BY timestamp
                    """
                    cursor.execute(sql, (hours,))
                    records = cursor.fetchall()
                    cursor.close()
                    
                    for record in records:
                        all_scores.append(record[0])
                        if first_record is None or record[1] < first_record:
                            first_record = record[1]
                        if last_record is None or record[1] > last_record:
                            last_record = record[1]
            
            # 计算整体统计
            summary = {
                'total_students': total_students,
                'total_records': total_records,
                'avg_attention': round(sum(all_scores) / len(all_scores), 2) if all_scores else 0,
                'high_attention_count': high_attention_total,
                'low_attention_count': low_attention_total,
                'first_record': first_record.isoformat() if first_record else None,
                'last_record': last_record.isoformat() if last_record else None
            }
            
            # 计算百分比
            if total_records > 0:
                summary['high_attention_rate'] = round(high_attention_total / total_records * 100, 2)
                summary['low_attention_rate'] = round(low_attention_total / total_records * 100, 2)
            else:
                summary['high_attention_rate'] = 0
                summary['low_attention_rate'] = 0
            
            return summary
            
        except Exception as e:
            logger.error(f"❌ 获取课堂概览失败: {e}")
            return {}
    
    def get_attention_timeline(self, hours: int = 2, student_id: str = None) -> List[Dict]:
        """获取注意力时间线数据"""
        try:
            timeline_data = []
            
            if student_id:
                # 查询指定学生
                if self._student_exists(student_id):
                    timeline_data = self._get_student_timeline(student_id, hours)
            else:
                # 查询所有活跃学生，合并时间线
                active_students = self._get_active_students()
                all_records = []
                
                for student in active_students:
                    student_timeline = self._get_student_timeline(student['student_id'], hours)
                    all_records.extend(student_timeline)
                
                # 按时间分组合并
                timeline_data = self._merge_timeline_data(all_records)
            
            return timeline_data
            
        except Exception as e:
            logger.error(f"❌ 获取时间线数据失败: {e}")
            return []
    
    def _get_student_timeline(self, student_id: str, hours: int) -> List[Dict]:
        """获取单个学生的时间线数据"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            table_name = self._get_student_table_name(student_id)
            
            sql = f"""
            SELECT 
                score,
                timestamp,
                '{student_id}' as student_id
            FROM {table_name}
            WHERE timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)
            ORDER BY timestamp DESC
            """
            
            cursor.execute(sql, (hours,))
            records = cursor.fetchall()
            cursor.close()
            
            return records
            
        except Exception as e:
            logger.error(f"❌ 获取学生 {student_id} 时间线失败: {e}")
            return []
    
    def _merge_timeline_data(self, all_records: List[Dict]) -> List[Dict]:
        """合并多个学生的时间线数据，按10分钟区间分组"""
        try:
            from collections import defaultdict
            
            # 按10分钟时间槽分组
            time_groups = defaultdict(list)
            
            for record in all_records:
                timestamp = record['timestamp']
                if isinstance(timestamp, str):
                    from datetime import datetime
                    timestamp = datetime.fromisoformat(timestamp.replace('Z', '+00:00'))
                
                # 计算10分钟时间槽
                minute_group = (timestamp.minute // 10) * 10
                time_slot = timestamp.replace(minute=minute_group, second=0, microsecond=0)
                time_key = time_slot.strftime('%Y-%m-%d %H:%M')
                
                time_groups[time_key].append({
                    'score': record['score'],
                    'student_id': record['student_id']
                })
            
            # 计算每个时间槽的统计
            timeline = []
            for time_key, records in time_groups.items():
                scores = [r['score'] for r in records]
                students = set(r['student_id'] for r in records)
                
                timeline.append({
                    'time_slot': time_key.split(' ')[1],  # 只保留时间部分
                    'avg_score': round(sum(scores) / len(scores), 2),
                    'record_count': len(records),
                    'student_count': len(students),
                    'max_timestamp': time_key
                })
            
            # 按时间倒序排列，取最近30个点
            timeline.sort(key=lambda x: x['max_timestamp'], reverse=True)
            return timeline[:30]
            
        except Exception as e:
            logger.error(f"❌ 合并时间线数据失败: {e}")
            return []
    
    def get_students_list(self) -> List[Dict]:
        """获取学生列表"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            sql = """
            SELECT 
                student_id,
                student_name,
                class_id,
                status,
                total_records,
                avg_attention,
                last_update,
                created_at
            FROM students
            ORDER BY last_update DESC, student_id
            """
            cursor.execute(sql)
            students = cursor.fetchall()
            cursor.close()
            
            # 转换数据格式
            for student in students:
                if student['last_update']:
                    student['last_update'] = student['last_update'].isoformat()
                if student['created_at']:
                    student['created_at'] = student['created_at'].isoformat()
                
                # 转换Decimal
                student = self._convert_decimal_to_float(student)
                if student.get('avg_attention'):
                    student['avg_attention'] = round(student['avg_attention'], 2)
            
            return students
            
        except Exception as e:
            logger.error(f"❌ 获取学生列表失败: {e}")
            return []
    
    def delete_student_data(self, student_id: str, keep_days: int = 0) -> bool:
        """删除学生数据（可选择保留最近几天）"""
        try:
            cursor = self.connection.cursor()
            table_name = self._get_student_table_name(student_id)
            
            if keep_days > 0:
                # 删除指定天数之前的数据
                sql = f"""
                DELETE FROM {table_name}
                WHERE timestamp < DATE_SUB(NOW(), INTERVAL %s DAY)
                """
                cursor.execute(sql, (keep_days,))
                deleted_count = cursor.rowcount
                logger.info(f"✅ 删除学生 {student_id} {keep_days}天前的数据，共 {deleted_count} 条")
            else:
                # 删除所有数据
                sql = f"TRUNCATE TABLE {table_name}"
                cursor.execute(sql)
                logger.info(f"✅ 清空学生 {student_id} 的所有数据")
            
            # 更新学生统计信息
            self._update_student_stats(student_id)
            
            self.connection.commit()
            cursor.close()
            return True
            
        except Exception as e:
            logger.error(f"❌ 删除学生数据失败: {e}")
            return False

    # =================== 课堂会话管理方法 ===================
    
    def start_class_session(self, class_name: str, teacher_name: str) -> Optional[str]:
        """开始新的课堂会话"""
        try:
            cursor = self.connection.cursor()
            
            # 生成唯一的会话ID，添加随机数避免重复
            import random
            timestamp = datetime.datetime.now().strftime('%Y%m%d_%H%M%S')
            random_suffix = random.randint(1000, 9999)
            session_id = f"session_{timestamp}_{random_suffix}"
            
            # 确保session_id唯一性，如果存在则重新生成
            while True:
                cursor.execute("SELECT COUNT(*) FROM class_sessions WHERE session_id = %s", (session_id,))
                if cursor.fetchone()[0] == 0:
                    break
                # 如果存在重复，重新生成
                random_suffix = random.randint(1000, 9999)
                session_id = f"session_{timestamp}_{random_suffix}"
            
            # 先结束任何活跃的会话
            cursor.execute("""
                UPDATE class_sessions 
                SET status = 'completed', end_time = NOW()
                WHERE status = 'active'
            """)
            
            # 创建新会话
            cursor.execute("""
                INSERT INTO class_sessions (session_id, class_name, teacher_name, start_time, status)
                VALUES (%s, %s, %s, NOW(), 'active')
            """, (session_id, class_name, teacher_name))
            
            self.connection.commit()
            cursor.close()
            
            logger.info(f"✅ 新课堂会话已开始: {session_id}")
            return session_id
            
        except Exception as e:
            logger.error(f"❌ 开始课堂会话失败: {e}")
            return None
    
    def end_class_session(self, session_id: str = None) -> bool:
        """结束课堂会话"""
        try:
            cursor = self.connection.cursor()
            
            if session_id:
                # 结束指定会话
                cursor.execute("""
                    UPDATE class_sessions 
                    SET status = 'completed', end_time = NOW()
                    WHERE session_id = %s AND status = 'active'
                """, (session_id,))
            else:
                # 结束所有活跃会话
                cursor.execute("""
                    UPDATE class_sessions 
                    SET status = 'completed', end_time = NOW()
                    WHERE status = 'active'
                """)
            
            updated_rows = cursor.rowcount
            
            # 计算会话统计数据
            if session_id:
                self._update_session_stats(session_id)
            
            self.connection.commit()
            cursor.close()
            
            if updated_rows > 0:
                logger.info(f"✅ 课堂会话已结束: {session_id or '所有活跃会话'}")
                return True
            else:
                logger.warning(f"⚠️ 未找到活跃的课堂会话: {session_id}")
                return False
            
        except Exception as e:
            logger.error(f"❌ 结束课堂会话失败: {e}")
            return False
    
    def get_active_session(self) -> Optional[Dict]:
        """获取当前活跃的课堂会话"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            cursor.execute("""
                SELECT * FROM class_sessions 
                WHERE status = 'active'
                ORDER BY start_time DESC
                LIMIT 1
            """)
            
            session = cursor.fetchone()
            cursor.close()
            
            if session:
                # 转换时间格式
                if session.get('start_time') and hasattr(session['start_time'], 'isoformat'):
                    session['start_time'] = session['start_time'].isoformat()
                if session.get('end_time') and hasattr(session['end_time'], 'isoformat'):
                    session['end_time'] = session['end_time'].isoformat()
                if session.get('created_at') and hasattr(session['created_at'], 'isoformat'):
                    session['created_at'] = session['created_at'].isoformat()
                
                # 转换Decimal类型
                session = self._convert_decimal_to_float(session)
            
            return session
            
        except Exception as e:
            logger.error(f"❌ 获取活跃课堂会话失败: {e}")
            return None
    
    def get_class_sessions(self, limit: int = 20, teacher_name: str = None) -> List[Dict]:
        """获取课堂会话历史"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            if teacher_name:
                cursor.execute("""
                    SELECT * FROM class_sessions 
                    WHERE teacher_name = %s
                    ORDER BY start_time DESC
                    LIMIT %s
                """, (teacher_name, limit))
            else:
                cursor.execute("""
                    SELECT * FROM class_sessions 
                    ORDER BY start_time DESC
                    LIMIT %s
                """, (limit,))
            
            sessions = cursor.fetchall()
            cursor.close()
            
            # 转换数据格式
            for session in sessions:
                start_time_obj = session.get('start_time')
                end_time_obj = session.get('end_time')
                created_at_obj = session.get('created_at')
                
                # 转换时间格式并保存原始对象用于计算
                if start_time_obj and hasattr(start_time_obj, 'isoformat'):
                    session['start_time'] = start_time_obj.isoformat()
                if end_time_obj and hasattr(end_time_obj, 'isoformat'):
                    session['end_time'] = end_time_obj.isoformat()
                if created_at_obj and hasattr(created_at_obj, 'isoformat'):
                    session['created_at'] = created_at_obj.isoformat()
                
                # 计算课堂时长
                if start_time_obj and end_time_obj:
                    duration = end_time_obj - start_time_obj
                    session['duration_minutes'] = int(duration.total_seconds() / 60)
                elif session['status'] == 'active' and start_time_obj:
                    now = datetime.datetime.now()
                    duration = now - start_time_obj
                    session['duration_minutes'] = int(duration.total_seconds() / 60)
                
                # 转换Decimal类型
                session = self._convert_decimal_to_float(session)
            
            return sessions
            
        except Exception as e:
            logger.error(f"❌ 获取课堂会话历史失败: {e}")
            return []
    
    def get_session_attention_data(self, session_id: str) -> Dict:
        """获取特定课堂会话的注意力数据"""
        try:
            # 获取会话信息
            cursor = self.connection.cursor(dictionary=True)
            cursor.execute("""
                SELECT * FROM class_sessions WHERE session_id = %s
            """, (session_id,))
            session_info = cursor.fetchone()
            cursor.close()
            
            if not session_info:
                return {}
            
            # 获取该会话的所有注意力数据
            attention_data = []
            active_students = self._get_active_students()
            
            for student in active_students:
                table_name = self._get_student_table_name(student['student_id'])
                cursor = self.connection.cursor(dictionary=True)
                
                cursor.execute(f"""
                    SELECT score, timestamp, student_id
                    FROM {table_name}
                    WHERE session_id = %s
                    ORDER BY timestamp
                """, (session_id,))
                
                records = cursor.fetchall()
                cursor.close()
                
                # 转换时间格式
                for record in records:
                    record['student_id'] = student['student_id']
                    record['student_name'] = student['student_name']
                    if record.get('timestamp'):
                        record['timestamp'] = record['timestamp'].isoformat()
                
                attention_data.extend(records)
            
            # 计算统计数据
            all_scores = [record['score'] for record in attention_data]
            student_ids = set(record['student_id'] for record in attention_data)
            
            stats = {
                'session_info': session_info,
                'total_records': len(attention_data),
                'student_count': len(student_ids),
                'avg_attention': round(sum(all_scores) / len(all_scores), 2) if all_scores else 0,
                'max_attention': max(all_scores) if all_scores else 0,
                'min_attention': min(all_scores) if all_scores else 0,
                'records': attention_data
            }
            
            return stats
            
        except Exception as e:
            logger.error(f"❌ 获取课堂会话数据失败: {e}")
            return {}
    
    def _update_session_stats(self, session_id: str):
        """更新课堂会话统计数据"""
        try:
            # 统计该会话的注意力数据
            attention_scores = []
            student_count = 0
            active_students = self._get_active_students()
            
            for student in active_students:
                table_name = self._get_student_table_name(student['student_id'])
                cursor = self.connection.cursor()
                
                cursor.execute(f"""
                    SELECT COUNT(*), AVG(score) 
                    FROM {table_name}
                    WHERE session_id = %s
                """, (session_id,))
                
                result = cursor.fetchone()
                cursor.close()
                
                if result and result[0] > 0:
                    student_count += 1
                    if result[1]:
                        attention_scores.append(float(result[1]))
            
            # 更新会话统计
            avg_attention = round(sum(attention_scores) / len(attention_scores), 2) if attention_scores else 0
            
            cursor = self.connection.cursor()
            cursor.execute("""
                UPDATE class_sessions 
                SET student_count = %s, avg_attention = %s
                WHERE session_id = %s
            """, (student_count, avg_attention, session_id))
            
            self.connection.commit()
            cursor.close()
            
        except Exception as e:
            logger.error(f"❌ 更新会话统计失败: {e}")
    
    def get_current_session_id(self) -> Optional[str]:
        """获取当前活跃课堂的session_id"""
        session = self.get_active_session()
        return session['session_id'] if session else None
    
    # =================== 环境数据管理方法 ===================
    
    def insert_environment_record(self, device_id: str = 'unknown', temperature: float = None, 
                                humidity: float = None, combustible_gas: float = None,
                                light: float = None, noise: float = None, co2: float = None,
                                source_ip: str = None, raw_data: dict = None) -> bool:
        """插入环境数据记录"""
        try:
            cursor = self.connection.cursor()
            
            # 状态判断逻辑
            status = 'normal'
            if temperature is not None and (temperature < 10 or temperature > 35):
                status = 'warning'
            if humidity is not None and (humidity < 30 or humidity > 80):
                status = 'warning'
            if combustible_gas is not None and combustible_gas > 1000:  # ppm阈值
                status = 'alarm'
            if temperature is not None and (temperature < 5 or temperature > 40):
                status = 'alarm'
            
            sql = """
            INSERT INTO environment_data 
            (device_id, temperature, humidity, combustible_gas, light, noise, co2, source_ip, raw_data, status)
            VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s, %s)
            """
            
            values = (
                device_id,
                temperature,
                humidity, 
                combustible_gas,
                light,
                noise,
                co2,
                source_ip,
                json.dumps(raw_data, ensure_ascii=False) if raw_data else None,
                status
            )
            
            cursor.execute(sql, values)
            self.connection.commit()
            record_id = cursor.lastrowid
            cursor.close()
            
            logger.info(f"✅ 环境数据记录插入成功: ID={record_id}, 设备={device_id}, 温度={temperature}°C, 湿度={humidity}%, 可燃气体={combustible_gas}ppm")
            return True
            
        except Exception as e:
            logger.error(f"❌ 插入环境数据失败: {e}")
            return False
    
    def get_recent_environment_records(self, device_id: str = None, limit: int = 50, hours: int = 24) -> List[Dict]:
        """获取最近的环境数据记录"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            # 构建查询条件
            where_conditions = []
            params = []
            
            if device_id:
                where_conditions.append("device_id = %s")
                params.append(device_id)
            
            where_conditions.append("timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)")
            params.append(hours)
            
            where_clause = "WHERE " + " AND ".join(where_conditions) if where_conditions else ""
            
            sql = f"""
            SELECT id, device_id, temperature, humidity, combustible_gas, light, noise, co2,
                   timestamp, source_ip, status, created_at
            FROM environment_data 
            {where_clause}
            ORDER BY timestamp DESC 
            LIMIT %s
            """
            
            params.append(limit)
            cursor.execute(sql, params)
            records = cursor.fetchall()
            cursor.close()
            
            # 转换数据类型
            result = self._convert_decimal_to_float(records)
            logger.info(f"📊 获取环境数据记录: {len(result)}条")
            return result
            
        except Exception as e:
            logger.error(f"❌ 获取环境数据失败: {e}")
            return []
    
    def get_latest_environment_data(self, device_id: str = None) -> Optional[Dict]:
        """获取最新环境数据"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            if device_id:
                sql = """
                SELECT * FROM environment_data 
                WHERE device_id = %s 
                ORDER BY timestamp DESC 
                LIMIT 1
                """
                cursor.execute(sql, (device_id,))
            else:
                sql = """
                SELECT * FROM environment_data 
                ORDER BY timestamp DESC 
                LIMIT 1
                """
                cursor.execute(sql)
            
            result = cursor.fetchone()
            cursor.close()
            
            if result:
                # 转换数据类型
                converted_result = self._convert_decimal_to_float(result)
                
                # 确保所有datetime字段都转换为字符串
                for field in ['timestamp', 'created_at']:
                    if field in converted_result and converted_result[field]:
                        if hasattr(converted_result[field], 'isoformat'):
                            # 如果是datetime对象，转换为ISO格式字符串
                            converted_result[field] = converted_result[field].isoformat()
                        elif not isinstance(converted_result[field], str):
                            # 如果不是字符串且不是datetime，转换为字符串
                            converted_result[field] = str(converted_result[field])
                
                logger.info(f"📊 获取最新环境数据: 设备={converted_result['device_id']}, 温度={converted_result.get('temperature')}°C")
                return converted_result
            else:
                logger.warning("⚠️ 没有找到环境数据")
                return None
                
        except Exception as e:
            logger.error(f"❌ 获取最新环境数据失败: {e}")
            return None
    
    def get_environment_stats(self, device_id: str = None, hours: int = 24) -> Dict:
        """获取环境数据统计"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            where_clause = ""
            params = []
            
            if device_id:
                where_clause = "WHERE device_id = %s AND timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)"
                params = [device_id, hours]
            else:
                where_clause = "WHERE timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)"
                params = [hours]
            
            sql = f"""
            SELECT 
                COUNT(*) as total_records,
                AVG(temperature) as avg_temperature,
                MIN(temperature) as min_temperature,
                MAX(temperature) as max_temperature,
                AVG(humidity) as avg_humidity,
                MIN(humidity) as min_humidity,
                MAX(humidity) as max_humidity,
                AVG(combustible_gas) as avg_combustible_gas,
                MIN(combustible_gas) as min_combustible_gas,
                MAX(combustible_gas) as max_combustible_gas,
                SUM(CASE WHEN status = 'alarm' THEN 1 ELSE 0 END) as alarm_count,
                SUM(CASE WHEN status = 'warning' THEN 1 ELSE 0 END) as warning_count,
                SUM(CASE WHEN status = 'normal' THEN 1 ELSE 0 END) as normal_count
            FROM environment_data 
            {where_clause}
            """
            
            cursor.execute(sql, params)
            result = cursor.fetchone()
            cursor.close()
            
            if result:
                stats = self._convert_decimal_to_float(result)
                logger.info(f"📊 环境数据统计: 总记录={stats['total_records']}, 警报={stats['alarm_count']}")
                return stats
            else:
                return {}
                
        except Exception as e:
            logger.error(f"❌ 获取环境数据统计失败: {e}")
            return {}

    def get_environment_history(self, hours: int = 24, limit: int = 50) -> List[Dict]:
        """获取环境数据历史记录（专为前端图表优化）"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            sql = """
            SELECT 
                id,
                device_id,
                temperature,
                humidity,
                combustible_gas,
                light,
                noise,
                co2,
                status,
                timestamp,
                source_ip,
                created_at
            FROM environment_data 
            WHERE timestamp >= DATE_SUB(NOW(), INTERVAL %s HOUR)
            ORDER BY timestamp DESC 
            LIMIT %s
            """
            
            cursor.execute(sql, (hours, limit))
            records = cursor.fetchall()
            cursor.close()
            
            # 转换数据类型并格式化时间戳
            result = []
            for record in records:
                # 转换Decimal类型
                converted_record = self._convert_decimal_to_float(record)
                
                # 确保所有datetime字段都转换为字符串
                for field in ['timestamp', 'created_at']:
                    if field in converted_record and converted_record[field]:
                        if hasattr(converted_record[field], 'isoformat'):
                            # 如果是datetime对象，转换为ISO格式字符串
                            converted_record[field] = converted_record[field].isoformat()
                        elif not isinstance(converted_record[field], str):
                            # 如果不是字符串且不是datetime，转换为字符串
                            converted_record[field] = str(converted_record[field])
                
                result.append(converted_record)
            
            logger.info(f"📊 获取环境历史数据: {len(result)}条记录，时间范围{hours}小时")
            return result
            
        except Exception as e:
            logger.error(f"❌ 获取环境历史数据失败: {e}")
            return []
    
    # ============= 设备ID管理相关方法 =============
    
    def get_device_id_by_student(self, student_id: str) -> Optional[str]:
        """根据学号获取设备ID"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            sql = "SELECT device_id FROM students WHERE student_id = %s AND status = 'active'"
            cursor.execute(sql, (student_id,))
            result = cursor.fetchone()
            cursor.close()
            
            if result and result['device_id']:
                logger.debug(f"🔍 学生{student_id}的设备ID: {result['device_id']}")
                return result['device_id']
            else:
                logger.warning(f"⚠️ 学生{student_id}没有关联的设备ID")
                return None
                
        except Exception as e:
            logger.error(f"❌ 获取学生{student_id}的设备ID失败: {e}")
            return None
    
    def update_student_device_id(self, student_id: str, device_id: str) -> bool:
        """更新学生的设备ID"""
        try:
            cursor = self.connection.cursor()
            sql = """
            UPDATE students 
            SET device_id = %s, updated_at = CURRENT_TIMESTAMP 
            WHERE student_id = %s AND status = 'active'
            """
            cursor.execute(sql, (device_id, student_id))
            self.connection.commit()
            
            if cursor.rowcount > 0:
                logger.info(f"✅ 学生{student_id}的设备ID已更新为: {device_id}")
                cursor.close()
                return True
            else:
                logger.warning(f"⚠️ 学生{student_id}不存在或状态非活跃，无法更新设备ID")
                cursor.close()
                return False
                
        except Exception as e:
            logger.error(f"❌ 更新学生{student_id}的设备ID失败: {e}")
            return False
    
    def get_student_by_device_id(self, device_id: str) -> Optional[Dict]:
        """根据设备ID获取学生信息"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            sql = """
            SELECT student_id, student_name, class_id, device_id, status 
            FROM students 
            WHERE device_id = %s AND status = 'active'
            """
            cursor.execute(sql, (device_id,))
            result = cursor.fetchone()
            cursor.close()
            
            if result:
                logger.debug(f"🔍 设备{device_id}对应的学生: {result['student_id']} - {result['student_name']}")
                return result
            else:
                logger.warning(f"⚠️ 设备{device_id}没有关联的学生")
                return None
                
        except Exception as e:
            logger.error(f"❌ 根据设备ID{device_id}获取学生信息失败: {e}")
            return None
    
    def get_all_student_device_mappings(self) -> List[Dict]:
        """获取所有学生设备映射关系"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            sql = """
            SELECT student_id, student_name, class_id, device_id, status, updated_at 
            FROM students 
            WHERE status = 'active' AND device_id IS NOT NULL AND device_id != ''
            ORDER BY student_id
            """
            cursor.execute(sql)
            result = cursor.fetchall()
            cursor.close()
            
            logger.info(f"📋 获取学生设备映射关系: {len(result)}条记录")
            return result
            
        except Exception as e:
            logger.error(f"❌ 获取学生设备映射关系失败: {e}")
            return []
    
    def remove_student_device_mapping(self, student_id: str) -> bool:
        """移除学生的设备ID映射"""
        try:
            cursor = self.connection.cursor()
            
            # 移除设备ID映射
            cursor.execute("""
                UPDATE students 
                SET device_id = NULL 
                WHERE student_id = %s
            """, (student_id,))
            
            affected_rows = cursor.rowcount
            self.connection.commit()
            cursor.close()
            
            if affected_rows > 0:
                logger.info(f"✅ 学生{student_id}的设备映射已移除")
                return True
            else:
                logger.warning(f"⚠️ 学生{student_id}不存在或无设备映射")
                return False
                
        except Exception as e:
            logger.error(f"❌ 移除设备映射失败: {e}")
            return False

    def create_test_data_table(self) -> bool:
        """创建测试数据表，用于图表测试"""
        try:
            cursor = self.connection.cursor()
            
            # 创建测试数据表
            test_data_sql = """
            CREATE TABLE IF NOT EXISTS test_attention_data (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,
                student_id VARCHAR(20) NOT NULL COMMENT '学生学号',
                student_name VARCHAR(50) COMMENT '学生姓名',
                score INT NOT NULL COMMENT '注意力评分(0-100)',
                timestamp DATETIME(3) NOT NULL COMMENT '时间戳',
                data_type ENUM('real', 'test', 'demo') DEFAULT 'test' COMMENT '数据类型',
                session_id VARCHAR(50) COMMENT '课堂会话ID',
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                INDEX idx_student_id (student_id),
                INDEX idx_timestamp (timestamp),
                INDEX idx_score (score),
                INDEX idx_data_type (data_type)
            ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='测试注意力数据表'
            """
            
            cursor.execute(test_data_sql)
            logger.info("✅ 测试数据表 test_attention_data 创建成功")
            
            self.connection.commit()
            cursor.close()
            return True
            
        except Exception as e:
            logger.error(f"❌ 创建测试数据表失败: {e}")
            return False
    
    def generate_test_chart_data(self, hours: int = 2, student_count: int = 3) -> bool:
        """生成测试图表数据"""
        try:
            cursor = self.connection.cursor()
            
            # 清除旧的测试数据
            cursor.execute("DELETE FROM test_attention_data WHERE data_type = 'test'")
            
            import random
            from datetime import timedelta
            
            # 定义测试学生
            test_students = [
                {'id': '20224001', 'name': '张三'},
                {'id': '20224002', 'name': '李四'},
                {'id': '20224003', 'name': '王五'},
                {'id': '20224004', 'name': '赵六'},
                {'id': '20224005', 'name': '钱七'}
            ]
            
            # 限制学生数量
            test_students = test_students[:student_count]
            
            # 生成测试数据
            current_time = datetime.datetime.now()
            start_time = current_time - timedelta(hours=hours)
            
            # 每5分钟生成一次数据
            interval_minutes = 5
            total_intervals = int(hours * 60 / interval_minutes)
            
            logger.info(f"🎯 开始生成测试数据: {hours}小时, {student_count}个学生, {total_intervals}个时间点")
            
            for i in range(total_intervals):
                timestamp = start_time + timedelta(minutes=i * interval_minutes)
                
                for student in test_students:
                    # 模拟不同的注意力模式
                    base_score = 75  # 基础分数
                    
                    # 添加时间趋势 (课程开始时注意力较高，中间可能下降，结束时回升)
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
            
            self.connection.commit()
            
            # 统计生成的数据
            cursor.execute("SELECT COUNT(*) FROM test_attention_data WHERE data_type = 'test'")
            total_records = cursor.fetchone()[0]
            
            cursor.close()
            
            logger.info(f"✅ 测试图表数据生成完成: {total_records} 条记录")
            return True
            
        except Exception as e:
            logger.error(f"❌ 生成测试数据失败: {e}")
            import traceback
            logger.error(f"❌ 详细错误: {traceback.format_exc()}")
            return False
    
    def get_test_chart_data(self, hours: int = 2) -> Dict:
        """获取测试图表数据"""
        try:
            cursor = self.connection.cursor(dictionary=True)
            
            # 获取时间范围内的测试数据
            cursor.execute("""
                SELECT 
                    student_id,
                    student_name,
                    score,
                    timestamp
                FROM test_attention_data 
                WHERE data_type = 'test' 
                AND timestamp >= NOW() - INTERVAL %s HOUR
                ORDER BY timestamp ASC, student_id ASC
            """, (hours,))
            
            records = cursor.fetchall()
            cursor.close()
            
            if not records:
                logger.warning("⚠️ 没有找到测试数据")
                return {
                    'status': 'warning',
                    'message': '没有测试数据，请先生成测试数据',
                    'data': {}
                }
            
            # 转换数据格式
            records = self._convert_decimal_to_float(records)
            
            # 按学生分组数据
            students_data = {}
            time_points = set()
            
            for record in records:
                student_id = record['student_id']
                timestamp_str = record['timestamp'].strftime('%H:%M')
                
                if student_id not in students_data:
                    students_data[student_id] = {
                        'name': record['student_name'],
                        'data': []
                    }
                
                students_data[student_id]['data'].append({
                    'time': timestamp_str,
                    'score': record['score'],
                    'timestamp': record['timestamp'].isoformat()
                })
                
                time_points.add(timestamp_str)
            
            # 排序时间点
            sorted_times = sorted(list(time_points))
            
            # 计算统计信息
            all_scores = [r['score'] for r in records]
            avg_score = sum(all_scores) / len(all_scores) if all_scores else 0
            
            result = {
                'status': 'success',
                'message': f'获取到 {len(records)} 条测试数据',
                'data': {
                    'students': students_data,
                    'timeline': sorted_times,
                    'total_records': len(records),
                    'student_count': len(students_data),
                    'avg_score': round(avg_score, 1),
                    'score_range': {
                        'min': min(all_scores) if all_scores else 0,
                        'max': max(all_scores) if all_scores else 0
                    }
                }
            }
            
            logger.info(f"✅ 测试图表数据获取成功: {len(students_data)}个学生, {len(records)}条记录")
            return result
            
        except Exception as e:
            logger.error(f"❌ 获取测试图表数据失败: {e}")
            return {
                'status': 'error',
                'message': f'获取测试数据失败: {str(e)}',
                'data': {}
            }