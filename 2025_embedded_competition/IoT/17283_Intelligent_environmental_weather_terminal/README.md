作品简介：
        基于Hi3861V100物联网平台的智能环境天气终端，是一款聚焦环境与天气信息实时交互的智能设备。该设备通过Wi-Fi模块实现联网功能，可实时获取室外天气预报信息及当前时间；内置温湿度传感器，同步监测室内环境参数，形成室内外环境数据对比。
        设备依托语音模块与显示模块，以语音播报和屏幕展示两种方式，直观呈现室内温湿度、室外天气状况（如晴雨、温度范围等）以及室内外环境差异，同时针对降雨、室内外温差大等特殊情况对用户进行建议。无需复杂操作，即可让用户快速掌握室内环境与天气核心信息，为日常起居、外出准备等场景提供实用参考，提升信息获取的便捷性。

代码介绍：
        Uart.c 和 Uart.h
        Uart.c实现了UART2与ASRPRO串口通信的核心功能，包括引脚配置、波特率设置以及指令解析逻辑；它通过hi_uart_read接收数据并识别特定指令，更新全局状态变量ResponseState。Uart.h则声明了关键全局变量uart_buff（指令缓冲区）和ResponseState（响应状态），并提供函数原型UartInitDevice（初始化）和UartProcess（数据处理）的接口定义。

        Weather.c 和 Weather.h
        Weather.c负责天气数据获取与解析，实现了Wi-Fi热点连接（含状态回调）、HTTP请求构建、心知天气API交互以及JSON数据解析，将实时天气和三日预报数据分别存储到OutdoorEnvironmentNow和OutdoorEnvironmentForecast结构体。Weather.h定义了这两个关键结构体（包含天气状态、温度等字段），声明了全局变量env/forecast和函数原型，为其他模块提供数据访问接口。

        Oled.c 和 Oled.h
        Oled.c实现了OLED显示屏的底层驱动，包括I²C接口配置、初始化命令序列、光标定位（OledSetPosition）、清屏填充（OledFillScreen）以及字符/字符串渲染函数（支持6×8和8×16两种字库）。Oled.h声明了这些函数的原型和Font枚举类型（FONT6x8/FONT8x16），定义了显示控制的标准接口。

        DS3231.c 和 DS3231.h
        DS3231.c提供了RTC时钟芯片的完整驱动，实现I²C接口配置、BCD/十进制时间转换、时间设置（ds3231_set_datetime）和读取（ds3231_read_time，输出"YYYY-MM-DD HH:MM:SS"格式）。DS3231.h声明了这些函数原型及辅助转换函数（bcd_to_dec/dec_to_bcd），并定义了芯片寄存器地址常量。

        Environment.c 和 Environment.h
        Environment.c专注于AHT20温湿度传感器驱动，包含校准流程（AHT20_Calibrate）、测量触发（AHT20_StartMeasure）、数据读取转换以及底层I²C读写操作。Environment.h简洁声明了这三个核心函数的原型，为上层提供获取温湿度数据的标准化接口。

        OledFonts.h
        独立提供OLED显示所需的两种点阵字库：F6x8数组存储6×8像素ASCII字符集，F8X16数组存储8×16像素扩展字符集，包含数字、字母及常用符号的显示数据。

        Project.c
        作为系统主程序，集成所有硬件模块：初始化OLED、传感器、蜂鸣器、Wi-Fi、UART和RTC；实现主任务循环，根据UART指令（ResponseState）切换7种功能模式（室内环境/天气/时间/出行报告/三日预报），处理环境超限报警，并格式化数据通过UART发送给语音模块。