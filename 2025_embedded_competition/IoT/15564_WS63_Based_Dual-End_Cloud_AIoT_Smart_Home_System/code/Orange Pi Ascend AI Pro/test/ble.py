# -*- coding: gbk -*-
import asyncio
import subprocess
from bleak import BleakClient, BleakScanner
import time

# 服务器的 MAC 地址
ADDRESS = "12:34:56:78:90:01"
# 服务的 UUID
SERVICE_UUID = "00002198-0000-1000-8000-00805f9b34fb"
# 特征的 UUID
CHARACTERISTIC_UUID = "0000cdef-0000-1000-8000-00805f9b34fb"
# 客户端描述的 UUID
CLIENT_DESCRIPTOR_UUID = "00002902-0000-1000-8000-00805f9b34fb"
# IP地址存储路径
IP_FILE_PATH = "/opt/opi_test/USBAudio/QT_IP.txt"

# 保存 BleakClient 实例
client_instance = None
# 连接状态标志
is_connected = False

# 最大WiFi连接尝试次数
MAX_WIFI_RETRIES = 3
# WiFi连接超时时间（秒）
WIFI_CONNECT_TIMEOUT = 15

# 写入IP地址到文件
def save_ip_to_file(ip_address):
    try:
        with open(IP_FILE_PATH, 'w') as file:
            file.write(ip_address)
        print(f"IP地址已保存到 {IP_FILE_PATH}")
    except Exception as e:
        print(f"保存IP地址失败: {e}")

# 扫描并连接WiFi，增加重试机制
def connect_to_wifi(ssid, password):
    for attempt in range(MAX_WIFI_RETRIES):
        print(f"尝试连接WiFi (尝试 {attempt+1}/{MAX_WIFI_RETRIES}): {ssid}")
        
        try:
            # 强制刷新WiFi列表
            subprocess.run(["nmcli", "device", "wifi", "rescan"], check=True)
            time.sleep(2)  # 等待扫描完成
            
            # 尝试连接WiFi
            result = subprocess.run(
                ["nmcli", "device", "wifi", "connect", ssid, "password", password],
                capture_output=True,
                text=True,
                timeout=WIFI_CONNECT_TIMEOUT
            )
            
            if result.returncode == 0:
                print(f"成功连接到WiFi: {ssid}")
                return True
            else:
                print(f"连接失败: {result.stderr}")
                if "SSID not found" in result.stderr:
                    print(f"未找到SSID: {ssid}，可能需要更多时间扫描")
                elif "already exists" in result.stderr:
                    print("连接配置已存在，尝试激活")
                    try:
                        subprocess.run(["nmcli", "connection", "up", ssid], check=True)
                        print(f"成功激活已有连接: {ssid}")
                        return True
                    except subprocess.CalledProcessError as e:
                        print(f"激活连接失败: {e}")
        
        except subprocess.TimeoutExpired:
            print("连接超时，正在重试...")
        except subprocess.CalledProcessError as e:
            print(f"执行nmcli命令时出错: {e}")
        
        # 重试前等待一段时间
        time.sleep(3)
    
    print(f"无法连接到WiFi: {ssid}，已达到最大尝试次数")
    return False

# 处理接收到的通知数据的回调函数
async def notification_handler(sender, data):
    try:
        decoded_data = data.decode('utf-8')
        print(f"Received data: {decoded_data}")
        if decoded_data.count(":") >= 2:
            parts = decoded_data.split(":")
            ssid = parts[0].strip()
            password = parts[1].strip()
            ws63_ip = parts[2].strip()  # 提取并存储IP地址
            print(f"Extracted SSID: {ssid}, Password: {password}, IP: {ws63_ip}")
            
            # 保存IP地址到文件
            save_ip_to_file(ws63_ip)
            
            # 执行命令行切换WiFi，使用增强的连接函数
            if connect_to_wifi(ssid, password):
                message = "香橙派!已经换网"
                if client_instance and client_instance.is_connected:
                    await client_instance.write_gatt_char(CHARACTERISTIC_UUID, message.encode('utf-8'))
                print(f"Sent message: {message}")
            else:
                error_msg = f"香橙派!无法连接到 {ssid}"
                if client_instance and client_instance.is_connected:
                    await client_instance.write_gatt_char(CHARACTERISTIC_UUID, error_msg.encode('utf-8'))
                print(f"发送错误消息: {error_msg}")

        else:
            print("没有两个冒号")
            
    except UnicodeDecodeError:
        print(f"Received data that could not be decoded as UTF-8: {data}")

# 扫描并连接设备
async def connect_to_device():
    global client_instance, is_connected
    print("Scanning for the target BLE device...")
    
    while True:
        devices = await BleakScanner.discover()
        target_device = next((d for d in devices if d.address == ADDRESS), None)
        
        if target_device:
            print(f"Target device found at {target_device.address}")
            try:
                client = BleakClient(target_device.address)
                await client.connect()
                if client.is_connected:
                    client_instance = client
                    is_connected = True
                    print("Successfully connected to the device")
                    return client
                else:
                    print("Connected but connection state is not valid")
            except Exception as e:
                print(f"Connection failed: {e}")
                await asyncio.sleep(2)
        else:
            print("Target device not found, scanning again...")
            await asyncio.sleep(5)

# 设备重连逻辑
async def handle_reconnection():
    global is_connected
    while True:
        if client_instance and not client_instance.is_connected:
            print("Device disconnected, attempting to reconnect...")
            is_connected = False
            client_instance = None
            await asyncio.sleep(2)  # 等待一段时间再尝试重连
        await asyncio.sleep(1)

# 主运行逻辑
async def run():
    global client_instance, is_connected
    
    # 启动重连监控任务
    reconnection_task = asyncio.create_task(handle_reconnection())
    
    while True:
        try:
            client = await connect_to_device()
            
            # 启用通知
            try:
                await client.start_notify(CHARACTERISTIC_UUID, notification_handler)
                print("Notifications enabled.")
                
                # 发送初始化消息
                init_message = "@"
                await client.write_gatt_char(CHARACTERISTIC_UUID, init_message.encode('utf-8'))
                print(f"已发送初始化消息: {init_message}")
                
                # 持续运行，直到连接断开
                while client.is_connected:
                    await asyncio.sleep(1)
                    
            except Exception as e:
                print(f"Notification handling error: {e}")
            finally:
                # 清理资源
                if client.is_connected:
                    await client.stop_notify(CHARACTERISTIC_UUID)
                print("Connection closed, preparing to reconnect...")
                
        except Exception as e:
            print(f"Main loop error: {e}")
            await asyncio.sleep(2)

if __name__ == "__main__":
    try:
        loop = asyncio.get_event_loop()
        loop.run_until_complete(run())
    except KeyboardInterrupt:
        print("Program terminated by user")