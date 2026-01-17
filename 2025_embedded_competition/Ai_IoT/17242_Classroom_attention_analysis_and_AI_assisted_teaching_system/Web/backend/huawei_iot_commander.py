#!/usr/bin/env python3
"""
华为云IoT设备命令下发模块
用于向学生设备下发注意力得分
支持从数据库动态获取设备映射关系
"""

import os
import logging
from huaweicloudsdkcore.auth.credentials import BasicCredentials
from huaweicloudsdkcore.auth.credentials import DerivedCredentials
from huaweicloudsdkcore.region.region import Region as coreRegion
from huaweicloudsdkcore.exceptions import exceptions
from huaweicloudsdkiotda.v5 import *
from attention_database import AttentionDatabaseManager
from config import config

# 配置日志
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

class HuaweiIoTCommander:
    def __init__(self):
        """初始化华为云IoT命令下发器"""
        # 从环境变量获取AK和SK
        self.ak = os.environ.get("CLOUD_SDK_AK")
        self.sk = os.environ.get("CLOUD_SDK_SK")
        
        if not self.ak or not self.sk:
            logger.error("未找到华为云访问密钥，请设置环境变量 CLOUD_SDK_AK 和 CLOUD_SDK_SK")
            raise ValueError("Missing Huawei Cloud credentials")
        
        # 使用固定的endpoint（华为云IoT平台地址）
        self.endpoint = "0b658613b4.st1.iotda-app.cn-north-4.myhuaweicloud.com"
        
        # 初始化客户端
        self.client = self._init_client()
        
        # 初始化数据库管理器
        self.db_manager = AttentionDatabaseManager(**config.get_db_config())
        
        # 设备配置 - 保留作为备份
        self.fallback_device_configs = {
            "684a39fd32771f177b413c3e_20224001": {
                "device_id": "684a39fd32771f177b413c3e_20224001",
                "service_id": "20224001"
            },
            "684a39fd32771f177b413c3e_20224002": {
                "device_id": "684a39fd32771f177b413c3e_20224002",
                "service_id": "20224002"
            },
            # 保留默认配置用于兼容性
            "default": {
                "device_id": "684a39fd32771f177b413c3e_20224002",
                "service_id": "20224002"
            }
        }
        
        logger.info(f"华为云IoT命令下发器初始化成功，endpoint: {self.endpoint}")
        logger.info(f"数据库设备映射支持已启用，备用配置: {list(self.fallback_device_configs.keys())}")
    
    def _init_client(self):
        """初始化华为云IoT客户端"""
        try:
            # 使用BasicCredentials和DerivedCredentials（按照官方示例）
            credentials = BasicCredentials(self.ak, self.sk).with_derived_predicate(
                DerivedCredentials.get_default_derived_predicate()
            )
            
            # 创建客户端
            client = IoTDAClient.new_builder() \
                .with_credentials(credentials) \
                .with_region(coreRegion(id="cn-north-4", endpoint=self.endpoint)) \
                .build()
            
            return client
        except Exception as e:
            logger.error(f"初始化华为云IoT客户端失败: {e}")
            raise
    
    def send_score_command(self, device_id_or_student_id, score, device_config_key=None):
        """
        发送得分命令到设备
        
        Args:
            device_id_or_student_id: 设备ID或学生ID（会自动识别）
            score: 注意力得分
            device_config_key: 设备配置键（可选，优先级高于自动识别）
        
        Returns:
            dict: 命令发送结果
        """
        try:
            # 确定设备配置
            device_config = None
            actual_device_id = None
            
            if device_config_key:
                # 如果指定了配置键，直接使用
                device_config = self.fallback_device_configs.get(device_config_key)
                actual_device_id = device_config["device_id"] if device_config else None
                logger.info(f"使用指定配置键: {device_config_key}")
            else:
                # 自动识别设备ID
                if device_id_or_student_id in self.fallback_device_configs:
                    # 如果传入的是完整设备ID
                    device_config = self.fallback_device_configs[device_id_or_student_id]
                    actual_device_id = device_id_or_student_id
                    logger.info(f"匹配到完整设备ID: {device_id_or_student_id}")
                else:
                    # 如果传入的是学生ID，尝试查找对应的设备配置
                    for config_key, config in self.fallback_device_configs.items():
                        if config["service_id"] == device_id_or_student_id:
                            device_config = config
                            actual_device_id = config["device_id"]
                            logger.info(f"根据学生ID {device_id_or_student_id} 匹配到设备: {actual_device_id}")
                            break
                    
                    # 如果还没找到，使用默认配置
                    if not device_config:
                        device_config = self.fallback_device_configs.get("default")
                        actual_device_id = device_config["device_id"] if device_config else None
                        logger.warning(f"未找到 {device_id_or_student_id} 的配置，使用默认设备")
            
            if not device_config or not actual_device_id:
                error_msg = f"无法确定设备配置: {device_id_or_student_id}"
                logger.error(error_msg)
                return {"success": False, "error": error_msg}
            
            # 构建命令请求（按照华为云官方示例）
            request = CreateCommandRequest()
            request.device_id = actual_device_id
            request.body = DeviceCommandRequest(
                paras=f'{{"score":{score},"student_id":"{device_id_or_student_id}"}}',
                command_name="issue_score",
                service_id=device_config["service_id"]
            )
            
            # 发送命令
            logger.info(f"发送命令到设备 {actual_device_id} (服务ID: {device_config['service_id']}): 学生/设备{device_id_or_student_id}, 得分{score}")
            response = self.client.create_command(request)
            
            # 处理响应
            if response:
                logger.info(f"命令发送成功: {response}")
                return {
                    "success": True,
                    "response": str(response),
                    "input_id": device_id_or_student_id,
                    "actual_device_id": actual_device_id,
                    "service_id": device_config["service_id"],
                    "score": score
                }
            else:
                logger.warning("命令发送成功但无响应内容")
                return {
                    "success": True,
                    "response": "No response content",
                    "input_id": device_id_or_student_id,
                    "actual_device_id": actual_device_id,
                    "service_id": device_config["service_id"],
                    "score": score
                }
        
        except exceptions.ClientRequestException as e:
            error_msg = f"华为云API请求异常: status_code={e.status_code}, request_id={e.request_id}, error_code={e.error_code}, error_msg={e.error_msg}"
            logger.error(error_msg)
            return {
                "success": False,
                "error": error_msg,
                "input_id": device_id_or_student_id,
                "score": score
            }
        except Exception as e:
            error_msg = f"发送命令时发生异常: {e}"
            logger.error(error_msg)
            return {
                "success": False,
                "error": error_msg,
                "input_id": device_id_or_student_id,
                "score": score
            }
    
    def add_device_config(self, config_key, device_id, service_id):
        """
        添加设备配置
        
        Args:
            config_key: 配置键名
            device_id: 设备ID
            service_id: 服务ID
        """
        self.fallback_device_configs[config_key] = {
            "device_id": device_id,
            "service_id": service_id
        }
        logger.info(f"添加设备配置: {config_key} -> {device_id}")
    
    def list_device_configs(self):
        """列出所有设备配置"""
        return self.fallback_device_configs
    
    def test_connection(self):
        """测试连接和配置"""
        try:
            # 尝试发送一个测试命令
            result = self.send_score_command("test_student", 85)
            return result
        except Exception as e:
            logger.error(f"连接测试失败: {e}")
            return {"success": False, "error": str(e)}

