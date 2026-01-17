#!/usr/bin/env python3
"""
数据库连接辅助函数
"""

import mysql.connector
from connection_pool import get_connection_pool

def get_connection():
    """获取数据库连接"""
    try:
        pool = get_connection_pool()
        return pool.get_connection()
    except Exception as e:
        print(f"获取数据库连接失败: {e}")
        # 使用直连作为备选
        try:
            return mysql.connector.connect(
                host='localhost',
                port=3306,
                user='root',
                password='123456',
                database='LLM_Teach_assist',
                charset='utf8mb4'
            )
        except Exception as direct_error:
            print(f"直连数据库也失败: {direct_error}")
            return None 