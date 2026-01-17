#!/usr/bin/env python3
"""
调试启动脚本 - 捕获详细的错误信息
"""
import os
import sys
import traceback
import logging
from datetime import datetime

# 设置详细日志
logging.basicConfig(
    level=logging.DEBUG,
    format='%(asctime)s [%(levelname)s] %(name)s: %(message)s',
    handlers=[
        logging.FileHandler(f'logs/debug_start_{datetime.now().strftime("%Y%m%d_%H%M%S")}.log'),
        logging.StreamHandler(sys.stdout)
    ]
)

logger = logging.getLogger(__name__)

def main():
    """主启动函数"""
    logger.info("🎯 开始调试启动过程...")
    
    try:
        # 1. 检查工作目录
        current_dir = os.getcwd()
        logger.info(f"📍 当前工作目录: {current_dir}")
        
        # 2. 检查必要文件
        required_files = [
            'backend/attention_backend.py',
            'backend/config.py',
            'backend/attention_database.py'
        ]
        
        for file_path in required_files:
            if os.path.exists(file_path):
                logger.info(f"✅ 找到文件: {file_path}")
            else:
                logger.error(f"❌ 缺少文件: {file_path}")
                return
        
        # 3. 切换到backend目录
        os.chdir('backend')
        logger.info(f"📍 切换到目录: {os.getcwd()}")
        
        # 4. 导入模块
        logger.info("📦 导入模块...")
        sys.path.insert(0, '.')
        
        from attention_backend import main as backend_main
        logger.info("✅ 成功导入attention_backend模块")
        
        # 5. 启动后端服务
        logger.info("🚀 启动后端服务...")
        backend_main()
        
    except ImportError as e:
        logger.error(f"❌ 模块导入失败: {e}")
        traceback.print_exc()
    except Exception as e:
        logger.error(f"❌ 启动失败: {e}")
        traceback.print_exc()

if __name__ == "__main__":
    main() 