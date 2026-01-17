#!/usr/bin/env python3
"""
课堂注意力分析系统配置文件
支持云端部署配置
"""

import os
from typing import Dict, Any

class Config:
    """系统配置类"""
    
    def __init__(self):
        # 服务器配置 - 云端部署
        self.SERVER_HOST = os.getenv('SERVER_HOST', '0.0.0.0')  # 绑定所有网卡
        self.SERVER_PORT = int(os.getenv('SERVER_PORT', 8000))
        
        # 数据库配置
        self.DB_HOST = os.getenv('DB_HOST', 'localhost')
        self.DB_PORT = int(os.getenv('DB_PORT', 3306))
        self.DB_USER = os.getenv('DB_USER', 'root')
        self.DB_PASSWORD = os.getenv('DB_PASSWORD', '123456')
        self.DB_NAME = os.getenv('DB_NAME', 'LLM_Teach_assist')
        
        # 云端部署配置
        self.PUBLIC_HOST = os.getenv('PUBLIC_HOST', '124.71.189.122')  # 使用实际公网IP
        self.ENABLE_CORS = True  # 云端部署必须启用CORS
        self.LOG_LEVEL = os.getenv('LOG_LEVEL', 'INFO')
        
        # 安全配置
        self.ALLOWED_ORIGINS = os.getenv('ALLOWED_ORIGINS', '*').split(',')
        self.MAX_CONTENT_LENGTH = int(os.getenv('MAX_CONTENT_LENGTH', 1048576))  # 1MB
        
        # 性能配置
        self.ENABLE_GZIP = os.getenv('ENABLE_GZIP', 'True').lower() == 'true'
        self.CACHE_TIMEOUT = int(os.getenv('CACHE_TIMEOUT', 300))  # 5分钟
        
        # AI分析配置 - DEEPSEEK API
        # 获取有效API密钥的步骤：
        # 1. 访问 https://platform.deepseek.com 注册账户
        # 2. 在账户中心生成API密钥
        # 3. 将密钥设置为环境变量：export DEEPSEEK_API_KEY="your-real-key"
        # 4. 或直接在下面替换默认值
        self.DEEPSEEK_API_KEY = os.getenv('DEEPSEEK_API_KEY', 'sk-d5b73f0b245547608a682ec917be065c')
        self.DEEPSEEK_API_URL = os.getenv('DEEPSEEK_API_URL', 'https://api.deepseek.com/v1/chat/completions')
        self.DEEPSEEK_MODEL = os.getenv('DEEPSEEK_MODEL', 'deepseek-chat')
        self.ENABLE_AI_ANALYSIS = os.getenv('ENABLE_AI_ANALYSIS', 'True').lower() == 'true'
        
        # 备用方案：使用OpenRouter免费DEEPSEEK模型
        self.USE_OPENROUTER_FALLBACK = os.getenv('USE_OPENROUTER_FALLBACK', 'True').lower() == 'true'
        self.OPENROUTER_API_KEY = os.getenv('OPENROUTER_API_KEY', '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')
        self.OPENROUTER_API_URL = os.getenv('OPENROUTER_API_URL', 'https://openrouter.ai/api/v1/chat/completions')
        
    def get_db_config(self) -> Dict[str, Any]:
        """获取数据库配置"""
        return {
            'host': self.DB_HOST,
            'port': self.DB_PORT,
            'user': self.DB_USER,
            'password': self.DB_PASSWORD,
            'database': self.DB_NAME
        }
    
    def get_public_urls(self) -> Dict[str, str]:
        """获取公网访问地址"""
        base_url = f"http://{self.PUBLIC_HOST}:{self.SERVER_PORT}"
        return {
            'base_url': base_url,
            'dashboard': f"{base_url}/attention_dashboard.html",
            'api_attention': f"{base_url}/api/attention",
            'api_iot': f"{base_url}/api/iot",
            'health': f"{base_url}/health"
        }
    
    def print_config(self):
        """打印配置信息"""
        print("📋 系统配置:")
        print(f"  🌐 服务器绑定: {self.SERVER_HOST}:{self.SERVER_PORT}")
        print(f"  🌍 公网地址: {self.PUBLIC_HOST}:{self.SERVER_PORT}")
        print(f"  🗄️ 数据库: {self.DB_HOST}:{self.DB_PORT}/{self.DB_NAME}")
        print(f"  📝 日志级别: {self.LOG_LEVEL}")
        print(f"  🔓 CORS: {'启用' if self.ENABLE_CORS else '禁用'}")
        
        # 打印公网访问地址
        urls = self.get_public_urls()
        print("\n🌍 公网访问地址:")
        print(f"  📊 注意力仪表板: {urls['dashboard']}")
        print(f"  📡 数据接收API: {urls['api_attention']}")
        print(f"  ⚕️ 健康检查: {urls['health']}")
    
    def is_cloud_deployment(self) -> bool:
        """判断是否为云端部署"""
        return self.PUBLIC_HOST != 'localhost' and self.PUBLIC_HOST != '127.0.0.1'

# 全局配置实例
config = Config() 