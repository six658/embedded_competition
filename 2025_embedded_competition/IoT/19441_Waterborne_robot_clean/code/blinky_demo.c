#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
#include "app_init.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "osal_debug.h"
#include "pinctrl.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
// #include "app_init.h"
#include "ADC.h"
#include "watchdog.h"
#include "app_init.h"
#define DELAY_US20 20
#define DELAY_10MS 10
#define BSP_LED_0 7
#define BSP_LED_1 8
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define HCSR04_TASK_STACK_SIZE 0x1000
#define HCSR04_TASK_PRIO 17
#define COUNT 10 // 通过计算舵机转到对应角度需要发送10个左右的波形
#define SG92R_TASK_STACK_SIZE 0x1000
#define SG92R_TASK_PRIO 17
#define BSP_SG92R 7
#define FREQ_TIME 20000
#define BLINKY_DURATION_MS 500

#define BLINKY_TASK_PRIO  24
#define BLINKY_TASK_STACK_SIZE  0x1000


#define AHT20_STARTUP_TIME (20 * 10)     // 上电启动时间
#define AHT20_CALIBRATION_TIME (40 * 10) // 初始化（校准）时间
#define AHT20_MEASURE_TIME (75 * 10)     // 测量时间

#define AHT20_DEVICE_ADDR 0x38
#define AHT20_READ_ADDR ((0x38 << 1) | 0x1)
#define AHT20_WRITE_ADDR ((0x38 << 1) | 0x0)

#define AHT20_CMD_CALIBRATION 0xBE // 初始化（校准）命令
#define AHT20_CMD_CALIBRATION_ARG0 0x08
#define AHT20_CMD_CALIBRATION_ARG1 0x00

/**
 * 传感器在采集时需要时间,主机发出测量指令（0xAC）后，延时75毫秒以上再读取转换后的数据并判断返回的状态位是否正常。
 * 若状态比特位[Bit7]为0代表数据可正常读取，为1时传感器为忙状态，主机需要等待数据处理完成。
 **/
#define AHT20_CMD_TRIGGER 0xAC // 触发测量命令
#define AHT20_CMD_TRIGGER_ARG0 0x33
#define AHT20_CMD_TRIGGER_ARG1 0x00

// 用于在无需关闭和再次打开电源的情况下，重新启动传感器系统，软复位所需时间不超过20 毫秒
#define AHT20_CMD_RESET 0xBA // 软复位命令

#define AHT20_CMD_STATUS 0x71 // 获取状态命令

/**
 * STATUS 命令回复：
 * 1. 初始化后触发测量之前，STATUS 只回复 1B 状态值；
 * 2. 触发测量之后，STATUS 回复6B： 1B 状态值 + 2B 湿度 + 4b湿度 + 4b温度 + 2B 温度
 *      RH = Srh / 2^20 * 100%
 *      T  = St  / 2^20 * 200 - 50
 **/
#define AHT20_STATUS_BUSY_SHIFT 7 // bit[7] Busy indication
#define AHT20_STATUS_BUSY_MASK (0x1 << AHT20_STATUS_BUSY_SHIFT)

#define AHT20_STATUS_MODE_SHIFT 5 // bit[6:5] Mode Status
#define AHT20_STATUS_MODE_MASK (0x3 << AHT20_STATUS_MODE_SHIFT)

// bit[4] Reserved
#define AHT20_STATUS_CALI_SHIFT 3                               // bit[3] CAL Enable
#define AHT20_STATUS_CALI_MASK (0x1 << AHT20_STATUS_CALI_SHIFT) // bit[2:0] Reserved

#define AHT20_STATUS_RESPONSE_MAX 6

#define AHT20_RESLUTION (1 << 20) // 2^20

#define AHT20_MAX_RETRY 10
#define CONFIG_I2C_MASTER_BUS_ID 1
#define I2C_SLAVE1_ADDR 0x38

uint8_t aht20_status_busy(uint8_t status)
{
    return ((status & AHT20_STATUS_BUSY_MASK) >> (AHT20_STATUS_BUSY_SHIFT));
}

uint8_t aht20_status_mode(uint8_t status)
{
    return ((status & AHT20_STATUS_MODE_MASK) >> (AHT20_STATUS_MODE_SHIFT));
}

uint8_t aht20_status_cali(uint8_t status)
{
    return ((status & AHT20_STATUS_CALI_MASK) >> (AHT20_STATUS_CALI_SHIFT));
}

