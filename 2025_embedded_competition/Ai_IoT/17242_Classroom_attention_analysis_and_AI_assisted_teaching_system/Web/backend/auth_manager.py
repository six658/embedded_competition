import hashlib
import secrets
import mysql.connector
from typing import Optional, Dict
import logging

class AuthManager:
    def __init__(self, db_config):
        self.db_config = db_config
        self.logger = logging.getLogger(__name__)
        self.setup_auth_tables()
        
    def get_connection(self):
        """获取数据库连接"""
        return mysql.connector.connect(
            host=self.db_config.DB_HOST,
            port=self.db_config.DB_PORT,
            user=self.db_config.DB_USER,
            password=self.db_config.DB_PASSWORD,
            database=self.db_config.DB_NAME,
            charset='utf8mb4'
        )
        
    def setup_auth_tables(self):
        """创建认证相关表"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            # 用户表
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
                    status ENUM('active', 'inactive') DEFAULT 'active',
                    last_login TIMESTAMP NULL,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
                )
            """)
            
            # 座位表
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
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
                )
            """)
            
            # 困惑度记录表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS confusion_records (
                    id INT AUTO_INCREMENT PRIMARY KEY,
                    student_id VARCHAR(20) NOT NULL,
                    confusion_level INT NOT NULL CHECK (confusion_level BETWEEN 0 AND 100),
                    subject_topic VARCHAR(100),
                    recorded_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
                )
            """)
            
            connection.commit()
            self.logger.info("✅ 认证表创建成功")
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 创建认证表失败: {e}")
        finally:
            cursor.close()
            connection.close()
    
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
                   user_type: str, class_id: str = None) -> bool:
        """创建用户"""
        connection = self.get_connection()
        cursor = connection.cursor()
        
        try:
            password_hash, salt = self.hash_password(password)
            
            cursor.execute("""
                INSERT INTO users (user_id, username, password_hash, salt, user_type, class_id)
                VALUES (%s, %s, %s, %s, %s, %s)
            """, (user_id, username, password_hash, salt, user_type, class_id))
            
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
                SELECT user_id, username, password_hash, salt, user_type, class_id, status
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
            
    def get_classroom_layout(self, class_id: str) -> list:
        """获取教室座位布局"""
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
            
    def setup_classroom_seats(self, class_id: str = "CS2022", rows: int = 6, cols: int = 8):
        """初始化教室座位"""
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
            
            # 为20224001和20224002分配座位
            cursor.execute("""
                UPDATE classroom_seats 
                SET student_id = '20224001', is_online = TRUE, last_seen = CURRENT_TIMESTAMP
                WHERE seat_id = %s
            """, (f"{class_id}_02_03",))
            
            cursor.execute("""
                UPDATE classroom_seats 
                SET student_id = '20224002', is_online = TRUE, last_seen = CURRENT_TIMESTAMP
                WHERE seat_id = %s
            """, (f"{class_id}_02_04",))
            
            connection.commit()
            self.logger.info(f"✅ 教室 {class_id} 座位设置成功")
            
        except Exception as e:
            connection.rollback()
            self.logger.error(f"❌ 设置教室座位失败: {e}")
        finally:
            cursor.close()
            connection.close() 