#!/bin/bash
"""
LLM教学助手 - 虚拟环境设置脚本 (Python 3.12)
"""

# 颜色定义
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
RED='\033[0;31m'
NC='\033[0m'

echo -e "${BLUE}🚀 LLM教学助手 - 虚拟环境设置 (Python 3.12)${NC}"
echo "=================================="

# 切换到项目根目录
cd "$(dirname "$0")/.."

# 检查Python 3.12版本
PYTHON_VERSION=$(python3.12 --version 2>&1)
echo -e "${BLUE}📋 使用Python版本: ${PYTHON_VERSION}${NC}"

# 删除旧的虚拟环境（如果存在）
if [ -d "venv" ]; then
    echo -e "${YELLOW}🗑️ 删除旧的虚拟环境...${NC}"
    rm -rf venv
fi

# 创建新的虚拟环境
echo -e "${YELLOW}📦 创建Python 3.12虚拟环境...${NC}"
python3.12 -m venv venv
echo -e "${GREEN}✅ 虚拟环境创建成功${NC}"

# 激活虚拟环境
echo -e "${YELLOW}🔄 激活虚拟环境...${NC}"
source venv/bin/activate

# 升级pip
echo -e "${YELLOW}⬆️ 升级pip...${NC}"
pip install --upgrade pip

# 安装依赖
echo -e "${YELLOW}📥 安装项目依赖...${NC}"
pip install -r config/requirements.txt

echo ""
echo -e "${GREEN}🎉 Python 3.12虚拟环境设置完成！${NC}"
echo ""
echo -e "${BLUE}📋 使用说明:${NC}"
echo -e "  激活虚拟环境: ${YELLOW}source venv/bin/activate${NC}"
echo -e "  停用虚拟环境: ${YELLOW}deactivate${NC}"
echo -e "  启动服务: ${YELLOW}./scripts/start.sh${NC}"
echo -e "  停止服务: ${YELLOW}./scripts/stop.sh${NC}"
echo ""
echo -e "${BLUE}🌟 下一步:${NC}"
echo -e "  1. 运行 ${YELLOW}source venv/bin/activate${NC} 激活虚拟环境"
echo -e "  2. 运行 ${YELLOW}./scripts/start.sh${NC} 启动服务"
echo "" 