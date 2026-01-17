#include <hi_early_debug.h>
#include <hi_task.h>
#include <hi_types_base.h>
#include <hi_spi.h>
#include <hi_time.h>
#include <../platform/drivers/spi/spi.h>
#include <hi_gpio.h>
#include <time.h>
#include <hi_i2c.h>
#include "hi_io.h"
#include "hi_gpio.h"
#include "math.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "ps2.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_errno.h"
#define  SPI_FREQUENCY 68*1000
uint16_t Handkey;
uint8_t Data[10]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}; 

uint16_t MASK[]={
    PSB_SELECT,
    PSB_L3,
    PSB_R3 ,
    PSB_START,
    PSB_PAD_UP,
    PSB_PAD_RIGHT,
    PSB_PAD_DOWN,
    PSB_PAD_LEFT,
    PSB_L2,
    PSB_R2,
    PSB_L1,
    PSB_R1 ,
    PSB_GREEN,
    PSB_RED,
    PSB_BLUE,
    PSB_PINK
	};	

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME 30000

    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[60] = {0};
    unsigned char yoloBuff[30] = {0};
    unsigned char trashBuff = 0;
    unsigned char writeBuffer2[5][4] = {0,0,0,0};
    int yoloInt[4]={0};


void Uart1GpioInit(void){
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);

}

void Uart1Config(void)
{
    uint32_t ret,ret1;
    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

static void getAImessage(char *data)
{
    char chr[2]={0};   //暂存串口读取的数据
    uint32_t num = 0;   //记录读取的数据量
    for(int j =0;j<60;j++)  //每次从串口读两个字节的数据
    {
        if (IoTUartRead(HI_UART_IDX_1, (unsigned char *)&chr, 1) > 0) //用IotUar 读取串口内容，并且判断是否正确
        {
            if(chr[0]==0xa) //如果是0，则读取
            {
                return;
            }
            data[num] = chr[0];
            num+=1;
        }
        else return;
    }
    //printf("getAImessage: %s, count: %d\n", data, num);
    return;
}

void Hcsr04Init(void)     //超声波模块初始化
{
    // 设置超声波Echo为输入模式
    // 设置GPIO8功能（设置为GPIO功能）
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_GPIO);
    // 设置GPIO8为输入方向
    IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_IN);

    // 设置GPIO7功能（设置为GPIO功能）
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_GPIO);
    // 设置GPIO7为输出方向
    IoTGpioSetDir(IOT_IO_NAME_GPIO_13, IOT_GPIO_DIR_OUT);
}

float GetDistance(void)
{
    // 定义变量
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int flag = 0;
    int cntt=0;
    uint8_t key=0;
    // 设置GPIO7输出低电平
    /* 给trig发送至少10us的高电平脉冲，以触发传感器测距 */
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, IOT_GPIO_VALUE1);
    // 20us延时函数（设置高电平持续时间）
    hi_udelay(20);
    // 设置GPIO7输出高电平
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, IOT_GPIO_VALUE0);
    /* 计算与障碍物之间的距离 */
    while (1) {
        // 获取GPIO8的输入电平状态
        key=PS2_DataKey();
        {
            if(key == 12)
            {
                break;
            }
        }
        if(cntt++>10000)
        {
            break;
        }
        IoTGpioGetInputVal(IOT_IO_NAME_GPIO_14, &value);
        // 判断GPIO8的输入电平是否为高电平并且flag为0
        if (value == IOT_GPIO_VALUE1 && flag == 0) {
            // 获取系统时间
            start_time = hi_get_us();
            // 将flag设置为1
            flag = 1;
        }
        // 判断GPIO8的输入电平是否为低电平并且flag为1
        if (value == IOT_GPIO_VALUE0 && flag == 1) {
            // 获取高电平持续时间
            time = hi_get_us() - start_time;
            //printf("%d %d\n",time,start_time);
            break;
        }
    }
    // 计算距离障碍物距离（340米/秒 转换为 0.034厘米/微秒），一去一来2倍距离
    distance = time * 0.034 / 2;
    printf("%f\n",distance);
    return distance;
}
	

/**
	* @brief  PS2_GPIO��ʼ��
	* @parm   None
	* @retval None
	*/


void PS2_Init(void)
{   
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_SPI0_CK);
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_SPI0_RXD); // SPI MISO 数据从从发到主
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_SPI0_TXD); // SPI MOSI 数据从主发到从

    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_SPI0_CSN); // GYROcs片段
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE1);

    hi_io_set_driver_strength(HI_IO_NAME_GPIO_10, HI_IO_DRIVER_STRENGTH_2);
}


void ps2_Write_Read_Reg(hi_spi_idx id, unsigned char data1, unsigned char data2,
                            int data_index, unsigned int readdatalen)
{
    int ret = 0;
    unsigned char writebuff[9] = {data1, data2,0,0,0,0,0,0,0};
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE0);  // 使能SPI传输
    memset(Data+data_index, 0x0, readdatalen);
    ret = hi_spi_host_writeread(id, &writebuff, Data+data_index, readdatalen);
    if (ret != HI_ERR_SUCCESS) {
        printf("spi read[%02X] fail! %x ", Data+data_index, ret);
    }
	//printf("%x %x %x %x %x\n",Data[1],Data[2],Data[3],Data[4],Data[5]);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE1);  // 禁止SPI传输
}


