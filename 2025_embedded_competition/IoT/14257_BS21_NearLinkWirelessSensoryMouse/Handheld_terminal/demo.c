#include "demo.h"
#include "spi.h"
#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "gpio.h"
#include "app_init.h"
#include "icm42688.h"
#include "sle_server.h"
#include "math.h"

#define TASKS_TEST_TASK_STACK_SIZE    0x1000
#define TASKS_TEST_TASK_PRIO            osPriorityHigh             ///< Priority: high
#define TASKS_MAIN_DURATION_MS        3

#define ADC_TASK_STACK_SIZE               0x1000
#define ADC_TASK_PRIO                    osPriorityBelowNormal
#define TASKS_ADC_DURATION_MS        50

//static osMessageQueueId_t adcQueueHandle; // 消息队列句柄
static osThreadId_t mainThreadHandle; //主线程句柄
static osThreadId_t adcThreadHandle; //ADC线程句柄

icm42688_st icm42688_data = {0,0,0,0,0,0,0};//IMU数据结构体 
int adc_BATTERY_value = 0;//电池电压采集值
int adc_PRESS_value = 0;//触摸传感器采集值
int adc_ENABLE_value = 0;//使能传感器采集值
usb_hid_mouse_report_t sle_mouse_report_msg;//SLE鼠标报告

uint8_t mouse_runState = 1; // 鼠标运行状态  0:静息状态 1:活动状态
static void mouse_runstate_observer(void)//鼠标运行状态观测器
{
    static uint32_t sleep_time_cnt = 0; // 静息状态计数器

    if(abs(icm42688_data.gyro_x)<2000 && abs(icm42688_data.gyro_y)<2000 && abs(icm42688_data.gyro_z)<2000)
    {
        sleep_time_cnt += TASKS_MAIN_DURATION_MS; // 累加静息状态计数器
        if(sleep_time_cnt >= 10000 && mouse_runState) // 10秒未活动
        {
            mouse_runState = 0; // 设置为静息状态
        }
    }
    else 
    {
        sleep_time_cnt = 0; // 重置静息状态计数器
        mouse_runState = 1; // 设置为活动状态
    }
}


static void led_init(void)
{
    uapi_pin_init();
    pin_t led_pin[] = {S_MGPIO14, S_MGPIO15, S_MGPIO16, S_MGPIO17, S_MGPIO18,S_MGPIO31};

    for (uint8_t i = 0; i < sizeof(led_pin) / sizeof(pin_t); i++) {
        uapi_pin_set_mode(led_pin[i], HAL_PIO_FUNC_GPIO);
        uapi_gpio_set_dir(led_pin[i], GPIO_DIRECTION_OUTPUT);
        uapi_gpio_set_val(led_pin[i], 0); // 初始化LED为低电平);
        osDelay(100); // 延时100ms 设置开机动画
    }
}

static void led_control(uint8_t led_status)
{
    pin_t led_pin[] = {S_MGPIO18, S_MGPIO17, S_MGPIO16, S_MGPIO15, S_MGPIO14};

    for (uint8_t i = 0; i < sizeof(led_pin) / sizeof(pin_t); i++) {
        uapi_gpio_set_val(led_pin[i], !(led_status>>i & 0x01));
    }
}

static void adc_set_io(uint8_t channel)
{
    uapi_pin_init();
    pin_t adc_pin[] = {S_MGPIO2, S_MGPIO3, S_MGPIO4, S_MGPIO5, S_MGPIO28, S_MGPIO29, S_MGPIO30, S_MGPIO31};

    uapi_pin_set_mode(adc_pin[channel], PIN_MODE_0);
    uapi_gpio_set_dir(adc_pin[channel], GPIO_DIRECTION_INPUT);
    uapi_pin_set_pull(adc_pin[channel], PIN_PULL_NONE);

}



static void app_spi_init_pin(void)
{
    uapi_pin_init();
    uapi_pin_set_mode(1, HAL_PIO_SPI1_RXD);
    uapi_pin_set_mode(0, HAL_PIO_SPI1_TXD);
    uapi_pin_set_mode(2, HAL_PIO_SPI1_CLK);
    uapi_pin_set_mode(3, HAL_PIO_SPI1_CS0);     
}

