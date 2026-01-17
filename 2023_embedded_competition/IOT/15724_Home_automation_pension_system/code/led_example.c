#include <stdio.h>
#include <string.h>
#include "HCSR04.h"
#include "adxl345.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include <unistd.h>
#include "iic_oled.h"
#include "mpu6050.h"

osEventFlagsId_t EVE_ID1; // event flags id1
osEventFlagsId_t EVE_ID2; // event flags id2
osEventFlagsId_t EVE_ID3; // event flags id3
osEventFlagsId_t EVE_ID4; // event flags id4

unsigned char data[1];
uint8_t USART_RX_STA;
bool sensor_flag;
bool flag;
#define UART_TASK_STACK_SIZE 1024 * 4
#define I2C_TASK_STACK_SIZE  1024 * 4


static void UART_Task(void)
{
    uint8_t uart_buff[1] = {0};
    uint8_t *uart_buff_ptr = uart_buff;
    uint8_t uart_buff_new[76] = {0};

    uint32_t ret;

    WifiIotUartAttribute uart_attr = {

        //baud_rate: 9600
        .baudRate = 38400,

        //data_bits: 8bits
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    data[0]=0x8a;
    //Initialize uart driver 
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_UART2_RXD);

    ret = UartInit(WIFI_IOT_UART_IDX_2, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
    else
        printf("UartInit success!\r\n");
    ret = UartWrite(WIFI_IOT_UART_IDX_2, (unsigned char *)data, 1);
    if(ret==0)
    {
        printf("UartWrite error!\n");
    }
    else
        printf("UartWrite success ret=%d!\n",ret);
    while (1)
    {
        // 通过串口1接收数据
        UartRead(WIFI_IOT_UART_IDX_2, uart_buff_ptr, 1);
        
        if(*(uart_buff_ptr)==(0xff))
        {
            flag=1;
        }
        if(flag==1)
        {
            uart_buff_new[USART_RX_STA]=*uart_buff_ptr;
            USART_RX_STA++;
        }
        if(USART_RX_STA>75)
        {
            USART_RX_STA=0;
            flag=0;
			sensor_flag=1;
            if(uart_buff_new[65]==0 || uart_buff_new[66]==0)
            {
                sensor_flag=0;
            }
        }
        if(sensor_flag)
        {
            sensor_flag=0;
            printf("head=%d\r\n",uart_buff_new[0]);
            printf("heart=%d\r\n",uart_buff_new[65]);
            printf("spo2=%d\r\n",uart_buff_new[66]);
            
            char text[30];
            sprintf(text,"Heart:%u      ",uart_buff_new[65]);
            OLED_ShowString(24, 0, (uint8_t *)text, 16);
            sprintf(text,"Spo2:%u      ",uart_buff_new[66]);
            OLED_ShowString(24, 2, (uint8_t *)text, 16);
        }

        usleep(10);
    }
}
   
static void OLEDI2CTask(void)
{
    int i=0;

    GpioInit();

    //GPIO_0复用为I2C1_SDA
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);

    //GPIO_1复用为I2C1_SCL
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);

    //baudrate: 100kbps
    I2cInit(WIFI_IOT_I2C_IDX_1, 400000);

    I2cSetBaudrate(WIFI_IOT_I2C_IDX_1, 400000);

    printf("OLED I2C Test Start\n");

    //init oled
    oled_init();    

    printf("OLED Init success\n");
    
    char text[30];
    
    //task cycle
    while(1)
    {
        usleep(10);
    }
}

extern float f_ax,f_ay,f_az;
static void MPU6050TASK(void)
{
    int i=0,j=0;
    int flag_fail=0;
    int flag_test=0;
    int flag_timer=0;
	uint8_t ucLastInit = 0;		

												
    GpioInit();
    //GPIO_0复用为I2C1_SDA
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_IO_FUNC_GPIO_13_I2C0_SDA);   
    //GPIO_1复用为I2C1_SCL
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_I2C0_SCL);
    //baudrate: 100kbps
    I2cInit(WIFI_IOT_I2C_IDX_0, 400000);
    I2cSetBaudrate(WIFI_IOT_I2C_IDX_0, 400000);
    printf("INIT SUCCESS!\r\n"); 
    // MPU6050_Init();



    //在初始化之前要延时一段时间，若没有延时，则断电后再上电数据可能会出错
    for(i=0;i<1000;i++)
    {
        for(j=0;j<1000;j++)
        {
        ;
        }
    }
    MPU6050_Init();													//	模块进行初始化

    osDelay(100);
        
    //task cycle
    while(1)
    {
        if(MPU6050ReadID() == 0)												//	模块存在
		{
			if(ucLastInit == 0)													//	模块存在并且上一次没有初始化
			{
                MPU6050_Init(); 
				ucLastInit = 1;													//	初始化标志位置1
																	//	模块进行初始化
			}
            E53_SC2_Read_Data();
		}
		else 																	//	模块不存在
		{
			ucLastInit = 0;														//	标志位清0
            f_ax=f_ay=f_az=0;
		}

        if((f_ax>0.45) || (f_ax<-0.45))
        {
            UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)MPU6050_ORDER, strlen(MPU6050_ORDER));
        }


        // if(end.tv_usec - start.tv_usec >)
        usleep(10);

    }

}

void GPIO_Init(void)
{
    GpioInit();

    //HCSR04 1
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);   //TRIG
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);   //ECHO
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_IN);

    //HCSR04 2
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_GPIO);   //TRIG
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);   //ECHO
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_GPIO_DIR_IN);

    //HCSR04 3
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO); //TRIG
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_FUNC_GPIO_4_GPIO);   //ECHO
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_GPIO_DIR_IN);


    //OLED: SCL:GPIO_01 , SDA:GPIO_00
    //血氧：TXD:GPIO_12 , RXD:GPIO11
    //蓝牙：RXD:GPIO_6 , TXD:GPIO_5
    //MPU6050:SDA:GPIO_13 , SCL:GPIO_14
}