void PS2_Read(hi_spi_idx id)
{     
    uint8_t cmd1[1]={0x80};
    uint8_t cmd2[1]={0x42};
    ps2_Write_Read_Reg(id,cmd1[0],cmd2[0],1,9);
}

uint8_t PS2_DataKey(void)
{
	uint8_t index;
	hi_spi_idx id = HI_SPI_ID_0;
	PS2_DataClear();					
	PS2_Read(id);									
	Handkey=(Data[5]<<8)|Data[4];
	if(Handkey == 0)
	{
		return 0 ;
	}
	for(index=0;index<16;index++)
	{
		if((Handkey&(1<<(MASK[index]-1)))==0)	
		return index+1;																			          													
	}
	return  0;
}

void PS2_DataClear(void)
{
	uint8_t i;
	for(i=0;i<9;i++)
	{
		Data[i]=0x00;
	}
}

void sailing()
{
    //  int times=3;
    uint8_t key=0;
     float m_distance=100.0;
     int bj=0;
     while(1)
     {
        m_distance=GetDistance();
        key=PS2_DataKey();
                if(key == 12){
                    car_stop();
                    return;
                }
        if(m_distance<=55)
        {  
            car_right();
            usleep(3000000);
            continue;
        }
        car_forward();
        while(m_distance>=55)
        {
            m_distance=GetDistance();
            key=PS2_DataKey();
            if(key == 12){
                bj=1;
                break;
            }
            // printf("%f\n",m_distance);
            usleep(500000);
        }
        if(bj){
            car_stop();
            break;
        }
        car_right();
        usleep(3500000);
     }
}
void Ai_ctrl(){
    int gotit=0;
    uint8_t key=0;
     int ft[4];
     ft[0]=yoloInt[0];
     ft[1]=yoloInt[1];
     ft[2]=yoloInt[2];
     ft[3]=yoloInt[3];
     car_right();
     usleep(50000);
     int flag1=0;
     int flag2=0;
     car_stop();
     if(ft[0] == yoloInt[0] && ft[2] == yoloInt[2])
     {
          while(1)
      {   
         if(flag1>=2)
        {
            break;
        }
          printf("**seek fail,keep righting**\n");
          if((ft[0]!=yoloInt[0] || ft[2] != yoloInt[2]) && (ft[0] && ft[2]) )
          {
            flag1++;
            ft[0]=yoloInt[0];
            ft[1]=yoloInt[1];
            ft[2]=yoloInt[2];
            ft[3]=yoloInt[3];
          }
          key=PS2_DataKey();
          if( key == 12)
          {
            car_stop();
            return ;
          }
          car_right();
          usleep(20000);
      }
         car_stop();
     }
     
     printf("******seek succeed,decide direc\n");
     usleep(100000);
    //if(!(yoloInt[0]!=0||yoloInt[1]!=0||yoloInt[2]!=0||yoloInt[3]!=0))return;
    while(1){
        int cnt=0,bj=0;//0直走,1左转,2右转
        while(cnt<=5){
            key=PS2_DataKey();
            if(key==12){
                car_stop();
                return;
            }
            if((yoloInt[0]+yoloInt[2])/2-960<-290){
                if(bj==1){
                    cnt++;
                }else{
                    bj=1;
                    cnt=0;
                }
            }else if((yoloInt[0]+yoloInt[2])/2-960>290){
                if(bj==2){
                    cnt++;
                }else{
                    bj=2;
                    cnt=0;
                }
            }else{
                if(bj==0){
                    cnt++;
                }else{
                    bj=0;
                    cnt=0;
                }
            }
            usleep(80000);
        }
        if(bj==1)
        {
            car_left();
            printf("****************turning left\n");
            cnt=0;
            while(cnt<=2){
                key=PS2_DataKey();
                if(key == 12 ){
                    car_stop();
                    return;
                }
                if((yoloInt[0]+yoloInt[2])/2-960>-290)
                {
                    cnt++;
                }
                usleep(50000);
            }
            car_stop();
        }else if(bj==2){
            car_right();
            printf("****************turning right\n");
            cnt=0;
            while(cnt<=2){
                key=PS2_DataKey();
                if(key == 12 ){
                    car_stop();
                    return;
                }
                if((yoloInt[0]+yoloInt[2])/2-960<290)
                {
                    cnt++;
                }
                usleep(50000);
            }
            car_stop();
        }
        usleep(100000);
        car_forward();
        printf("****************forward\n");
        ft[0]=yoloInt[0];
        ft[1]=yoloInt[1];
        ft[2]=yoloInt[2];
        ft[3]=yoloInt[3];
        flag2=0;
        do{
            key=PS2_DataKey();
            if(key == 12){
                car_stop();
                return;
            }
            if(flag2>=3)
            {
                gotit=1;
                break;
            }
            ft[0]=yoloInt[0];
            ft[1]=yoloInt[1];
            ft[2]=yoloInt[2];
            ft[3]=yoloInt[3];
            usleep(250000);
            if(!(ft[0]!=yoloInt[0]||ft[1]!=yoloInt[1]||ft[2]!=yoloInt[2]||ft[3]!=yoloInt[3])){
                flag2++;
            }
        }while((yoloInt[0]+yoloInt[2])/2-960>-290&&(yoloInt[0]+yoloInt[2])/2-960<290);
        car_stop();
        if(gotit)break;
    }
    printf("****************got it!\n");
}

