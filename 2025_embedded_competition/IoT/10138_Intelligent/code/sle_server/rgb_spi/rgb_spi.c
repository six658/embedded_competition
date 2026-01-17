#include "rgb_spi.h"
uint8_t color_flag;

uint8_t Color_Array[NUM_LEDS][3] = {0};
/*
8 MHZ 发送一个位 125 ns
发送0码---高电平时间为220ns~380ns.低电平时间为580ns~1μs
发送1码---低电平时间为220ns~380ns.高电平时间为580ns~1μs

则发0码：1100 0000 即 0xC0 发1码：1111 1100 即 0xFC
*/


uint8_t zero_buffer[24] = {
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0,  //G 
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0,  //R 
    0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0  //B
};

    spi_xfer_data_t cyan_data_0 = {        
        .tx_buff = zero_buffer,             
        .tx_bytes = 24,    
    };


uint8_t red_arry[]={0x00,0xff,0x00};
uint8_t yellow_arry[]={0x00,0xff,0xff};


void app_spi_init_pin(void)
{
    uapi_pin_set_mode(SPI0_MASTER_DO0_PIN, SPI0_MASTER_DO0_PIN_MODE);     // 配置SPI输出引脚
    uapi_pin_set_mode(SPI1_MASTER_DO1_PIN, SPI1_MASTER_DO1_PIN_MODE);

}

void app_spi_master_init_config(void)
{
    spi_attr_t config = { 0 };              // 定义SPI属性结构体
    spi_extra_attr_t ext_config = { 0 };    // 定义SPI额外属性结构体

    config.is_slave = false;                // 设置为SPI主设备
    config.slave_num = SPI_SLAVE_NUM;       // 设置SPI从设备数量
    config.bus_clk = SPI_CLK_FREQ;          // 设置SPI总线时钟频率
    config.freq_mhz = SPI_FREQUENCY;        // 设置SPI通信频率
    config.clk_polarity = SPI_CLK_POLARITY; // 设置SPI时钟极性
    config.clk_phase = SPI_CLK_PHASE;       // 设置SPI时钟相位
    config.frame_format = SPI_FRAME_FORMAT; // 设置SPI帧格式
    config.spi_frame_format = HAL_SPI_FRAME_FORMAT_STANDARD; // 设置SPI帧格式为标准格式
    config.frame_size = SPI_FRAME_SIZE;     // 设置SPI帧大小
    config.tmod = SPI_TMOD;                 // 设置SPI传输模式
    config.sste = 0;                        // 设置SPI状态寄存器使能为0

    ext_config.qspi_param.wait_cycles = SPI_WAIT_CYCLES;// 设置SPI等待周期
    /*初始化SPI主设备*/
    uapi_spi_init(SPI_MASTER_BUS_ID_0, &config, &ext_config);
    uapi_spi_init(SPI_MASTER_BUS_ID_1, &config, &ext_config);   
 }


void send_zero(void)
{
    for(int i=0;i<NUM_LEDS;i++)
    {
       uapi_spi_master_write(SPI_MASTER_BUS_ID_0, &cyan_data_0, 0xFFFFFFFF);
       uapi_spi_master_write(SPI_MASTER_BUS_ID_1, &cyan_data_0, 0xFFFFFFFF);


    }
}

/**
 * @brief 流水灯效果封装函数
 * @param color 颜色数组(GRB格式)，传入NULL使用默认黄色
 * @param mode 流水灯模式，见FlowMode枚举
 * @param speed 流动速度(ms)，建议50-500ms
 * @param num_lit 同时点亮的LED数量(仅FLOW_MULTI模式有效)
 * @param direction 流动方向: 0=从左到右, 1=从右到左
 */

