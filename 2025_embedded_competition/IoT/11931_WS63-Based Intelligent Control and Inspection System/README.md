# WS63-Based Intelligent Control and Inspection System 

## 1. 项目简介  
本项目基于 **WS63硬件平台**，开发了一套融合自动化控制、智能巡检与自主避障功能的全场景解决方案。系统依托边缘计算能力，结合物联网（IoT）、人工智能（AI）及机器视觉技术，实现以下核心功能：  
- **实时监控**：多传感器数据采集（电机编码器、电池电压、距离传感器等）。  
- **精准控制**：支持小车运动状态（前进、后退、转向、多档调速）及自动避障。  
- **智能巡检**：通过摄像头、红外传感器等模块，动态识别设备异常并生成巡检报告。  
- **云端协同**：支持数据同步与多终端监控，提升工业场景下的运维效率与安全性。  

**应用场景**：智能制造、电力变电站、石油管道巡检、仓储物流等。  

---

## **2. 代码结构**  
### **核心文件**  
| 文件名称               | 功能描述                                                                 |  
|------------------------|--------------------------------------------------------------------------|  
| `sle_remote_client.h`  | 定义小车状态枚举（`te_car_status_t`）及系统数据结构（`system_value_t`）。 |  
| `sle_remote_server.h`  | 服务器端任务配置（优先级、堆栈大小等）。                                   |  
| `voice_car.c`          | 主控逻辑：传感器数据采集（温湿度、电池电压）、外设初始化、多任务调度。     |  

### **关键代码说明**  
#### **(1) 小车状态控制 (`sle_remote_client.h`)**  
```c
typedef enum {
    CAR_STATUS_RUN = 0x01,  // Forward
    CAR_STATUS_BACK,        // Backward
    CAR_STATUS_LEFT,        // Turn left
    CAR_STATUS_RIGHT,       // Turn right
    CAR_STATUS_STOP,        // Stop
    CAR_STATUS_L_SPEED,     // Low speed
    CAR_STATUS_M_SPEED,     // Medium speed
    CAR_STATUS_H_SPEED,     // High speed
} te_car_status_t;
```

#### **(2) 系统实时数据 (`sle_remote_client.h`)**  
```c
typedef struct _system_value {
    te_car_status_t car_status;  // Current car state
    uint16_t L_enc;              // Left motor encoder value
    uint16_t R_enc;              // Right motor encoder value
    uint16_t battery_voltage;    // Battery voltage (mV)
    uint16_t distance;           // Distance sensor value
    uint8_t auto_abstacle_flag;  // Auto-obstacle avoidance flag
    uint8_t car_speed;           // Speed level
} system_value_t;
```

#### **(3) 主任务逻辑 (`voice_car.c`)**  
- **传感器数据采集**（温湿度、电池电压）：  
  ```c
  SHT20_ReadData(&temperature, &humidity);
  INA219_get_bus_voltage_mv(&systemValue.battery_voltage);
  ```
- **多任务调度**（OLED显示、串口通信）：  
  ```c
  Task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);  // Main task
  Task2_ID = osThreadNew((osThreadFunc_t)recv_task, NULL, &attr);  // UART data reception
  ```

---

## **3. 硬件依赖**  
- **WS63开发板**（主控平台）  
- **传感器模块**：  
  - 电机编码器（左右轮）  
  - 超声波/红外距离传感器  
  - 温湿度传感器（SHT20）  
  - 电池电压检测（INA219）  
- **外设**：OLED显示屏、蜂鸣器、GPIO控制模块  

---

## **4. 编译与运行**  
1. **环境配置**：  
   - 编译器：ARM GCC (e.g., `arm-none-eabi-gcc`)  
   - RTOS：CMSIS-RTOS2 (e.g., FreeRTOS)  
2. **编译命令**：  
   ```bash
   make clean && make all
   ```
3. **烧录与调试**：  
   - 通过JTAG/SWD接口烧录至WS63平台。  
   - 使用串口工具（如PuTTY）查看实时日志。  

---

## **5. 扩展功能**  
- **路径规划**：集成LiDAR数据，实现动态避障（需扩展`auto_abstacle_flag`逻辑）。  
- **云端对接**：通过MQTT协议上传数据至云平台（如华为云IoT）。  
- **可视化巡检报告**：结合OpenCV处理摄像头数据，生成异常检测报告。  