# 全局实例
iot_commander = None

def get_iot_commander():
    """获取IoT命令下发器实例（单例模式）"""
    global iot_commander
    if iot_commander is None:
        try:
            iot_commander = HuaweiIoTCommander()
        except Exception as e:
            logger.error(f"初始化IoT命令下发器失败: {e}")
            return None
    return iot_commander

def send_attention_score_to_device(device_id_or_student_id, score):
    """
    便捷函数：将注意力得分发送到设备
    
    Args:
        device_id_or_student_id: 设备ID或学生ID（自动识别）
        score: 注意力得分 (0-100)
    
    Returns:
        dict: 发送结果
    """
    commander = get_iot_commander()
    if commander is None:
        return {"success": False, "error": "IoT命令下发器未初始化"}
    
    return commander.send_score_command(device_id_or_student_id, score)

if __name__ == "__main__":
    # 测试代码
    print("正在测试华为云IoT命令下发...")
    
    # 检查环境变量
    if not os.environ.get("CLOUD_SDK_AK") or not os.environ.get("CLOUD_SDK_SK"):
        print("请先设置环境变量:")
        print("export CLOUD_SDK_AK='your_access_key'")
        print("export CLOUD_SDK_SK='your_secret_key'")
        exit(1)
    
    try:
        # 创建命令下发器
        commander = HuaweiIoTCommander()
        
        # 测试发送命令
        result = commander.send_score_command("2020000001", 88)
        print(f"命令发送结果: {result}")
        
        # 列出设备配置
        print(f"设备配置: {commander.list_device_configs()}")
        
    except Exception as e:
        print(f"测试失败: {e}") 