void led_flow_effect( FlowMode mode, uint16_t speed, uint8_t num_lit, uint8_t direction)
{
    static int position = 0;
    static int breath_val = 0;
    static int breath_dir = 1;
    
    
    // 清除所有LED
    memset(Color_Array, 0, sizeof(Color_Array));
    
    switch (mode) {
        case FLOW_SINGLE:   // 单向流动
        {
            //0为左-》右，通过position赋值给idx，然后把color数组赋值给color_array数组[idx]的位置，实现灯带的具体位置点亮哪种颜色的灯
            uint8_t color[3] = {0xFF, 0xFF, 0x00}; // 黄色(GRB)
            int idx = (direction == 0) ? position : (NUM_LEDS - 1 - position);
            memcpy(Color_Array[idx], color, 3);
            position = (position + 1) % NUM_LEDS;
            send_all_leds(FLOW_SINGLE);
            osal_mdelay(speed);
            break;
        }
        
        case FLOW_MULTI:   // 多灯同时流动[2,8](@ref)
        {
            uint8_t color[3] = {0xFF, 0xFF, 0x00}; // 黄色(GRB)
            num_lit = (num_lit < 1) ? 1 : (num_lit > 5) ? 5 : num_lit;
            
            for (int i = 0; i < num_lit; i++) {
                int idx = (direction == 0) ? 
                          (position + i) % NUM_LEDS : 
                          (NUM_LEDS - 1 - position - i + NUM_LEDS) % NUM_LEDS;
                memcpy(Color_Array[idx], color, 3);
            }
            position = (position + 1) % NUM_LEDS;
            send_all_leds(FLOW_MULTI);
            osal_mdelay(speed);
            break;
        }
        
        case FLOW_BREATHING:  // 呼吸灯效果[10](@ref)
        {
            uint8_t color[3] = {0xFF, 0xFF, 0x00}; // 黄色(GRB)
            for (int i = 0; i < NUM_LEDS; i++) {
                Color_Array[i][0] = (color[0] * breath_val) / 255;  // G
                Color_Array[i][1] = (color[1] * breath_val) / 255;  // R
                Color_Array[i][2] = (color[2] * breath_val) / 255;  // B
            }
            
            breath_val += breath_dir * 5;
            if (breath_val >= 255 || breath_val <= 0) {
                breath_dir *= -1;
            }
            break;
        }
        case FLOW_TRAIL:  // 累积拖尾效果：新灯亮起时旧灯不灭
        {
             uint8_t color[3] = {0x00, 0x00, 0x00}; // 黄色(GRB)
            if(color_flag) {
                            memcpy( color,red_arry,3);
                          }
            else     { 
                          memcpy( color,yellow_arry,3);
                     }
            // 清除非当前拖尾区的灯光（保留历史灯光）
            // memset(Color_Array, 0, sizeof(Color_Array)); // 注释掉全局清除

            // 动态计算拖尾长度 = 当前位置+1（实现累积效果）
            uint8_t dynamic_length = (position < NUM_LEDS) ? position + 1 : NUM_LEDS;
    
            // 计算拖尾起始位置（方向敏感）
            int start = (direction == 0) ? 0 : NUM_LEDS - dynamic_length;
    
            // 填充拖尾区域（连续亮灯段）
            for (int i = 0; i < dynamic_length; i++) {
              int idx = (direction == 0) ? i : (start + i);
              memcpy(Color_Array[idx], color, 3); // GRB写入
            }
             // 更新流动位置（到达末尾时重置）
            position = (position + 1) % (NUM_LEDS + 1); // +1使position可达到NUM_LEDS
                // 发送数据到所有LED
            send_all_leds(FLOW_TRAIL);
            osal_mdelay(speed);
           // send_zero();
            break;
        }
        case FLOW_SHUANGSHAN:
        {
            uint8_t color[3] = {0x00, 0xFF, 0x00}; // 红色(GRB)
            for(int i = 0; i < NUM_LEDS; i++) {
                    memcpy(Color_Array[i], color, 3);
                }
            send_all_leds(FLOW_SHUANGSHAN);
            osal_mdelay(speed);
            send_zero();
            osal_mdelay(speed);
            break;
        }
        case FLOW_DANSHAN_L:
        {
            uint8_t color[3] = {0xFF, 0xFF, 0x00}; // 黄色(GRB)
            memcpy(Color_Array, color, 3);
            for(int i = 0; i < NUM_LEDS; i++) {
                    memcpy(Color_Array[i], color, 3);
                }
            send_all_leds(FLOW_DANSHAN_L);
            osal_mdelay(speed);
            send_zero();
            osal_mdelay(speed);
            break;
        }
        case FLOW_DANSHAN_R:
        {
            uint8_t color[3] = {0xFF, 0xFF, 0x00}; // 黄色(GRB)
            memcpy(Color_Array, color, 3);
            for(int i = 0; i < NUM_LEDS; i++) {
                    memcpy(Color_Array[i], color, 3);
                }
            send_all_leds(FLOW_DANSHAN_R);
            osal_mdelay(speed);
            send_zero();
            osal_mdelay(speed);
            break;
        }

    }
    
    // 发送数据到所有LED
    //send_all_leds();
    
    // 延时控制速度
    //osal_mdelay(speed);
}