static uint32_t AHT20_Read(uint8_t *buffer, uint32_t buffLen)
{
    uint16_t dev_addr = AHT20_DEVICE_ADDR;
    i2c_data_t data = {0};
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("I2cRead() failed, %0X!\n", retval);
        return retval;
    }
    return 0;
}

static uint32_t AHT20_Write(uint8_t *buffer, uint32_t buffLen)
{
    uint16_t dev_addr = AHT20_DEVICE_ADDR;
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("I2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    return 0;
}

// 发送获取状态命令
static uint32_t AHT20_StatusCommand(void)
{
    uint8_t statusCmd[] = {AHT20_CMD_STATUS};
    return AHT20_Write(statusCmd, sizeof(statusCmd));
}

// 发送软复位命令
static uint32_t AHT20_ResetCommand(void)
{
    uint8_t resetCmd[] = {AHT20_CMD_RESET};
    return AHT20_Write(resetCmd, sizeof(resetCmd));
}

// 发送初始化校准命令
static uint32_t AHT20_CalibrateCommand(void)
{
    uint8_t clibrateCmd[] = {AHT20_CMD_CALIBRATION, AHT20_CMD_CALIBRATION_ARG0, AHT20_CMD_CALIBRATION_ARG1};
    return AHT20_Write(clibrateCmd, sizeof(clibrateCmd));
}

// 读取温湿度值之前， 首先要看状态字的校准使能位Bit[3]是否为 1(通过发送0x71可以获取一个字节的状态字)，
// 如果不为1，要发送0xBE命令(初始化)，此命令参数有两个字节， 第一个字节为0x08，第二个字节为0x00。
uint32_t AHT20_Calibrate(void)
{
    uint32_t retval = 0;
    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX] = {AHT20_CMD_STATUS};
    memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval = AHT20_StatusCommand();
    if (retval != 0) {
        return retval;
    }

    retval = AHT20_Read(buffer, sizeof(buffer));
    if (retval != 0) {
        return retval;
    }

    if (aht20_status_busy(buffer[0]) || !aht20_status_cali(buffer[0])) {
        retval = AHT20_ResetCommand();
        if (retval != 0) {
            return retval;
        }
        osDelay(AHT20_STARTUP_TIME);
        retval = AHT20_CalibrateCommand();
        osDelay(AHT20_CALIBRATION_TIME);
        return retval;
    }
    return 0;
}

// 发送 触发测量 命令，开始测量
uint32_t AHT20_StartMeasure(void)
{
    uint8_t triggerCmd[] = {AHT20_CMD_TRIGGER, AHT20_CMD_TRIGGER_ARG0, AHT20_CMD_TRIGGER_ARG1};
    return AHT20_Write(triggerCmd, sizeof(triggerCmd));
}

