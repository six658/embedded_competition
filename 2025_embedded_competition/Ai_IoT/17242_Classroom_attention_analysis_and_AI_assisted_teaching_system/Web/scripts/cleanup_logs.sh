#!/bin/bash
# 日志清理脚本
# 定期清理和归档过期日志

# 设置基础路径
BASE_DIR="/root/TeachAs_Code"
LOG_DIR="$BASE_DIR/logs"
ARCHIVE_DIR="$LOG_DIR/archive"

# 创建归档目录
YEAR=$(date +%Y)
MONTH=$(date +%m)
mkdir -p "$ARCHIVE_DIR/$YEAR/$MONTH"

echo "$(date): 开始日志清理任务"

# 清理系统日志 (保留30天)
echo "清理30天前的系统日志..."
find "$LOG_DIR/system" -name "*.log" -mtime +30 -exec mv {} "$ARCHIVE_DIR/$YEAR/$MONTH/" \;

# 清理访问日志 (保留30天)
echo "清理30天前的访问日志..."
find "$LOG_DIR/access" -name "*.log" -mtime +30 -exec mv {} "$ARCHIVE_DIR/$YEAR/$MONTH/" \;

# 清理调试日志 (保留7天)
echo "清理7天前的调试日志..."
find "$LOG_DIR/debug" -name "*.log" -mtime +7 -exec mv {} "$ARCHIVE_DIR/$YEAR/$MONTH/" \;

# 清理错误日志 (保留90天)
echo "清理90天前的错误日志..."
find "$LOG_DIR/error" -name "*.log" -mtime +90 -exec mv {} "$ARCHIVE_DIR/$YEAR/$MONTH/" \;

# 压缩归档文件
echo "压缩归档文件..."
cd "$ARCHIVE_DIR/$YEAR/$MONTH"
if [ "$(ls -A .)" ]; then
    tar -czf "logs_$(date +%Y%m%d).tar.gz" *.log 2>/dev/null
    rm -f *.log
fi

# 删除1年前的归档文件
echo "删除1年前的归档文件..."
find "$ARCHIVE_DIR" -name "*.tar.gz" -mtime +365 -delete

# 清理空目录
find "$ARCHIVE_DIR" -type d -empty -delete

echo "$(date): 日志清理任务完成"

# 记录清理统计
echo "当前日志磁盘使用情况:"
du -sh "$LOG_DIR"/* 