static void app_spi_master_init_config(void)
{
    spi_attr_t config = { 0 };
    spi_extra_attr_t ext_config = { 0 };

    config.is_slave = false;
    config.slave_num = 1;
    config.bus_clk = SPI_CLK_FREQ;
    config.freq_mhz = 5;
    config.clk_polarity = 0;
    config.clk_phase = 0;
    config.frame_format = 0;
    config.spi_frame_format = HAL_SPI_FRAME_FORMAT_STANDARD;
    config.frame_size = 0x07;
    config.tmod = 0;
    config.sste = 0;

    //ext_config.qspi_param.wait_cycles = SPI_WAIT_CYCLES;
    uapi_spi_init(1, &config, &ext_config);
}

static void get_mouse_data(usb_hid_mouse_report_t* mouse_msg,uint8_t attitude_status)
{
    unused(attitude_status); // 忽略翻转状态参数
    static int click_ignore_count = 0; // 点击忽略计数器
    static int16_t last_acc_z = 0; // 上次加速度计Z轴值
    static int16_t last_atitude_acc_z=0, last_atitude_acc_y=0; // 上次翻转状态下的加速度计Z轴和Y轴值
    static int wheel_count = 0;
    int x_rate = 0, y_rate = 0;
    float wheel_pos = 0;

    /*IMU数据转化为鼠标传感器数据*/
    if(adc_ENABLE_value > 1000)//用户握住感应区
    {
        x_rate = icm42688_data.gyro_z;  // X轴速率
        y_rate = icm42688_data.gyro_y;  // Y轴速率
        wheel_pos = atan2f((float)icm42688_data.acc_y*0.01f+0.99f*last_atitude_acc_y,(float)icm42688_data.acc_z*0.01f+0.99f*last_atitude_acc_z);  // 滚轮位置 
    }
    else
    {
        x_rate =0;  // X轴速率
        y_rate =0;  // Y轴速率
        wheel_pos = 0; // 滚轮位置
    }
    last_atitude_acc_z = icm42688_data.acc_z; // 更新上次翻转状态下的加速度计Z轴值
    last_atitude_acc_y = icm42688_data.acc_y; // 更新上次翻转状态下的加速度计Y轴值
    // switch(attitude_status)
    // {
    //     case 0: // 正常朝上
    //     x_rate = (int)((float)icm42688_data.gyro_z * 0.8f);  // X轴速率
    //     y_rate = (int)((float)icm42688_data.gyro_y * 0.8f);  // Y轴速率
    //     wheel_pos = atan2f((float)icm42688_data.acc_y,(float)icm42688_data.acc_z);  // 滚轮位置    
    //         break;
    //     case 1: // 左翻转
    //     x_rate = (int)((float)icm42688_data.gyro_y * 0.8f);  // X轴速率
    //     y_rate = (int)((float)icm42688_data.gyro_z * -0.8f);  // Y轴速率
    //     wheel_pos = atan2f(-(float)icm42688_data.acc_z,(float)icm42688_data.acc_y);  // 滚轮位置
    //         break;
    //     case 2: // 右翻转
    //     x_rate = (int)((float)icm42688_data.gyro_y * -0.8f);  // X轴速率
    //     y_rate = (int)((float)icm42688_data.gyro_z * 0.8f);  // Y轴速率
    //     wheel_pos = atan2f((float)icm42688_data.acc_z,-(float)icm42688_data.acc_y);  // 滚轮位置
    //         break;
    //     case 3: // 倒置
    //     x_rate = (int)((float)icm42688_data.gyro_z * -0.8f);  // X轴速率
    //     y_rate = (int)((float)icm42688_data.gyro_y * -0.8f);  // Y轴速率
    //     wheel_pos = atan2f(-(float)icm42688_data.acc_y,-(float)icm42688_data.acc_z);  // 滚轮位置   
    //     break;
    //     default:
          
    //         break;
    // }
 

    mouse_msg->kind = 0x2;  // 固定报告ID

    /***点击抖动滤波处理***/
    if(abs(last_acc_z - icm42688_data.acc_z) >= 400)//加速度突变
    {
        click_ignore_count = 200;  // 启动点击忽略计数器
    }
    if(click_ignore_count > 0)
    {
        click_ignore_count-=TASKS_MAIN_DURATION_MS;  // 点击忽略计数器递减
        mouse_msg->x = 0;  // X轴位移锁死
        mouse_msg->y = 0;  // Y轴位移锁死
    }
    else
    {
        mouse_msg->x = -(int8_t)(x_rate/256);  // X轴位移
        mouse_msg->y = -(int8_t)(y_rate/256);  // Y轴位移
    }
    last_acc_z = icm42688_data.acc_z; // 更新上次加速度计Z轴值

    //osal_printk("%d,%d,%d,%d,%d,%d\n",x_rate,mouse_msg->x,y_rate,mouse_msg->y,(int)(wheel_pos * 1000),attitude_status);
    
    /*滚轮实现*/
    if(wheel_pos> 0.45f && wheel_pos< 0.6f && wheel_count<=0) //向前滚动
    {
        mouse_msg->wheel = 1;
        wheel_count = 200; // 滚轮滚动时，设置计数器
    }
    else if(wheel_pos> 0.6f && wheel_pos< 1.0f && wheel_count<=0) //向前滚动
    {
        mouse_msg->wheel = 3;
        wheel_count = 50; // 滚轮滚动时，设置计数器
    }
    else if(wheel_pos < -0.45f && wheel_pos > -0.6f && wheel_count<=0) //向后滚动
    {
        mouse_msg->wheel = -1;
        wheel_count = 200;// 滚轮滚动时，设置计数器
    }
    else if(wheel_pos < -0.6f && wheel_pos > -1.0f && wheel_count<=0) //向后滚动
    {
        mouse_msg->wheel = -3;
        wheel_count = 50;// 滚轮滚动时，设置计数器
    }
    else if(wheel_count>0)
    {
        wheel_count-= TASKS_MAIN_DURATION_MS; // 滚轮计数器递减
        mouse_msg->wheel = 0;
    }
    else
    {
        wheel_count = 0;
        mouse_msg->wheel = 0;  // 滚轮不动
    }


    /*按键实现*/
    //osal_printk("%d\n", adc_PRESS_value);
    static int press_ignore_count = 0; // 按键忽略计数器
    

    if(adc_PRESS_value > 40000) //重按
    {
        if(mouse_msg->key.b.right_key == 0) mouse_msg->key.b.right_key = 1;  // 右键按下
    } 
    else if (adc_PRESS_value > 1000) //轻按
    {
       if(mouse_msg->key.b.left_key == 0) 
       {
        mouse_msg->key.b.left_key = 1;  // 左键按下
        press_ignore_count = 100; // 重置按键忽略计数器
       }
    }
    press_ignore_count -=TASKS_MAIN_DURATION_MS; // 累加按键忽略计数器
    if(adc_PRESS_value < 500 &&  mouse_msg->key.b.left_key && press_ignore_count<=0) //松开
    {
        mouse_msg->key.b.left_key = 0;  // 左键松开
        press_ignore_count = 0; // 重置按键忽略计数器
    }
    if(adc_PRESS_value < 20000 &&  mouse_msg->key.b.right_key) //松开
    {
        mouse_msg->key.b.right_key = 0;  // 右键松开

    }
}

