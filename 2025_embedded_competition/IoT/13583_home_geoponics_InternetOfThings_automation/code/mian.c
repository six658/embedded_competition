#include "gpio.h"
#include "bj.h"
#include "duoji.h"
#include "guang.h"
#include "chuangan.h"
#include "sle_uart_server.h"
#include "sle_uart_client.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"

#define TASKS_TEST_TASK_STACK_SIZE    0x3000
#define TASKS_TEST_TASK_PRIO          (osPriority_t)(17)
#define TASKS_TEST_DURATION_MS        1000
#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512
#define SLE_UART_TASK_STACK_SIZE            0x600

#define SLE_UART_CLIENT_LOG                 "[sle uart client]"
#define CONFIG_SLE_UART_BUS 0
#define CONFIG_UART_TXD_PIN 15
#define CONFIG_UART_RXD_PIN 16

unsigned long g_sle_uart_server_msgqueue_id;

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

static void uart_init_pin(void)
{
    if (CONFIG_SLE_UART_BUS == 0) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    } else if (CONFIG_SLE_UART_BUS == 1) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    }
}



static void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = SLE_UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_SLE_UART_BUS);
    uapi_uart_init(CONFIG_SLE_UART_BUS, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

//客户端 读
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    //uint8_t num = *(data->data);

    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data_C_1 : %s\r\n", data->data);
    if(*data->data == 9)
    {
        chuanganq_driver(20, 0, 60, 20, 35.0, 62.0);
    }

}

void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data_C_2 : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}
//客户端 读

//客户端  写 十位 各位(0:十位  ， 1:个位)

void sle_client_writer(uint8_t work, uint8_t sf, uint8_t number)
{
    //客户端  写
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = sizeof(ssapc_write_param_t);
    sle_uart_send_param->data = (uint8_t *)malloc(sle_uart_send_param->data_len * sizeof(uint16_t));  //分配内存
    if(sf == 0)  //十位
    {
        *(sle_uart_send_param->data) = (number/10) | 0x00;
        if(work == 0)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x00;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x20;
        }
        else if(work == 2)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x40;
        }
        else if(work == 3)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x60;
        }
        else if(work == 4)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x80;
        }
    }
    else if(sf == 1)  //个位
    {
        *(sle_uart_send_param->data) = (number%10) | 0x10;
        if(work == 0)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x00;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x20;
        }
        else if(work == 2)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x40;
        }
        else if(work == 3)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x60;
        }
        else if(work == 4)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x80;
        }
    }
    
    ssapc_write_cmd(0, g_sle_uart_conn_id, sle_uart_send_param);

    free(sle_uart_send_param->data);   //释放内存
    sle_uart_send_param->data = NULL;
    //客户端  写
}
static void *tasks_test_task(const char *arg)
{
    // uint8_t zhi 
    unused(arg); 
    uart_init_pin();
    uart_init_config();

    uapi_gpio_init();
    uapi_gpio_set_dir(11,GPIO_DIRECTION_OUTPUT);//12除湿风扇11加湿器
    uapi_gpio_set_val(11,1);
    osal_mdelay(200);
    uapi_gpio_set_val(11,0);
    uapi_gpio_deinit(); 
    while(1)
    {
        OLED_chuanganqi();
        //get_NDEFDataPackage(zhi, 1);
        //if(zhi == 9) get_NDEFDataPackage(zhi, 1);
        //chuanganq_driver(20, 0, 60, 20, 35.0, 62.0);
        //uapi_gpio_init();
        //uapi_gpio_set_dir(14,GPIO_DIRECTION_OUTPUT);
        //uapi_gpio_set_val(14,1);
        //uapi_gpio_deinit();
        uint8_t TR = (turang()*100)/4096;
        uint8_t YG = (yangguang()*100)/4096;
        uint8_t MQ2 = (MQ2_co2()*100)/4096;
        float temp_s = 0.0f;
        float humi_s = 0.0f;
        AHT20_Calibrate();
        AHT20_StartMeasure();
        AHT20_GetMeasureResult(&temp_s, &humi_s);

        sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);  //星闪 读
        sle_client_writer(0, 0, 100-TR);
        sle_client_writer(0, 1, 100-TR);
        sle_client_writer(1, 0, 100-YG);
        sle_client_writer(1, 1, 100-YG);
        sle_client_writer(2, 0, MQ2);
        sle_client_writer(2, 1, MQ2);
        sle_client_writer(3, 0, temp_s);
        sle_client_writer(3, 1, temp_s);
        sle_client_writer(4, 0, humi_s);
        sle_client_writer(4, 1, humi_s);
    }
    return NULL;
}

static void tasks_test_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "TasksTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASKS_TEST_TASK_STACK_SIZE;
    attr.priority = TASKS_TEST_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)tasks_test_task, NULL, &attr) == NULL) {

    }
}

/* Run the tasks_test_entry. */
app_run(tasks_test_entry);








//水上机器人
/*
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
#include "ssd1306_fonts.h"
#include "ssd1306.h"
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
    MQ2_co2()；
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
    ret = sprintf(templine, "temp:%.2f", temp);
    ret = sprintf(humiline, "hum: %.2f", humi);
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

app_run(blinky_entry);
*/







//追光器加播种机
/*#include "gpio.h"
#include "bj.h"
#include "duoji.h"
#include "guang.h"
#include "chuangan.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "bozhong.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "platform_types.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"
#define TASKS_TEST_TASK_STACK_SIZE    0x3000
#define TASKS_TEST_TASK_PRIO          (osPriority_t)(17)
#define TASKS_TEST_DURATION_MS        1000

static void *tasks_test_task(const char *arg)
{
    unused(arg);
    
    while (1) {
            guang();
        }
    
    return NULL;
}
static void tasks_test_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "TasksTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASKS_TEST_TASK_STACK_SIZE;
    attr.priority = TASKS_TEST_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)tasks_test_task, NULL, &attr) == NULL) {

    }
}
app_run(tasks_test_entry);*/
//播种机
/*#include "gpio.h"
#include "bj.h"
#include "duoji.h"
#include "guang.h"
#include "chuangan.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "bozhong.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "platform_types.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"
#define TASKS_TEST_TASK_STACK_SIZE    0x3000
#define TASKS_TEST_TASK_PRIO          (osPriority_t)(17)
#define TASKS_TEST_DURATION_MS        1000

static void *tasks_test_task(const char *arg)
{
    unused(arg);
    int i = 0;
    S92RInit();
    while (1) {

            BOZHONG(4);
            i+=1;
            if(i == 50){
                Sg92RTask();
                i = 0;
            }


        }
    
    return NULL;
}
static void tasks_test_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "TasksTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASKS_TEST_TASK_STACK_SIZE;
    attr.priority = TASKS_TEST_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)tasks_test_task, NULL, &attr) == NULL) {

    }
}
app_run(tasks_test_entry);*/