void ps2Task(void)
{   
    
	 Hcsr04Init();
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    

	hi_u32 ret;
	int i = 1;
    hi_spi_idx id = HI_SPI_ID_0;
    hi_spi_deinit(id); /* if wake_up from deep sleep, should deinit first */
    hi_spi_cfg_basic_info spi_cfg_basic_info;
    spi_cfg_basic_info.cpha = 1;
    spi_cfg_basic_info.cpol = 1;
    spi_cfg_basic_info.data_width = HI_SPI_CFG_DATA_WIDTH_E_8BIT;
    spi_cfg_basic_info.endian = 0;
    spi_cfg_basic_info.fram_mode = 0;
    spi_cfg_basic_info.freq = SPI_FREQUENCY;
    hi_spi_cfg_init_param spi_init_param = {0};
    spi_init_param.is_slave = 0;
    ret = hi_spi_init(id, spi_init_param, &spi_cfg_basic_info); // 基本参数配置
    if (ret != HI_ERR_SUCCESS) {
        printf("SPI init fail! %x ", ret);
    }
	else{
		printf("SPI init success !\n");
	}
    PS2_Init();
	uint8_t key=0;
	while(1)
	{   
		key=0;
		key=PS2_DataKey();
        //printf("%d\n",key);
		if(key!=0)                   
    	{   
            printf("%d\n",key);
			switch (key)
            {
                case (4):car_forward(4000);break;
                case (1): car_left(4000);break;
                case (3): car_right(4000);break;
                case (2): car_backward(4000);break;
                case (9): car_stop();break;
                case (10):sailing();break;
                case (11):Ai_ctrl();break;
                default :break;
            }
    	}
		usleep(59000);
	}	 
}

void image()
{
     uint32_t jude=1;
    
    while (jude!=0)
    {
        uint32_t complate=0;
        jude==0;
        // 通过UART1 接收数据 Receive data through UART1
        memset(uartReadBuff, 0, 60);  //缓冲区清零
        getAImessage(uartReadBuff);   //获取串口数据
        memset(yoloBuff, 0, 30);    //缓冲区清零
    
        len=strlen(uartReadBuff);   //获取串口数据长度
        int newCount=0;
        int newCount2=0;
        
        /*
        if(len!=0){
            printf("length: %d\n",len);
        }*/
        /*
        if(len!=NULL){
            printf("getAImessage: %s\n", uartReadBuff);
        }*/
        count=0;
        if(len!=0)
        {
            memset(yoloInt,0,sizeof yoloInt);
            char *start = strchr(uartReadBuff, '{');
            char *end = strchr(uartReadBuff, '}');
            if (start != NULL && end != NULL && start < end)
            {
                char coordinates[50];
                strncpy(coordinates, start + 1, end - start - 1);
                coordinates[end - start - 1] = '\0';

                char *token = strtok(coordinates, ", \t");
                int i = 0;
                int tmp[4];
                while (token != NULL && i < 4)
                {
                    tmp[i] = atoi(token);
                    token = strtok(NULL, ", \t");
                    i++;
                }
                if(tmp[0]||tmp[1]||tmp[2]||tmp[3]){
                    yoloInt[0]=tmp[0];
                    yoloInt[1]=tmp[1];
                    yoloInt[2]=tmp[2];
                    yoloInt[3]=tmp[3];
                }
            }
            // 打印转换后的坐标
            /*
            for (int i = 0; i < 4; i++)
            {
                printf("yoloInt[%d]: %d\n", i, yoloInt[i]);
            }*/
            if(complate==1){
                jude==1;
            }
        }
        usleep(U_SLEEP_TIME);
        count++;
    }
}

static void ps2ControlTask(void)
{
    osThreadAttr_t attr;
    attr.name = "ps2ControlDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 堆栈大小为1024 stack size 1024 * 5
    attr.priority = 25; // 优先级25
    if (osThreadNew((osThreadFunc_t)ps2Task, NULL, &attr) == NULL) {
        printf("[GyroExample] Failed to create GyroTask!\n");
    }
   
    osThreadAttr_t attr1;
    attr1.name = "IMAGECntrolDemo";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 1024 * 5; // 堆栈大小为1024 stack size 1024 * 5
    attr1.priority = 25; // 优先级25
    if (osThreadNew((osThreadFunc_t)image, NULL, &attr1) == NULL) {
        printf("[image] Failed to create GyroTask!\n");
    }
    else {
        printf("[image] succeeded to create GyroTask!\n");
    }
    
}

APP_FEATURE_INIT(ps2ControlTask);