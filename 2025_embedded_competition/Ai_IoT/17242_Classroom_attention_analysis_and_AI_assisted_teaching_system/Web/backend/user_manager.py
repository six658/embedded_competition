#!/usr/bin/env python3
"""
用户管理模块
处理学生和教师的认证、角色管理
"""

import hashlib
import json
import datetime
import secrets
from typing import Dict, List, Optional, Tuple
import mysql.connector
from db_helper import get_connection

class UserManager:
    """用户管理器"""
    
    def __init__(self):
        self.sessions = {}  # 简单的会话管理
    
    def init_user_tables(self):
        """初始化用户相关数据表"""
        connection = get_connection()
        if not connection:
            return False
        
        try:
            cursor = connection.cursor()
            
            # 用户表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS users (
                    user_id VARCHAR(20) PRIMARY KEY,
                    username VARCHAR(50) NOT NULL,
                    password_hash VARCHAR(255) NOT NULL,
                    role ENUM('student', 'teacher') NOT NULL,
                    real_name VARCHAR(50),
                    class_id VARCHAR(20),
                    seat_number INT,
                    email VARCHAR(100),
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    last_login TIMESTAMP NULL,
                    status ENUM('active', 'inactive') DEFAULT 'active',
                    INDEX idx_role (role),
                    INDEX idx_class (class_id)
                )
            """)
            
            # 会话表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS user_sessions (
                    session_id VARCHAR(128) PRIMARY KEY,
                    user_id VARCHAR(20) NOT NULL,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    expires_at TIMESTAMP NOT NULL,
                    ip_address VARCHAR(45),
                    user_agent TEXT,
                    FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE CASCADE,
                    INDEX idx_user_id (user_id),
                    INDEX idx_expires (expires_at)
                )
            """)
            
            # 座位布局表
            cursor.execute("""
                CREATE TABLE IF NOT EXISTS classroom_layout (
                    layout_id INT AUTO_INCREMENT PRIMARY KEY,
                    class_id VARCHAR(20) NOT NULL,
                    seat_number INT NOT NULL,
                    seat_row INT NOT NULL,
                    seat_col INT NOT NULL,
                    user_id VARCHAR(20) NULL,
                    is_active BOOLEAN DEFAULT TRUE,
                    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                    UNIQUE KEY unique_seat (class_id, seat_number),
                    FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE SET NULL,
                    INDEX idx_class_seat (class_id, seat_number)
                )
            """)
            
            connection.commit()
            return True
            
        except mysql.connector.Error as e:
            print(f"创建用户表失败: {e}")
            connection.rollback()
            return False
        finally:
            cursor.close()
            connection.close()
    
    def create_default_users(self):
        """创建默认用户"""
        # 创建教师账户
        self.create_user(
            user_id="teacher001",
            username="teacher",
            password="teacher123",
            role="teacher",
            real_name="王老师",
            class_id="CS2022"
        )
        
        # 创建学生账户
        self.create_user(
            user_id="20224001",
            username="zhangsan",
            password="student123",
            role="student",
            real_name="张三",
            class_id="CS2022",
            seat_number=1
        )
        
        self.create_user(
            user_id="20224002",
            username="lisi",
            password="student123",
            role="student",
            real_name="李四",
            class_id="CS2022",
            seat_number=2
        )
        
        # 创建座位布局（5x6座位）
        self.create_classroom_layout("CS2022", 5, 6)
    
    def create_user(self, user_id: str, username: str, password: str, role: str, 
                   real_name: str = None, class_id: str = None, seat_number: int = None) -> bool:
        """创建用户"""
        connection = get_connection()
        if not connection:
            return False
        
        try:
            cursor = connection.cursor()
            
            # 生成密码哈希
            password_hash = self._hash_password(password)
            
            cursor.execute("""
                INSERT INTO users (user_id, username, password_hash, role, real_name, class_id, seat_number)
                VALUES (%s, %s, %s, %s, %s, %s, %s)
                ON DUPLICATE KEY UPDATE
                password_hash = VALUES(password_hash),
                real_name = VALUES(real_name),
                class_id = VALUES(class_id),
                seat_number = VALUES(seat_number)
            """, (user_id, username, password_hash, role, real_name, class_id, seat_number))
            
            connection.commit()
            print(f"✅ 用户 {user_id} ({real_name}) 创建成功")
            return True
            
        except mysql.connector.Error as e:
            print(f"创建用户失败: {e}")
            connection.rollback()
            return False
        finally:
            cursor.close()
            connection.close()
    
    def create_classroom_layout(self, class_id: str, rows: int, cols: int) -> bool:
        """创建教室座位布局"""
        connection = get_connection()
        if not connection:
            return False
        
        try:
            cursor = connection.cursor()
            
            seat_number = 1
            for row in range(1, rows + 1):
                for col in range(1, cols + 1):
                    user_id = None
                    # 为现有学生分配座位
                    if seat_number == 1:
                        user_id = "20224001"
                    elif seat_number == 2:
                        user_id = "20224002"
                    
                    cursor.execute("""
                        INSERT INTO classroom_layout (class_id, seat_number, seat_row, seat_col, user_id)
                        VALUES (%s, %s, %s, %s, %s)
                        ON DUPLICATE KEY UPDATE
                        seat_row = VALUES(seat_row),
                        seat_col = VALUES(seat_col),
                        user_id = VALUES(user_id)
                    """, (class_id, seat_number, row, col, user_id))
                    
                    seat_number += 1
            
            connection.commit()
            print(f"✅ 教室布局创建成功: {class_id} ({rows}x{cols})")
            return True
            
        except mysql.connector.Error as e:
            print(f"创建教室布局失败: {e}")
            connection.rollback()
            return False
        finally:
            cursor.close()
            connection.close()
    
    def authenticate(self, username: str, password: str) -> Optional[Dict]:
        """用户认证"""
        connection = get_connection()
        if not connection:
            return None
        
        try:
            cursor = connection.cursor(dictionary=True)
            
            cursor.execute("""
                SELECT user_id, username, password_hash, role, real_name, class_id, seat_number
                FROM users 
                WHERE username = %s AND status = 'active'
            """, (username,))
            
            user = cursor.fetchone()
            if not user:
                return None
            
            # 验证密码
            if not self._verify_password(password, user['password_hash']):
                return None
            
            # 更新最后登录时间
            cursor.execute("""
                UPDATE users SET last_login = CURRENT_TIMESTAMP WHERE user_id = %s
            """, (user['user_id'],))
            connection.commit()
            
            # 移除密码哈希
            del user['password_hash']
            return user
            
        except mysql.connector.Error as e:
            print(f"用户认证失败: {e}")
            return None
        finally:
            cursor.close()
            connection.close()
    
    def create_session(self, user_id: str, ip_address: str = None, user_agent: str = None) -> str:
        """创建用户会话"""
        session_id = secrets.token_urlsafe(64)
        expires_at = datetime.datetime.now() + datetime.timedelta(hours=24)
        
        connection = get_connection()
        if connection:
            try:
                cursor = connection.cursor()
                cursor.execute("""
                    INSERT INTO user_sessions (session_id, user_id, expires_at, ip_address, user_agent)
                    VALUES (%s, %s, %s, %s, %s)
                """, (session_id, user_id, expires_at, ip_address, user_agent))
                connection.commit()
            except mysql.connector.Error as e:
                print(f"创建会话失败: {e}")
            finally:
                cursor.close()
                connection.close()
        
        # 同时保存在内存中
        self.sessions[session_id] = {
            'user_id': user_id,
            'expires_at': expires_at
        }
        
        return session_id
    
    def validate_session(self, session_id: str) -> Optional[str]:
        """验证会话"""
        # 先检查内存中的会话
        if session_id in self.sessions:
            session = self.sessions[session_id]
            if datetime.datetime.now() < session['expires_at']:
                return session['user_id']
            else:
                del self.sessions[session_id]
        
        # 检查数据库中的会话
        connection = get_connection()
        if not connection:
            return None
        
        try:
            cursor = connection.cursor()
            cursor.execute("""
                SELECT user_id FROM user_sessions 
                WHERE session_id = %s AND expires_at > NOW()
            """, (session_id,))
            
            result = cursor.fetchone()
            if result:
                return result[0]
            
        except mysql.connector.Error as e:
            print(f"验证会话失败: {e}")
        finally:
            cursor.close()
            connection.close()
        
        return None
    
    def get_user_info(self, user_id: str) -> Optional[Dict]:
        """获取用户信息"""
        connection = get_connection()
        if not connection:
            return None
        
        try:
            cursor = connection.cursor(dictionary=True)
            cursor.execute("""
                SELECT user_id, username, role, real_name, class_id, seat_number, last_login
                FROM users WHERE user_id = %s
            """, (user_id,))
            
            return cursor.fetchone()
            
        except mysql.connector.Error as e:
            print(f"获取用户信息失败: {e}")
            return None
        finally:
            cursor.close()
            connection.close()
    
    def get_classroom_layout(self, class_id: str) -> List[Dict]:
        """获取教室座位布局"""
        connection = get_connection()
        if not connection:
            return []
        
        try:
            cursor = connection.cursor(dictionary=True)
            cursor.execute("""
                SELECT cl.*, u.real_name, u.status as user_status
                FROM classroom_layout cl
                LEFT JOIN users u ON cl.user_id = u.user_id
                WHERE cl.class_id = %s AND cl.is_active = TRUE
                ORDER BY cl.seat_row, cl.seat_col
            """, (class_id,))
            
            return cursor.fetchall()
            
        except mysql.connector.Error as e:
            print(f"获取教室布局失败: {e}")
            return []
        finally:
            cursor.close()
            connection.close()
    
    def get_online_students(self, class_id: str) -> List[str]:
        """获取在线学生列表（基于最近的注意力数据）"""
        connection = get_connection()
        if not connection:
            return []
        
        try:
            cursor = connection.cursor()
            cursor.execute("""
                SELECT DISTINCT student_id 
                FROM attention_stats 
                WHERE timestamp > DATE_SUB(NOW(), INTERVAL 10 MINUTE)
                AND student_id IN (
                    SELECT user_id FROM users WHERE class_id = %s AND role = 'student'
                )
            """, (class_id,))
            
            return [row[0] for row in cursor.fetchall()]
            
        except mysql.connector.Error as e:
            print(f"获取在线学生失败: {e}")
            return []
        finally:
            cursor.close()
            connection.close()
    
    def _hash_password(self, password: str) -> str:
        """生成密码哈希"""
        # 使用简单的哈希（生产环境建议使用bcrypt）
        salt = secrets.token_hex(16)
        password_hash = hashlib.sha256((password + salt).encode()).hexdigest()
        return f"{salt}:{password_hash}"
    
    def _verify_password(self, password: str, stored_hash: str) -> bool:
        """验证密码"""
        try:
            salt, hash_value = stored_hash.split(':')
            password_hash = hashlib.sha256((password + salt).encode()).hexdigest()
            return password_hash == hash_value
        except:
            return False

# 全局用户管理器实例
user_manager = UserManager() 