import mysql.connector
from mysql.connector import pooling
import hashlib
import secrets
from datetime import datetime, timedelta
import json
from typing import Optional, Dict, List, Any
import logging

class EnhancedDatabaseManager:
    def __init__(self, config):
        self.config = config
        self.connection_pool = None
        self.setup_logging()
        self.create_connection_pool()
        
    def setup_logging(self):
        logging.basicConfig(level=logging.INFO)
        self.logger = logging.getLogger(__name__)
        
    def create_connection_pool(self):
        """创建数据库连接池"""
        try:
            pool_config = {
                'pool_name': 'enhanced_attention_pool',
                'pool_size': 10,
                'pool_reset_session': True,
                'host': self.config.DB_HOST,
                'port': self.config.DB_PORT,
                'user': self.config.DB_USER,
                'password': self.config.DB_PASSWORD,
                'database': self.config.DB_NAME,
                'charset': 'utf8mb4',
                'autocommit': True
            }
            self.connection_pool = pooling.MySQLConnectionPool(**pool_config)
            self.logger.info("✅ 数据库连接池创建成功")
        except Exception as e:
            self.logger.error(f"❌ 创建数据库连接池失败: {e}")
            raise
            
    def get_connection(self):
        """获取数据库连接"""
        return self.connection_pool.get_connection()
        
    def create_enhanced_tables(self):
        """创建增强版数据库表结构"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            # 1. 用户表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS users (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    user_id VARCHAR(20) NOT NULL UNIQUE,
                    username VARCHAR(50) NOT NULL,
                    password_hash VARCHAR(255) NOT NULL,
                    salt VARCHAR(32) NOT NULL,
                    user_type ENUM('student', 'teacher') NOT NULL,
                    class_id VARCHAR(20),
                    email VARCHAR(100),
                    phone VARCHAR(20),
                    avatar_url VARCHAR(255),
                    status ENUM('active', 'inactive', 'suspended') DEFAULT 'active',
                    last_login TIMESTAMP NULL,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
                )
            """)
            
            # 2. 课程表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS courses (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    course_id VARCHAR(20) NOT NULL UNIQUE,
                    course_name VARCHAR(100) NOT NULL,
                    teacher_id VARCHAR(20) NOT NULL,
                    class_id VARCHAR(20) NOT NULL,
                    description TEXT,
                    schedule_time VARCHAR(100),
                    status ENUM('active', 'completed', 'cancelled') DEFAULT 'active',
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                    FOREIGN KEY (teacher_id) REFERENCES users(user_id)
                )
            """)
            
            # 3. 座位表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS classroom_seats (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    seat_id VARCHAR(20) NOT NULL UNIQUE,
                    row_num INT NOT NULL,
                    col_num INT NOT NULL,
                    student_id VARCHAR(20),
                    class_id VARCHAR(20) NOT NULL,
                    is_online BOOLEAN DEFAULT FALSE,
                    last_seen TIMESTAMP NULL,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                    FOREIGN KEY (student_id) REFERENCES users(user_id)
                )
            """)
            
            # 4. 困惑度记录表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS confusion_records (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    student_id VARCHAR(20) NOT NULL,
                    course_id VARCHAR(20),
                    confusion_level INT NOT NULL CHECK (confusion_level BETWEEN 0 AND 100),
                    subject_topic VARCHAR(100),
                    difficulty_reason TEXT,
                    recorded_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    FOREIGN KEY (student_id) REFERENCES users(user_id),
                    FOREIGN KEY (course_id) REFERENCES courses(course_id)
                )
            """)
            
            # 5. 教学策略表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS teaching_strategies (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    strategy_id VARCHAR(50) NOT NULL UNIQUE,
                    course_id VARCHAR(20) NOT NULL,
                    trigger_condition JSON,
                    strategy_type ENUM('interaction', 'quiz', 'explanation', 'break', 'review') NOT NULL,
                    ai_suggestion TEXT NOT NULL,
                    implementation_status ENUM('pending', 'applied', 'ignored') DEFAULT 'pending',
                    effectiveness_score FLOAT,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    applied_at TIMESTAMP NULL,
                    FOREIGN KEY (course_id) REFERENCES courses(course_id)
                )
            """)
            
            # 6. 课堂会话表（扩展）
            cursor.execute("""
                ALTER TABLE class_sessions 
                ADD COLUMN IF NOT EXISTS course_id VARCHAR(20),
                ADD COLUMN IF NOT EXISTS teacher_id VARCHAR(20),
                ADD COLUMN IF NOT EXISTS avg_confusion FLOAT DEFAULT 0,
                ADD COLUMN IF NOT EXISTS strategy_count INT DEFAULT 0
            """)
            
            # 7. 学生统计表（扩展）
            if not self._table_exists(cursor, 'student_performance'):
                cursor.execute("""
                    CREATE TABLE student_performance (
                        id INT AUTO_INCREMENT PRIMARY KEY,
                        student_id VARCHAR(20) NOT NULL,
                        course_id VARCHAR(20) NOT NULL,
                        date DATE NOT NULL,
                        avg_attention FLOAT DEFAULT 0,
                        avg_confusion FLOAT DEFAULT 0,
                        participation_score FLOAT DEFAULT 0,
                        engagement_level ENUM('low', 'medium', 'high') DEFAULT 'medium',
                        improvement_suggestions TEXT,
                        created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                        UNIQUE KEY unique_student_course_date (student_id, course_id, date),
                        FOREIGN KEY (student_id) REFERENCES users(user_id),
                        FOREIGN KEY (course_id) REFERENCES courses(course_id)
                    )
                """)
            
            connection.commit()
            self.logger.info("✅ 增强版数据库表创建成功")
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 创建数据库表失败: {e}")
            raise
        finally:
            cursor.close()
            connection.close()
            
    def _table_exists(self, cursor, table_name):
        """检查表是否存在"""
        cursor.execute(f"SHOW TABLES LIKE '{table_name}'")
        return cursor.fetchone() is not None
        
    def hash_password(self, password: str, salt: str = None) -> tuple:
        """密码哈希处理"""
        if salt is None:
            salt = secrets.token_hex(16)
        password_hash = hashlib.pbkdf2_hmac('sha256', 
                                          password.encode('utf-8'), 
                                          salt.encode('utf-8'), 
                                          100000)
        return password_hash.hex(), salt
        
    def verify_password(self, password: str, password_hash: str, salt: str) -> bool:
        """验证密码"""
        hash_to_check, _ = self.hash_password(password, salt)
        return hash_to_check == password_hash
        
    def create_user(self, user_id: str, username: str, password: str, 
                   user_type: str, class_id: str = None, email: str = None) -> bool:
        """创建用户"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            password_hash, salt = self.hash_password(password)
            
            cursor.execute("""
                INSERT INTO users (user_id, username, password_hash, salt, user_type, class_id, email)
                VALUES (%s, %s, %s, %s, %s, %s, %s)
            """, (user_id, username, password_hash, salt, user_type, class_id, email))
            
            connection.commit()
            self.logger.info(f"✅ 用户 {user_id} 创建成功")
            return True
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 创建用户失败: {e}")
            return False
        finally:
            cursor.close()
            connection.close()
            
    def authenticate_user(self, user_id: str, password: str) -> Optional[Dict]:
        """用户认证"""
        connection = self.get_connection()
        cursor = connection.cursor(dictionary=True)
        
        try:
            cursor.execute("""
                SELECT user_id, username, password_hash, salt, user_type, class_id, email, status
                FROM users WHERE user_id = %s
            """, (user_id,))
            
            user = cursor.fetchone()
            if user and user['status'] == 'active':
                if self.verify_password(password, user['password_hash'], user['salt']):
                    # 更新最后登录时间
                    cursor.execute("""
                        UPDATE users SET last_login = CURRENT_TIMESTAMP WHERE user_id = %s
                    """, (user_id,))
                    connection.commit()
                    
                    # 移除敏感信息
                    del user['password_hash']
                    del user['salt']
                    return user
                    
            return None
            
        except Exception as e:
            self.logger.error(f"❌ 用户认证失败: {e}")
            return None
        finally:
            cursor.close()
            connection.close()
            
    def setup_classroom_seats(self, class_id: str, rows: int = 6, cols: int = 8) -> bool:
        """设置教室座位"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            # 清除现有座位
            cursor.execute("DELETE FROM classroom_seats WHERE class_id = %s", (class_id,))
            
            # 创建座位网格
            for row in range(1, rows + 1):
                for col in range(1, cols + 1):
                    seat_id = f"{class_id}_{row:02d}_{col:02d}"
                    cursor.execute("""
                        INSERT INTO classroom_seats (seat_id, row_num, col_num, class_id)
                        VALUES (%s, %s, %s, %s)
                    """, (seat_id, row, col, class_id))
            
            # 为现有学生分配座位
            cursor.execute("""
                SELECT user_id FROM users WHERE user_type = 'student' AND class_id = %s
            """, (class_id,))
            
            students = cursor.fetchall()
            for i, (student_id,) in enumerate(students):
                if i < rows * cols:
                    row = (i // cols) + 1
                    col = (i % cols) + 1
                    seat_id = f"{class_id}_{row:02d}_{col:02d}"
                    
                    cursor.execute("""
                        UPDATE classroom_seats 
                        SET student_id = %s, is_online = TRUE, last_seen = CURRENT_TIMESTAMP
                        WHERE seat_id = %s
                    """, (student_id, seat_id))
            
            connection.commit()
            self.logger.info(f"✅ 教室 {class_id} 座位设置成功")
            return True
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 设置教室座位失败: {e}")
            return False
        finally:
            cursor.close()
            connection.close()
            
    def get_classroom_layout(self, class_id: str) -> List[Dict]:
        """获取教室布局"""
        connection = self.get_connection()
        cursor = connection.cursor(dictionary=True)
        
        try:
            cursor.execute("""
                SELECT s.seat_id, s.row_num, s.col_num, s.student_id, s.is_online, s.last_seen,
                       u.username, 
                       COALESCE(st.avg_attention, 0) as current_attention
                FROM classroom_seats s
                LEFT JOIN users u ON s.student_id = u.user_id
                LEFT JOIN students st ON s.student_id = st.student_id
                WHERE s.class_id = %s
                ORDER BY s.row_num, s.col_num
            """, (class_id,))
            
            return cursor.fetchall()
            
        except Exception as e:
            self.logger.error(f"❌ 获取教室布局失败: {e}")
            return []
        finally:
            cursor.close()
            connection.close()
            
    def record_confusion(self, student_id: str, confusion_level: int, 
                        course_id: str = None, topic: str = None, reason: str = None) -> bool:
        """记录学生困惑度"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            cursor.execute("""
                INSERT INTO confusion_records (student_id, course_id, confusion_level, subject_topic, difficulty_reason)
                VALUES (%s, %s, %s, %s, %s)
            """, (student_id, course_id, confusion_level, topic, reason))
            
            connection.commit()
            return True
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 记录困惑度失败: {e}")
            return False
        finally:
            cursor.close()
            connection.close()
            
    def get_student_analytics(self, student_id: str, days: int = 7) -> Dict:
        """获取学生分析数据"""
        connection = self.get_connection()
        cursor = connection.cursor(dictionary=True)
        
        try:
            # 注意力趋势
            cursor.execute("""
                SELECT DATE(recorded_at) as date, AVG(attention_score) as avg_attention
                FROM attention_records_table 
                WHERE student_id = %s AND recorded_at >= DATE_SUB(NOW(), INTERVAL %s DAY)
                GROUP BY DATE(recorded_at)
                ORDER BY date
            """, (student_id, days))
            attention_trend = cursor.fetchall()
            
            # 困惑度趋势
            cursor.execute("""
                SELECT DATE(recorded_at) as date, AVG(confusion_level) as avg_confusion
                FROM confusion_records 
                WHERE student_id = %s AND recorded_at >= DATE_SUB(NOW(), INTERVAL %s DAY)
                GROUP BY DATE(recorded_at)
                ORDER BY date
            """, (student_id, days))
            confusion_trend = cursor.fetchall()
            
            # 整体统计
            cursor.execute("""
                SELECT avg_attention, total_records, last_update
                FROM students WHERE student_id = %s
            """, (student_id,))
            stats = cursor.fetchone()
            
            return {
                'attention_trend': attention_trend,
                'confusion_trend': confusion_trend,
                'overall_stats': stats or {}
            }
            
        except Exception as e:
            self.logger.error(f"❌ 获取学生分析数据失败: {e}")
            return {}
        finally:
            cursor.close()
            connection.close()
            
    def close_all_connections(self):
        """关闭所有数据库连接"""
        if self.connection_pool:
            self.connection_pool._remove_connections()
            self.logger.info("✅ 数据库连接池已关闭") 