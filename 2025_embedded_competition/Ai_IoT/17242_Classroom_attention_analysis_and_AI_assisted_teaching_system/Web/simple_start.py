#!/usr/bin/env python3
"""
简化启动脚本
"""

import os
import sys
import logging
import datetime

# 切换到backend目录
backend_dir = '/root/TeachAs_Code/backend'
os.chdir(backend_dir)
sys.path.insert(0, backend_dir)

# 创建logs目录
logs_dir = '/root/TeachAs_Code/logs'
os.makedirs(logs_dir, exist_ok=True)

# 配置日志记录到文件
log_filename = datetime.datetime.now().strftime("attention_system_%Y%m%d_%H%M%S.log")
log_filepath = os.path.join(logs_dir, log_filename)

# 设置日志格式
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s [%(levelname)s] %(name)s: %(message)s',
    datefmt='%Y-%m-%d %H:%M:%S',
    handlers=[
        logging.FileHandler(log_filepath, encoding='utf-8'),  # 文件输出
        logging.StreamHandler()  # 控制台输出
    ]
)

logger = logging.getLogger(__name__)

print("🎓 启动课堂注意力分析系统...")
print(f"📍 工作目录: {os.getcwd()}")
print(f"📝 日志文件: {log_filepath}")

try:
    # 导入并运行
    from attention_backend import main
    logger.info("✅ 后端模块加载成功")
    print("✅ 后端模块加载成功")
    
    print("🌍 系统启动中...")
    print("🌐 访问地址:")
    print("  📊 注意力仪表板: http://124.71.189.122:8000/attention_dashboard.html")
    print("  📡 数据接收API: http://124.71.189.122:8000/api/attention")
    print("  ⚕️ 健康检查: http://124.71.189.122:8000/health")
    print("\n按 Ctrl+C 停止服务")
    print("=" * 50)
    
    # 启动服务
    main()
    
except KeyboardInterrupt:
    print("\n👋 系统已停止")
    logger.info("👋 系统已停止")
except Exception as e:
    print(f"❌ 启动失败: {e}")
    logger.error(f"❌ 启动失败: {e}")
    import traceback
    traceback.print_exc() 