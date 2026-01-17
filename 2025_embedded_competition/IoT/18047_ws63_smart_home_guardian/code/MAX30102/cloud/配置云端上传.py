#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
MAX30102 云端上传配置脚本
用于快速配置WiFi和MQTT参数
"""

import os
import re

def print_banner():
    """打印程序横幅"""
    print("=" * 60)
    print("    MAX30102 血氧传感器云端上传配置工具")
    print("=" * 60)
    print()

def get_wifi_config():
    """获取WiFi配置"""
    print("=== WiFi配置 ===")
    ssid = input("请输入WiFi名称 (SSID): ").strip()
    if not ssid:
        print("错误: WiFi名称不能为空")
        return None, None
    
    password = input("请输入WiFi密码: ").strip()
    if not password:
        print("错误: WiFi密码不能为空")
        return None, None
    
    return ssid, password

def get_mqtt_config():
    """获取MQTT配置"""
    print("\n=== MQTT服务器配置 ===")
    print("1. 使用默认华为云IoT平台")
    print("2. 自定义MQTT服务器")
    
    choice = input("请选择 (1/2): ").strip()
    
    if choice == "1":
        # 使用默认配置
        return {
            'server': 'tcp://a162297e00.iot-mqtts.cn-north-4.myhuaweicloud.com',
            'client_id': '63296b2daf8e4678a15fd833_147852369_0_0_2024092006',
            'username': '63296b2daf8e4678a15fd833_147852369',
            'password': 'b6943fd880102be86451993bce132239f49b6e1eb82f3898b1eb13965bdb4105'
        }
    elif choice == "2":
        # 自定义配置
        server = input("请输入MQTT服务器地址 (例如: tcp://broker.example.com:1883): ").strip()
        if not server:
            print("错误: 服务器地址不能为空")
            return None
        
        client_id = input("请输入客户端ID: ").strip()
        if not client_id:
            print("错误: 客户端ID不能为空")
            return None
        
        username = input("请输入用户名 (可选): ").strip()
        password = input("请输入密码 (可选): ").strip()
        
        return {
            'server': server,
            'client_id': client_id,
            'username': username,
            'password': password
        }
    else:
        print("错误: 无效选择")
        return None

def get_upload_config():
    """获取上传配置"""
    print("\n=== 数据上传配置 ===")
    
    try:
        interval = input("请输入数据上传间隔(秒, 默认5): ").strip()
        if not interval:
            interval = 5
        else:
            interval = int(interval)
            if interval < 1:
                print("错误: 上传间隔不能小于1秒")
                return None
    except ValueError:
        print("错误: 请输入有效的数字")
        return None
    
    return interval

def update_config_file(ssid, password, mqtt_config, upload_interval):
    """更新配置文件"""
    config_file = "max30102_cloud_config.h"
    
    if not os.path.exists(config_file):
        print(f"错误: 配置文件 {config_file} 不存在")
        return False
    
    try:
        # 读取原文件
        with open(config_file, 'r', encoding='utf-8') as f:
            content = f.read()
        
        # 更新WiFi配置
        content = re.sub(
            r'#define CONFIG_WIFI_SSID ".*"',
            f'#define CONFIG_WIFI_SSID "{ssid}"',
            content
        )
        content = re.sub(
            r'#define CONFIG_WIFI_PWD ".*"',
            f'#define CONFIG_WIFI_PWD "{password}"',
            content
        )
        
        # 更新MQTT配置
        content = re.sub(
            r'#define MQTT_SERVER_ADDRESS ".*"',
            f'#define MQTT_SERVER_ADDRESS "{mqtt_config["server"]}"',
            content
        )
        content = re.sub(
            r'#define MQTT_CLIENT_ID ".*"',
            f'#define MQTT_CLIENT_ID "{mqtt_config["client_id"]}"',
            content
        )
        content = re.sub(
            r'#define MQTT_USERNAME ".*"',
            f'#define MQTT_USERNAME "{mqtt_config["username"]}"',
            content
        )
        content = re.sub(
            r'#define MQTT_PASSWORD ".*"',
            f'#define MQTT_PASSWORD "{mqtt_config["password"]}"',
            content
        )
        
        # 更新上传间隔
        content = re.sub(
            r'#define UPLOAD_INTERVAL_MS \d+',
            f'#define UPLOAD_INTERVAL_MS {upload_interval * 1000}',
            content
        )
        
        # 写回文件
        with open(config_file, 'w', encoding='utf-8') as f:
            f.write(content)
        
        return True
        
    except Exception as e:
        print(f"更新配置文件失败: {e}")
        return False

def create_backup():
    """创建配置文件备份"""
    config_file = "max30102_cloud_config.h"
    backup_file = "max30102_cloud_config.h.backup"
    
    if os.path.exists(config_file):
        try:
            import shutil
            shutil.copy2(config_file, backup_file)
            print(f"已创建配置文件备份: {backup_file}")
            return True
        except Exception as e:
            print(f"创建备份失败: {e}")
            return False
    return True

def print_summary(ssid, mqtt_config, upload_interval):
    """打印配置摘要"""
    print("\n" + "=" * 60)
    print("配置摘要:")
    print("=" * 60)
    print(f"WiFi名称: {ssid}")
    print(f"MQTT服务器: {mqtt_config['server']}")
    print(f"客户端ID: {mqtt_config['client_id']}")
    print(f"用户名: {mqtt_config['username']}")
    print(f"数据上传间隔: {upload_interval}秒")
    print("=" * 60)

def main():
    """主函数"""
    print_banner()
    
    # 创建备份
    if not create_backup():
        print("警告: 无法创建配置文件备份")
    
    # 获取WiFi配置
    ssid, password = get_wifi_config()
    if not ssid or not password:
        return
    
    # 获取MQTT配置
    mqtt_config = get_mqtt_config()
    if not mqtt_config:
        return
    
    # 获取上传配置
    upload_interval = get_upload_config()
    if upload_interval is None:
        return
    
    # 显示配置摘要
    print_summary(ssid, mqtt_config, upload_interval)
    
    # 确认配置
    confirm = input("\n确认应用这些配置? (y/N): ").strip().lower()
    if confirm != 'y':
        print("配置已取消")
        return
    
    # 更新配置文件
    if update_config_file(ssid, password, mqtt_config, upload_interval):
        print("\n✅ 配置更新成功!")
        print("\n下一步:")
        print("1. 编译项目: python build_sample.py max30102")
        print("2. 烧录程序到开发板")
        print("3. 通过串口监控运行状态")
    else:
        print("\n❌ 配置更新失败!")
        print("请手动检查配置文件")

if __name__ == "__main__":
    main() 