static void sle_mouse_data_send(uint8_t *data_buff,uint16_t data_len)
{
    if (sle_uart_client_is_connected()) {
        //uapi_gpio_set_val(31, GPIO_LEVEL_HIGH);//SLE连接成功后点亮LED灯
        if(mouse_runState == 0) //静息状态
        {
            sle_tx_data_valid = 0;
            sle_tx_data_len = 0;
            return; //不发送数据
        }
        else
        {
            sle_tx_buff[0] = 0xA5; // 帧头
            memcpy_s(&sle_tx_buff[1], 31, data_buff, data_len); // 
            sle_tx_buff[data_len+1] = 0x5A; // 帧尾
            //osal_printk("%d,%d,%d,%d,%d\n",sle_tx_buff[2],(int8_t)sle_tx_buff[3],(int8_t)sle_tx_buff[4],(int8_t)sle_tx_buff[5],sle_tx_buff[data_len+1]);
            sle_tx_data_valid = 1;
            sle_tx_data_len = data_len+2;
        }


    } else {
        //osal_printk("Client not connected!\r\n");
        //uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//SLE连接失败后关闭LED灯
    }
}
const float BAT_CAPACITY_TO_uVolt[5] = {3200000.0f, 3500000.0f, 3700000.0f, 3820000.0f, 3980000.0f};
/*LED灯显示电池电量*/
static void led_bat_volt_display(int adc_value)
{
    static int func_execution_cnt = 0; // 函数执行计数器
    if(mouse_runState == 0)
    {
        led_control(0x00); //关闭LED灯
        func_execution_cnt = 5000; //设置函数执行计数器为5秒
        //osal_printk("Sleep mode\n");
        return;
    } 

    if(func_execution_cnt < 5000) //每5秒执行一次
    {
        func_execution_cnt+= TASKS_MAIN_DURATION_MS;
        return;
    }
    func_execution_cnt = 0; //重置函数执行计数器

    int voltage_uv = 0;
    voltage_uv = (int)((((adc_value * 1500) >> 16) * 0.9281979f + 1.2559979f)*3099.0f);

    /***电量显示***/
    if(voltage_uv >BAT_CAPACITY_TO_uVolt[4])
    {
        led_control(0x1F); //容量100%
    }
    else if(voltage_uv >BAT_CAPACITY_TO_uVolt[3])
    {
        led_control(0x0F); //容量80%
    }
    else if(voltage_uv >BAT_CAPACITY_TO_uVolt[2])
    {
        led_control(0x07); //容量60%
    }
    else if(voltage_uv >BAT_CAPACITY_TO_uVolt[1])
    {
        led_control(0x03); //容量40%
    }
    else if(voltage_uv >BAT_CAPACITY_TO_uVolt[0])
    {
        led_control(0x01); //容量20%
    }
    else
    {
        led_control(0x00); //容量0%
    }
    //osal_printk("Badc:%d %duv\n", adc_BATTERY_value,voltage_uv);
}