// 接收测量结果，拼接转换为标准值
uint32_t AHT20_GetMeasureResult(float *temp, float *humi)
{
    uint32_t retval = 0, i = 0;
    if (temp == NULL || humi == NULL) {
        return 0;
    }

    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX] = {0};
    memset_s(&buffer, sizeof(buffer), 0x0, sizeof(buffer));
    retval = AHT20_Read(buffer, sizeof(buffer)); // recv status command result
    if (retval != 0) {
        return retval;
    }

    for (i = 0; aht20_status_busy(buffer[0]) && i < AHT20_MAX_RETRY; i++) {
        osDelay(10);
        retval = AHT20_Read(buffer, sizeof(buffer)); // recv status command result
        if (retval != 0) {
            return retval;
        }
    }
    if (i >= AHT20_MAX_RETRY) {
        printf("AHT20 device always busy!\r\n");
        return 0;
    }

    uint32_t humiRaw = buffer[1];
    humiRaw = (humiRaw << 8) | buffer[2]; // 左移8位或buff[2]得到数据，具体可以看芯片手册
    humiRaw = (humiRaw << 4) | ((buffer[3] & 0xF0) >> 4); // 左移4位或buff[3]得到数据，具体可以看芯片手册
    *humi = humiRaw / (float)AHT20_RESLUTION * 100;       // 100量程

    uint32_t tempRaw = buffer[3] & 0x0F;
    tempRaw = (tempRaw << 8) | buffer[4]; /*  左移8位或buff[4]得到数据，具体可以看芯片手册 */
    tempRaw = (tempRaw << 8) | buffer[5]; // 左移8位或buff[5]得到数据，具体可以看芯片手册
    *temp = tempRaw / (float)AHT20_RESLUTION * 200 - 50; /* 200 50量程 */
    return 0;
}
void Hcsr04Init(void)                          //超声波初始化
{

    uapi_pin_set_mode(BSP_LED_0, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED_0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BSP_LED_0, GPIO_LEVEL_LOW);
    uapi_pin_set_mode(BSP_LED_1, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BSP_LED_1, GPIO_DIRECTION_INPUT);
}
float GetDistance(void)                      //超声破数值
{
    static uint64_t start_time = 0, time = 0;
    float distance = 0.0;
    gpio_level_t value = 0;
    unsigned int flag = 0;
  

    uapi_gpio_set_val(BSP_LED_0, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(DELAY_US20);
    uapi_gpio_set_val(BSP_LED_0, GPIO_LEVEL_LOW);
 
    while (1) {
  
        value = uapi_gpio_get_output_val(BSP_LED_1);

        if (value == GPIO_LEVEL_HIGH && flag == 0) {
 
            start_time = uapi_systick_get_us();
            flag = 1;
        }

        if (value == GPIO_LEVEL_LOW && flag == 1) {
  
            time = uapi_systick_get_us() - start_time;
            break;
        }
    }

    distance = time * 0.034 / 2;
    printf("distance: %.2f", distance);
    return distance;
}

void duoji_1(void)                                //夹爪夹
{
  
    uapi_gpio_init();
    uapi_gpio_set_dir(6,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(6, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(14,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(14, GPIO_LEVEL_HIGH);

}
void duoji_2(void)                              //夹爪松
{
  
    uapi_gpio_init();
    uapi_gpio_set_dir(6,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(6, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(14,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(14, GPIO_LEVEL_LOW);

}
void qinajing(void)                              //电机前进
{
    uapi_gpio_init();
    uapi_gpio_set_dir(0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(0, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(3, GPIO_LEVEL_HIGH);
}
void houtui(void)                                //电机后退
{
    uapi_gpio_init();
    uapi_gpio_set_dir(0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(0, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(1, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(3, GPIO_LEVEL_LOW);
}
void zuozhuan(void)                              //电机左转 
{
    uapi_gpio_init();
    uapi_gpio_set_dir(0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(0, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(3, GPIO_LEVEL_LOW);
}
void youzhuan(void)                              //电机右转
{
    uapi_gpio_init();
    uapi_gpio_set_dir(0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(0, GPIO_LEVEL_HIGH);
    uapi_gpio_set_dir(1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(1, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    uapi_gpio_set_dir(3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(3, GPIO_LEVEL_HIGH);
}
void duqu(void)                                    //电机驱动避障函数
{
    uapi_gpio_init();
    uapi_gpio_set_dir(9,GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(10,GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(12,GPIO_DIRECTION_INPUT);
    if(uapi_gpio_get_val(9)==1){
        houtui();
    }
    else{
            qinajing();
    }
        if(uapi_gpio_get_val(10)==1){
        youzhuan();
    }
    else{
            qinajing();
    }

    if(uapi_gpio_get_val(12)==0){
        zuozhuan();
    }
    else{
            qinajing();
    }
}
uint16_t MQ2_co2(void)
{
    uint16_t data_03= 0;
    uapi_adc_init(ADC_CLOCK_500KHZ);  
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true); 
    uapi_adc_open_channel(2);
    adc_port_read(2,&data_03);
    //osal_mdelay(1000);
    //osal_msleep(10000);
    osal_printk("MQ2: %d mv\r\n",data_03);
    uapi_adc_deinit();
    return data_03;
}

static int blinky_task(const char *arg)                //垃圾夹取函数
{
    unused(arg);
    Hcsr04Init();
    float temp = 0.0f;
    float humi = 0.0f;
    uint16_t data_12 = 0;
    uint32_t retval = 0;
    while (1) {
    MQ2_co2();
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("i2c init failed, ret = %0x\r\n", ret);
    }
    data_12 = MQ2_co2();
    retval = AHT20_StartMeasure();
    retval = AHT20_GetMeasureResult(&temp, &humi);
    //ret = sprintf(templine, "temp:%.2f", temp);
    //ret = sprintf(humiline, "hum: %.2f", humi);
    printf("temp = %s, humi = %s\r\n", templine, humiline);


    duqu();
    float juli =  GetDistance();
    uapi_gpio_set_dir(13,GPIO_DIRECTION_INPUT);
       if(juli > 30.0||uapi_gpio_get_val(13))
       {
            duoji_1();
       }
       else{
            duoji_2();
       }
    }

    return 0;
}

static void blinky_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)blinky_task, 0, "BlinkyTask", BLINKY_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, BLINKY_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the blinky_entry. */
app_run(blinky_entry);