// 辅助函数：发送所有LED数据
void send_all_leds(FlowMode mode)//根据模式选择发送给哪个spi端口
{
    static uint8_t spi_buffer[NUM_LEDS * 24]; // 静态存储区分配 // 每个LED需要24字节(30 * 24=720)
    //cassert(mode < FLOW_DANSHAN_R + 1);        // 增加模式校验
    uint32_t pos = 0;
    
    // 将颜色数据转换为SPI数据格式
    for (int i = 0; i < NUM_LEDS; i++) {
        // 处理G分量
        for (int bit = 7; bit >= 0; bit--) {
            spi_buffer[pos++] = (Color_Array[i][0] & (1 << bit)) ? 0xFC : 0xC0;
        }
        // 处理R分量
        for (int bit = 7; bit >= 0; bit--) {
            spi_buffer[pos++] = (Color_Array[i][1] & (1 << bit)) ? 0xFC : 0xC0;
        }
        // 处理B分量
        for (int bit = 7; bit >= 0; bit--) {
            spi_buffer[pos++] = (Color_Array[i][2] & (1 << bit)) ? 0xFC : 0xC0;
        }
    }
    
    // 创建SPI传输结构
    spi_xfer_data_t xfer_data = {
        .tx_buff = spi_buffer,
        .tx_bytes = NUM_LEDS * 24
    };
    if(mode==FLOW_DANSHAN_L)
    {
        uapi_spi_master_write(SPI_MASTER_BUS_ID_0, &xfer_data, 0xFFFFFFFF);
    }
    else if(mode==FLOW_DANSHAN_R)
    {
        uapi_spi_master_write(SPI_MASTER_BUS_ID_1, &xfer_data, 0xFFFFFFFF);        
    }
    else 
    {
        // 发送数据
        uapi_spi_master_write(SPI_MASTER_BUS_ID_0, &xfer_data, 0xFFFFFFFF);
        uapi_spi_master_write(SPI_MASTER_BUS_ID_1, &xfer_data, 0xFFFFFFFF);
    }
}

void led_l(uint16_t  i,uint16_t speed )
{
    for(uint16_t j=0;j<i;j++)
    {
        led_flow_effect(FLOW_DANSHAN_L,speed,0,0);
    }
}
void led_r(uint16_t  i,uint16_t speed )
{
    for(uint16_t j=0;j<i;j++)
    {
        led_flow_effect(FLOW_DANSHAN_R,speed,0,0);
    }

}
void led_shuangshan(uint16_t  i,uint16_t speed )
{
    for(uint16_t j=0;j<i;j++)
    {
        led_flow_effect(FLOW_SHUANGSHAN,speed,0,0);
    }
    //send_zero();
}

void led_liushui(uint16_t  i,uint16_t speed )//i=30为循环一圈，取30的整数倍
{
    for(uint16_t j=0;j<i;j++)
    {
        led_flow_effect(FLOW_TRAIL,speed,0,0);
        if(j==30)
        {
            color_flag=1;
        }
    }
    send_zero();
    color_flag=0;
}