static void attitude_status_get(uint8_t *attitude_status)
{
    int aX,aY,aZ; //加速度传感器数据
    aX = icm42688_data.acc_x;
    aY = icm42688_data.acc_y;
    aZ = icm42688_data.acc_z;

    if(abs(aX)> abs(aY) && abs(aX)>abs(aZ)) //X轴最大
    {
            *attitude_status = 0; //正常朝上
    }
    else if(abs(aY)>abs(aX) && abs(aY)>abs(aZ)) //Y轴最大
    {
        if(aY>3000)
        {
            *attitude_status = 1; //左翻转
        }
        else if(aY<-3000)
        {
            *attitude_status = 2; //右翻转
        }
        else
        {
            *attitude_status = 0; //正常朝上
        }
    }
    else //Z轴最大或三个轴都接近
    {
        if(aZ>3000)
        {
            *attitude_status = 0; //正常朝上
        }
        else if(aZ<-3000)
        {
            *attitude_status = 3; //倒置
            
        }
        else
        {
            *attitude_status = 0; //正常朝上
        }
        
    }

}

/***任务函数***/
static void *main_task(const char *arg)
{
    unused(arg);
    uint8_t attitude_status = 0; // 姿态状态，0-正常朝上，1-左翻转，2-右翻转，3-倒置

    /* SPI pinmux. */
    app_spi_init_pin();

    /* SPI master init config. */
    app_spi_master_init_config();
    while(icm42688_init()!=0)
    {
        osal_printk("IMU_ERR\n");
        osDelay(500);
    }
    app_spi_master_init_config();
    led_init(); //LED初始化
    osal_printk("start main task\n");
    while (1) {
        icm42688_get_data(&icm42688_data);// 获取IMU数据
        attitude_status_get(&attitude_status); // 获取当前姿态状态
        mouse_runstate_observer();//鼠标运行状态观测器
        get_mouse_data(&sle_mouse_report_msg,attitude_status);// 获取鼠标数据
        sle_mouse_data_send((uint8_t*)&sle_mouse_report_msg,sizeof(sle_mouse_report_msg));// 发送鼠标数据
        
        led_bat_volt_display(adc_BATTERY_value);// 显示电池电量
        
        osDelay(TASKS_MAIN_DURATION_MS);
    }

    return NULL;
}