static void task_start(void)
{
    osThreadAttr_t attr;
    uint32_t ret;

    GPIO_Init();

    attr.name = "MPU6050TASK";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 8;
    attr.priority = 18;

    if (osThreadNew((osThreadFunc_t)MPU6050TASK, NULL, &attr) == NULL)
    {
        printf("Falied to create I2CTask!\n");
    }

    attr.name = "UART_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = ((void*)0);
    attr.cb_size = 0U;
    attr.stack_mem = ((void*)0);
    attr.stack_size = UART_TASK_STACK_SIZE;
    attr.priority = 17;

    if (osThreadNew((osThreadFunc_t)UART_Task, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create UART_Task!\n");
    }

    attr.name = "OLEDI2CTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = I2C_TASK_STACK_SIZE;
    attr.priority = 16;

    if (osThreadNew((osThreadFunc_t)OLEDI2CTask, NULL, &attr) == NULL)
    {
        printf("Falied to create I2CTask!\n");
    }

    // attr.name = HCS1_TASK_name;
    // attr.attr_bits = HCS1_TASK_attr_bits;
    // attr.cb_mem = HCS1_TASK_cb_mem;
    // attr.cb_size = HCS1_TASK_cb_size;
    // attr.stack_mem = HCS1_TASK_stack_mem;
    // attr.stack_size = HCS1_TASK_stack_size;
    // attr.priority = HCS1_TASK_priority;
    // if (osThreadNew(HCS1_TASK, NULL, &attr) == NULL)
    // {
    //     printf("Failed to create HCS1_TASK!\n");
    // }

    attr.name = HCS2_TASK_name;
    attr.attr_bits = HCS2_TASK_attr_bits;
    attr.cb_mem = HCS2_TASK_cb_mem;
    attr.cb_size = HCS2_TASK_cb_size;
    attr.stack_mem = HCS2_TASK_stack_mem;
    attr.stack_size = HCS2_TASK_stack_size;
    attr.priority = 13;
    if (osThreadNew(HCS2_TASK, NULL, &attr) == NULL)
    {
        printf("Failed to create HCS2_TASK!\n");
    }

    attr.name = HCS3_TASK_name;
    attr.attr_bits = HCS3_TASK_attr_bits;
    attr.cb_mem = HCS3_TASK_cb_mem;
    attr.cb_size = HCS3_TASK_cb_size;
    attr.stack_mem = HCS3_TASK_stack_mem;
    attr.stack_size = HCS3_TASK_stack_size;
    attr.priority = 13;
    if (osThreadNew(HCS3_TASK, NULL, &attr) == NULL)
    {
        printf("Failed to create HCS3_TASK!\n");
    }

    // attr.name = HCS4_TASK_name;
    // attr.attr_bits = HCS4_TASK_attr_bits;
    // attr.cb_mem = HCS4_TASK_cb_mem;
    // attr.cb_size = HCS4_TASK_cb_size;
    // attr.stack_mem = HCS4_TASK_stack_mem;
    // attr.stack_size = HCS4_TASK_stack_size;
    // attr.priority = HCS4_TASK_priority;
    // if (osThreadNew(HCS4_TASK, NULL, &attr) == NULL)
    // {
    //     printf("Failed to create HCS4_TASK!\n");
    // }
    

    attr.name = GET_DISTANCE_TASK_name;
    attr.attr_bits = GET_DISTANCE_TASK_attr_bits;
    attr.cb_mem = GET_DISTANCE_TASK_cb_mem;
    attr.cb_size = GET_DISTANCE_TASK_cb_size;
    attr.stack_mem = GET_DISTANCE_TASK_stack_mem;
    attr.stack_size = GET_DISTANCE_TASK_stack_size;
    attr.priority = GET_DISTANCE_TASK_priority;
    if (osThreadNew(GET_DISTANCE_TSAK, NULL, &attr) == NULL)
    {
        printf("Failed to create GET_DISTANCE_TASK!\n");
    }

    // attr.name = ADXL_TASK_name;
    // attr.attr_bits = ADXL_TASK_attr_bits;
    // attr.cb_mem = ADXL_TASK_cb_mem;
    // attr.cb_size = ADXL_TASK_cb_size;
    // attr.stack_mem = ADXL_TASK_stack_mem;
    // attr.stack_size = ADXL_TASK_stack_size;
    // attr.priority = ADXL_TASK_priority;
    // if (osThreadNew((osThreadFunc_t)ADXL345_task, NULL, &attr) == NULL)
    // {
    //     printf("Failed to create ADXL_TASK!\n");
    // }

    EVE_ID1 = osEventFlagsNew(NULL);
    if (EVE_ID1 == NULL)
    {
        printf("Falied to create EventFlags!\n");
    }
    EVE_ID2 = osEventFlagsNew(NULL);
    if (EVE_ID2 == NULL)
    {
        printf("Falied to create EventFlags!\n");
    }
    EVE_ID3 = osEventFlagsNew(NULL);
    if (EVE_ID3 == NULL)
    {
        printf("Falied to create EventFlags!\n");
    }
    EVE_ID4 = osEventFlagsNew(NULL);
    if (EVE_ID4 == NULL)
    {
        printf("Falied to create EventFlags!\n");
    }

    WifiIotUartAttribute uart_attr1 = {

        .baudRate = 9600,

        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr1, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart1! Err code = %d\n", ret);
    }
    else
        printf("UartInit1 success!\r\n");
    usleep(10);
}

APP_FEATURE_INIT(task_start);