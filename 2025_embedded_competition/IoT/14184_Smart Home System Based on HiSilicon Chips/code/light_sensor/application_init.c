include "light_sensor_sk9822_driver.h"  // 光线传感器控制SK9822灯带驱动

/**
 * @brief 应用程序初始化函数
 * 
 * 该函数作为系统启动后的核心初始化入口，负责：
 * 1. 初始化底层硬件驱动（GPIO、SPI、ADC等）
 * 2. 配置系统服务和通信接口
 * 3. 启动关键任务线程
 * 4. 初始化外设和传感器
 * 
 * 注意：该函数应在系统复位后尽早调用，且仅调用一次。
 */
void app_init(void) {
    // 1. 初始化系统时钟和基础外设
    system_clock_init();     // 配置系统时钟频率
    gpio_peripheral_init();  // 初始化GPIO外设
    
    // 2. 初始化通信接口
    spi_master_init();       // 初始化SPI主控制器（用于SK9822）
    uart_console_init();     // 初始化调试串口
    
    // 3. 初始化传感器和外设驱动
    adc_interface_init();    // 初始化ADC接口（光线传感器）
    sk9822_interface_init(); // 初始化SK9822灯带驱动
    
    // 4. 初始化应用层服务
    light_sensor_sk9822_init(); // 启动光线传感器自动调光服务
    
    // 5. 其他初始化代码...
    osal_printk("System initialized successfully!\n");
}