/*ADC采集电池电压*/
static void adc_get_battery_volt(void)
{

    uapi_adc_close_channel(GADC_CHANNEL_6);
    uapi_adc_close_channel(GADC_CHANNEL_4);
    uapi_adc_open_channel(GADC_CHANNEL_3);  //GPIO02

    adc_BATTERY_value =  uapi_adc_auto_sample(GADC_CHANNEL_3) ;


}
/*ADC采集触摸电阻传感器电压*/
static void adc_get_press_value(void)
{
    uapi_adc_close_channel(GADC_CHANNEL_3);
    uapi_adc_close_channel(GADC_CHANNEL_4);
    uapi_adc_open_channel(GADC_CHANNEL_6);  //GPIO02

    adc_PRESS_value =  uapi_adc_auto_sample(GADC_CHANNEL_6) ;
}
/*ADC采集使能传感器电压*/
static void adc_get_enable_value(void)
{
    uapi_adc_close_channel(GADC_CHANNEL_6);
    uapi_adc_close_channel(GADC_CHANNEL_3);
    uapi_adc_open_channel(GADC_CHANNEL_4);  //GPIO02

    adc_ENABLE_value =  uapi_adc_auto_sample(GADC_CHANNEL_4) ;

}
static void *adc_task(const char *arg)
{
    UNUSED(arg);
    uint32_t bat_adc_sample_cnt = 0x1000;//设置为大值让adc_get_battery_volt函数提前执行一次

    uapi_adc_init(ADC_CLOCK_NONE);
    adc_set_io(GADC_CHANNEL_3);
    adc_set_io(GADC_CHANNEL_4);
    adc_set_io(GADC_CHANNEL_6);
    uapi_adc_open_channel(GADC_CHANNEL_6);  //GPIO02
    uapi_adc_power_en(AFE_GADC_MODE, true);
    adc_calibration(AFE_GADC_MODE, true, true, true);
    osal_printk("start adc task\n");
    while (1)
    {
        bat_adc_sample_cnt++;
        if(bat_adc_sample_cnt>=50)
        {
            /***5S测量一次电池电压***/
            adc_get_battery_volt();
            bat_adc_sample_cnt =0;
        }
        adc_get_press_value(); //获取触摸传感器值
        adc_get_enable_value(); //获取使能传感器值
       // osal_printk("adc:%d,%d,%d,%d,%d\n",adc_BATTERY_value,adc_PRESS_value,adc_ENABLE_value,sle_mouse_report_msg.key.b.left_key,sle_mouse_report_msg.key.b.right_key);
       
        osDelay(TASKS_ADC_DURATION_MS);
    }
    
    return NULL;
}

static void tasks_entry(void)
{
    osThreadAttr_t thread_attr;

    thread_attr.name = "MainTask";
    thread_attr.attr_bits = 0U;
    thread_attr.cb_mem = NULL;
    thread_attr.cb_size = 0U;
    thread_attr.stack_mem = NULL;
    thread_attr.stack_size = TASKS_TEST_TASK_STACK_SIZE;
    thread_attr.priority = TASKS_TEST_TASK_PRIO;

    mainThreadHandle = osThreadNew((osThreadFunc_t)main_task, NULL, &thread_attr);
    if (mainThreadHandle == NULL) {
        /* Create task fail. */
    }

    thread_attr.name = "ADCTask";
    thread_attr.attr_bits = 0U;
    thread_attr.cb_mem = NULL;
    thread_attr.cb_size = 0U;
    thread_attr.stack_mem = NULL;
    thread_attr.stack_size = ADC_TASK_STACK_SIZE;
    thread_attr.priority = ADC_TASK_PRIO;
    adcThreadHandle = osThreadNew((osThreadFunc_t)adc_task, NULL, &thread_attr);
    if (adcThreadHandle == NULL) {
        /* Create task fail. */
    }

}

/* Run the tasks_test_entry. */
app_run(tasks_entry);
