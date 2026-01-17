import serial
import time
import re
def setup_wifi_and_radar(port='com6', baudrate=115200):
    """设置WiFi并启动雷达"""
    print("=== WS63 WiFi + 雷达设置程序 ===")
    
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        print("✓ 串口连接成功")
        time.sleep(1)
        
        # 清空缓冲区
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # 1. 启动WiFi STA模式
        print("\n1. 启动WiFi STA模式...")
        ser.write(b'AT+STAMODE\r\n')  # 尝试启动STA模式
        time.sleep(1)
        response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
        print(f"响应: {response}")
        
        # 如果上面的命令不对，尝试其他命令
        if "ERROR" in response or not response:
            print("尝试其他WiFi命令...")
            
            # 尝试设置WiFi模式
            ser.write(b'AT+SYSIOSETCFG=wifi_mode,0\r\n')  # 0=STA, 1=AP, 2=STA+AP
            time.sleep(1)
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"设置WiFi模式: {response}")
            
            # 尝试启动WiFi
            ser.write(b'AT+STARTSTA\r\n')
            time.sleep(2)
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"启动STA: {response}")
        
        # 2. 或者尝试启动AP模式
        print("\n2. 尝试启动AP模式...")
        ser.write(b'AT+SOFTAP=WS63_RADAR,open,6\r\n')  # SSID=WS63_RADAR, 开放网络, 信道6
        time.sleep(2)
        response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
        print(f"AP模式响应: {response}")
        
        # 等待WiFi稳定
        print("\n等待WiFi稳定...")
        time.sleep(3)
        
        # 3. 再次尝试启动雷达
        print("\n3. 启动雷达...")
        ser.write(b'AT+RADARSETST=1\r\n')
        time.sleep(1)
        response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
        print(f"雷达启动响应: {response}")
        
        # 检查雷达状态
        ser.write(b'AT+RADARGETST\r\n')
        time.sleep(0.5)
        response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
        print(f"雷达状态: {response}")
        
        # 4. 设置雷达参数
        if "get_sts]: 1" in response:  # 如果雷达已启动
            print("\n4. 配置雷达参数...")
            
            # 设置调试输出
            ser.write(b'AT+RADARSETPARA=0,8,0,2,4,5000\r\n')
            time.sleep(0.5)
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"调试参数: {response}")
            
            # 设置算法参数（更灵敏）
            ser.write(b'AT+RADARALGPARA=20,15,15,8,15,20,4,70,0\r\n')
            time.sleep(0.5)
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"算法参数: {response}")
            
            # 设置快速退出
            ser.write(b'AT+RADARSETDLY=1\r\n')
            time.sleep(0.5)
            response = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
            print(f"退出延时: {response}")
        
        # 5. 监听数据
        print("\n5. 开始监听雷达数据...")
        print("-"*30)
        
        start_time = time.time()
        radar_count = 0
        
        while time.time() - start_time < 60:  # 监听60秒
            if ser.in_waiting:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                
                if line:
                    print(f"[{time.time()-start_time:5.2f}s] {line}")
                    
                    if "[RADAR_SAMPLE]" in line:
                        radar_count += 1
                        print(f"    *** 雷达数据 #{radar_count} ***")
                    elif "dbg_info:" in line:
                        print(f"    *** 调试信息 ***")
                        
            time.sleep(0.01)
        
        print("-"*30)
        print(f"\n检测到 {radar_count} 个雷达样本")
        
    except Exception as e:
        print(f"错误: {e}")
        import traceback
        traceback.print_exc()
    finally:
        if 'ser' in locals():
            ser.close()
            print("\n串口已关闭")


# 简化的连续监控版本
def monitor_with_wifi(port='com6', baudrate=115200):
    """带WiFi启动的监控程序"""
    print("=== WS63 雷达监控（自动启动WiFi）===")
    
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
        
        # 快速设置WiFi和雷达1
        print("正在设置...")
        
        # 尝试启动AP模式（更可靠）
        ser.write(b'AT+SOFTAP=RADAR_TEST,12345678,6\r\n')
        time.sleep(2)
        
        # 启动雷达
        ser.write(b'AT+RADARSETST=1\r\n')
        time.sleep(1)
        
        # 设置参数
        ser.write(b'AT+RADARSETPARA=0,8,0,2,4,5000\r\n')
        time.sleep(0.5)
        ser.write(b'AT+RADARALGPARA=20,15,15,8,15,20,4,70,0\r\n')
        time.sleep(0.5)
        
        print("设置完成，开始监控...")
        print("按 Ctrl+C 停止\n")
        
        # 持续监控
        radar_pattern = re.compile(r'\[RADAR_SAMPLE\]\s+lb:(\d+),\s+hb:(\d+),\s+hm:(\d+)')
        
        while True:
            if ser.in_waiting:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                
                if line:
                    timestamp = time.strftime('%H:%M:%S')
                    
                    # 解析雷达数据
                    radar_match = radar_pattern.search(line)
                    if radar_match:
                        lb = radar_match.group(1)
                        ub = radar_match.group(2)
                        hm = radar_match.group(3)
                        print(f"[{timestamp}] 雷达: 下界={lb}cm, 上界={ub}cm, 检测={hm}")
                    
                    # 解析调试信息
                    elif "dbg_info:" in line:
                        try:
                            values = line.split("dbg_info:")[1].strip().split(',')
                            if len(values) >= 6:
                                print(f"[{timestamp}] 调试: MO1噪声={values[3]}, MO2噪声={values[4]}, DP噪声={values[5]}")
                        except:
                            pass
                    
                    # 其他信息
                    elif "[RADAR_LOG]" in line or "[SYS INFO]" not in line:
                        print(f"[{timestamp}] {line}")
                        
            time.sleep(0.01)
            
    except KeyboardInterrupt:
        print("\n\n停止监控")
    except Exception as e:
        print(f"错误: {e}")
    finally:
        if 'ser' in locals():
            ser.close()
            print("串口已关闭")


if __name__ == "__main__":
    print("WS63 雷达启动工具")
    print("1. 完整设置和测试")
    print("2. 快速监控模式")
    
    choice = input("\n选择 (1/2): ")
    
    if choice == '1':
        setup_wifi_and_radar()
    else:
        monitor_with_wifi()