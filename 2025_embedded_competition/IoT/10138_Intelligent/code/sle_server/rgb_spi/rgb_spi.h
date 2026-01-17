#ifndef RGB_SPI_H
#define RGB_SPI_H



#include "pinctrl.h"
#include "soc_osal.h"
#include "spi.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"


#define SPI_SLAVE_NUM                           1       // 定义SPI从设备数量为1
#define SPI_FREQUENCY                           8       // 定义SPI通信频率为8MHz
#define SPI_CLK_POLARITY                        0       // 定义SPI时钟极性为0，即空闲时低电平
#define SPI_CLK_PHASE                           0       // 定义SPI时钟相位为0，即数据在时钟上升沿采样
#define SPI_FRAME_FORMAT                        0       // 定义SPI帧格式为标准格式
#define SPI_FRAME_FORMAT_STANDARD               0       // 定义标准SPI帧格式
#define SPI_FRAME_SIZE                          0x07    // 定义SPI帧大小为8位(0x07,8位；0x1f,32位)
#define SPI_TMOD                                0       // 定义SPI传输模式
#define SPI_WAIT_CYCLES                         0x10    // 定义SPI等待周期为0x10
#define SPI_MASTER_BUS_ID_0                     0           //SPI通道
#define SPI_MASTER_BUS_ID_1                     1           //SPI通道
#define SPI0_MASTER_DO0_PIN                     6          //SPI引脚

#define SPI1_MASTER_DO1_PIN                     1          //SPI引脚
#define SPI0_MASTER_DO0_PIN_MODE                6          //复用模式

#define SPI1_MASTER_DO1_PIN_MODE                3
#define NUM_LEDS                                30



// 流水灯模式枚举
typedef enum {
    FLOW_SINGLE,        // 单向流动
    //FLOW_BACK_FORTH,    // 来回流动
    FLOW_MULTI,         // 多灯同时流动
    FLOW_BREATHING,     // 呼吸灯效果
    FLOW_TRAIL,         // 拖尾效果（新增模式）[3,6](@ref)
    FLOW_SHUANGSHAN,    //双闪   
    FLOW_DANSHAN_L,     //左单闪 spi0
    FLOW_DANSHAN_R      //右单闪 spi1
} FlowMode;

extern uint8_t color_flag;
void app_spi_init_pin(void);
void app_spi_master_init_config(void);
void send_zero(void);
void send_all_leds(FlowMode mode);
void led_flow_effect( FlowMode mode, uint16_t speed, uint8_t num_lit, uint8_t direction);
void led_l(uint16_t  i,uint16_t speed );
void led_r(uint16_t  i,uint16_t speed );
void led_shuangshan(uint16_t  i,uint16_t speed );
void led_liushui(uint16_t  i,uint16_t speed );//i=30为循环一圈，取30的整数倍




#endif