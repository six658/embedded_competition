智能小车项目文档

### 一、项目概述
本项目是一个智能小车系统，集成了多种功能，如电机驱动、串口通信、舵机控制、NFC识别、视觉处理、机械结构控制等，并且支持通过UDP进行数据传输，与华为云进行交互获取访问令牌，以实现远程控制和数据传输。

### 二、文件结构与功能说明

1. `smart_car_udp` 目录
`app.json`
这是微信小程序的配置文件，定义了小程序的页面路径、窗口样式、使用的组件以及站点地图位置。
- **页面路径**：包含了多个页面，如 `pages/home/home`、`pages/control/control` 等，分别对应不同的功能页面。
- **窗口样式**：设置了背景文本样式、导航栏背景颜色、标题文本和文本样式。
- **使用组件**：引入了 Vant Weapp 组件库中的多个组件，如按钮、通知栏、进度条等，方便进行界面开发。
`app.js`
核心文件，包含获取华为云访问令牌的方法 `getHuaweiCloudToken`。
- **令牌缓存机制**：优先从全局数据或本地缓存中获取令牌，如果令牌有效则直接返回。
- **令牌获取流程**：如果缓存中没有有效令牌，则通过发送 POST 请求到华为云的 IAM 服务 API 获取新令牌。若请求失败或响应中未包含令牌，则尝试使用 IoT 服务的认证 API。

2. `FS-Hi3861-Motor-Driver(Release)` 目录
 `Core/Src/usart.c`
该文件提供了 USART 实例的配置代码，包括 USART1 和 USART2 的初始化、Msp 初始化和反初始化函数。
- **初始化参数**：设置了波特率、字长、停止位、奇偶校验等参数。
- **DMA 配置**：为 USART1 配置了 DMA 接收通道，提高数据接收效率。
- **中断配置**：设置了 USART1 和 USART2 的中断优先级并使能中断。
`Core/Src/bsp_ina219.c`
包含 INA219 芯片的初始化函数 `INA219_Init`。
- **复位操作**：通过 I2C 总线向 INA219 芯片发送复位命令。
- **工作模式配置**：配置芯片的工作模式和校准寄存器。
`Core/Src/dma.c`
用于初始化 DMA 控制器，包括使能 DMA 时钟和配置 DMA 中断。
`Core/Src/cJSON.c`
提供了删除 cJSON 数组中指定项的函数 `cJSON_DeleteItemFromArray`。
`Core/Src/stm32g0xx_it.c`
包含 USART2 接收中断回调函数 `HAL_UART_AbortReceiveCpltCallback`，用于处理接收到的距离和巡线数据。

3. `舵机控制代码` 目录
`USER/stm32f10x_it.h`
定义了中断处理函数的头文件，包含了多个系统中断处理函数的声明。
`SYSTEM/usart/usart.c`
实现了 USART1 中断处理函数 `USART1_IRQHandler`，用于接收串口数据并进行处理。
`STM32F10x_FWLib/src/stm32f10x_spi.c`
定义了spi接口实现hi3861与机械臂的通信

4. `Ext_EC800m_Test` 目录
 `task/uart_recv_task.h`
声明了多个串口相关的任务函数，如 `uart2_recv_task`、`uart1_recv_task` 等。
`task/udp_send_task.c`
实现了 UDP 发送任务函数 `udp_send_task`，用于将小车的状态信息（如速度、电量、距离等）以 JSON 格式发送到指定的客户端。
`task/udp_recv_task.h`
声明了 UDP 接收任务函数 `udp_recv_task`。
`task/uart_recv_task.c`
实现了串口 1 接收任务函数 `uart1_recv_task`，用于接收串口数据并根据数据内容控制小车的运行状态，如前进、后退、左转、右转等。
`function/sys_config.h`
定义了小车的运行状态枚举类型，包括前进、后退、左转、右转、停止等状态。

## 三、使用说明
1. **微信小程序**：根据 `app.json` 配置页面和组件，使用 `app.js` 中的 `getHuaweiCloudToken` 方法获取华为云访问令牌。
2. **硬件控制**：通过 `FS-Hi3861-Motor-Driver(Release)` 目录下的代码进行电机驱动、串口通信等硬件控制。
3. **舵机控制**：使用 `舵机控制代码` 目录下的代码进行舵机控制和系统时钟配置。
4. **数据传输**：利用 `Ext_EC800m_Test` 目录下的代码进行串口数据接收和 UDP 数据发送。