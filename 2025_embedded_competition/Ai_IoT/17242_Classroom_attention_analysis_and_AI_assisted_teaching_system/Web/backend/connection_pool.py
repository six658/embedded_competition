#!/usr/bin/env python3
"""
数据库连接池管理器
优化频繁连接/断开的性能问题
"""

import mysql.connector
from mysql.connector import pooling
import threading
import logging
from typing import Optional
import time

logger = logging.getLogger(__name__)

class DatabaseConnectionPool:
    """数据库连接池管理器"""
    
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls, *args, **kwargs):
        """单例模式"""
        if not cls._instance:
            with cls._lock:
                if not cls._instance:
                    cls._instance = super().__new__(cls)
        return cls._instance
    
    def __init__(self, host='localhost', port=3306, user='root', password='123456', database='LLM_Teach_assist'):
        if hasattr(self, '_initialized'):
            return
            
        self.host = host
        self.port = port
        self.user = user
        self.password = password
        self.database = database
        self.pool = None
        self._initialized = True
        
        self._create_pool()
    
    def _create_pool(self):
        """创建连接池"""
        try:
            pool_config = {
                'pool_name': 'attention_pool',
                'pool_size': 10,  # 连接池大小
                'pool_reset_session': True,
                'host': self.host,
                'port': self.port,
                'user': self.user,
                'password': self.password,
                'database': self.database,
                'charset': 'utf8mb4',
                'autocommit': True,
                'connect_timeout': 10,
                'use_pure': True
            }
            
            self.pool = pooling.MySQLConnectionPool(**pool_config)
            logger.info(f"✅ 数据库连接池创建成功 (池大小: {pool_config['pool_size']})")
            
        except Exception as e:
            logger.error(f"❌ 创建数据库连接池失败: {e}")
            self.pool = None
    
    def get_connection(self):
        """从连接池获取连接"""
        try:
            if self.pool is None:
                self._create_pool()
            
            if self.pool:
                connection = self.pool.get_connection()
                logger.debug("🔗 从连接池获取连接")
                return connection
            else:
                # 连接池创建失败，使用直连
                logger.warning("⚠️ 连接池不可用，使用直连")
                return mysql.connector.connect(
                    host=self.host,
                    port=self.port,
                    user=self.user,
                    password=self.password,
                    database=self.database,
                    charset='utf8mb4'
                )
                
        except Exception as e:
            logger.error(f"❌ 获取数据库连接失败: {e}")
            return None
    
    def return_connection(self, connection):
        """归还连接到连接池"""
        try:
            if connection and connection.is_connected():
                if self.pool:
                    connection.close()  # 连接池会自动管理
                    logger.debug("🔒 连接已归还到连接池")
                else:
                    connection.close()
                    logger.debug("🔒 直连连接已关闭")
        except Exception as e:
            logger.error(f"❌ 归还连接失败: {e}")
    
    def get_pool_status(self):
        """获取连接池状态"""
        if self.pool:
            try:
                return {
                    'pool_name': self.pool.pool_name,
                    'pool_size': self.pool.pool_size,
                    'connections_in_use': len([c for c in self.pool._cnx_queue._queue if not c]),
                    'available_connections': self.pool._cnx_queue.qsize()
                }
            except:
                return {'status': 'pool_exists_but_status_unavailable'}
        return {'status': 'no_pool'}

# 全局连接池实例
connection_pool = None

def get_connection_pool(**db_config):
    """获取全局连接池实例"""
    global connection_pool
    if connection_pool is None:
        connection_pool = DatabaseConnectionPool(**db_config)
    return connection_pool

def test_connection_pool():
    """测试连接池功能"""
    print("🧪 测试数据库连接池...")
    
    pool = get_connection_pool()
    
    # 测试获取连接
    conn1 = pool.get_connection()
    if conn1:
        print("✅ 连接1获取成功")
        cursor = conn1.cursor()
        cursor.execute("SELECT 1")
        result = cursor.fetchone()
        print(f"✅ 查询测试: {result}")
        cursor.close()
        pool.return_connection(conn1)
        print("✅ 连接1归还成功")
    
    # 测试连接池状态
    status = pool.get_pool_status()
    print(f"📊 连接池状态: {status}")
    
    # 测试多个连接
    connections = []
    for i in range(3):
        conn = pool.get_connection()
        if conn:
            connections.append(conn)
            print(f"✅ 连接{i+2}获取成功")
    
    # 归还所有连接
    for i, conn in enumerate(connections):
        pool.return_connection(conn)
        print(f"✅ 连接{i+2}归还成功")
    
    print("🎉 连接池测试完成！")

def get_connection():
    """获取数据库连接的便捷函数 - 兼容db_helper模块"""
    pool = get_connection_pool()
    return pool.get_connection()

if __name__ == "__main__":
    test_connection_pool() 