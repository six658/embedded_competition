#include "adxl345.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include <string.h>
#include <unistd.h>
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include <sys/time.h> // for gettimeofday()

struct timeval start, end; //计时

void SDA_OUT(void)
{
    GpioSetDir(IIC_SDA_PORT, WIFI_IOT_GPIO_DIR_OUT);
    //IoSetPull(IIC_SDA_PORT, WIFI_IOT_IO_PULL_NONE);
}

void SDA_IN(void)
{
    IoSetFunc(IIC_SDA_PORT, IIC_SDA_FUNC);
    GpioSetDir(IIC_SDA_PORT, WIFI_IOT_GPIO_DIR_IN);
}

void IIC_Start(void)
{
    SDA_OUT(); //sda线输出
    GpioSetOutputVal(IIC_SDA_PORT, 1);
    GpioSetOutputVal(IIC_SCL_PORT, 1);
    usleep(5);
    GpioSetOutputVal(IIC_SDA_PORT, 0); //START:when CLK is high,DATA change form high to low
    usleep(6);
    GpioSetOutputVal(IIC_SCL_PORT, 0); //钳住I2C总线，准备发送或接收数据
}

void IIC_Stop(void)
{
    SDA_OUT(); //sda线输出
    GpioSetOutputVal(IIC_SCL_PORT, 0);
    GpioSetOutputVal(IIC_SDA_PORT, 0); //STOP:when CLK is high DATA change form low to high
    GpioSetOutputVal(IIC_SCL_PORT, 1);
    usleep(6);
    GpioSetOutputVal(IIC_SDA_PORT, 1); //发送I2C总线结束信号
    usleep(6);
}

uint8_t IIC_Wait_Ack(void)
{
    uint8_t tempTime = 0;
    WifiIotGpioValue IntputVal = {0};
    SDA_IN(); //SDA设置为输入
    GpioSetOutputVal(IIC_SDA_PORT, 1);
    usleep(1);
    GpioSetOutputVal(IIC_SCL_PORT, 1);
    usleep(1);
    GpioGetInputVal(IIC_SDA_READ, &IntputVal);
    while (IntputVal)
    {
        tempTime++;
        if (tempTime > 250)
        {
            IIC_Stop();
            return 1;
        }
        GpioGetInputVal(IIC_SDA_READ, &IntputVal);
    }
    GpioSetOutputVal(IIC_SCL_PORT, 0); //时钟输出0
    return 0;
}

void IIC_Ack(void)
{
    GpioSetOutputVal(IIC_SCL_PORT, 0);
    SDA_OUT();
    GpioSetOutputVal(IIC_SDA_PORT, 0);
    usleep(2);
    GpioSetOutputVal(IIC_SCL_PORT, 1);
    usleep(5);
    GpioSetOutputVal(IIC_SCL_PORT, 0);
}

void IIC_NAck(void)
{
    GpioSetOutputVal(IIC_SCL_PORT, 0);
    SDA_OUT();
    GpioSetOutputVal(IIC_SDA_PORT, 1);
    usleep(2);
    GpioSetOutputVal(IIC_SCL_PORT, 1);
    usleep(5);
    GpioSetOutputVal(IIC_SCL_PORT, 0);
}

void IIC_Send_Byte(uint8_t txd)
{
    uint8_t t;
    SDA_OUT();
    GpioSetOutputVal(IIC_SCL_PORT, 0); //拉低时钟开始数据传输
    for (t = 0; t < 8; t++)
    {
        if ((txd & 0x80) > 0) //0x80  1000 0000
            GpioSetOutputVal(IIC_SDA_PORT, 1);
        else
            GpioSetOutputVal(IIC_SDA_PORT, 0);
        txd <<= 1;
        usleep(2); //对TEA5767这三个延时都是必须的
        GpioSetOutputVal(IIC_SCL_PORT, 1);
        usleep(2);
        GpioSetOutputVal(IIC_SCL_PORT, 0);
        usleep(2);
    }
}

uint8_t IIC_Read_Byte(uint8_t ack)
{
    uint8_t i, receive = 0;
    WifiIotGpioValue IntputVal = {0};
    SDA_IN(); //SDA设置为输入
    // gettimeofday(&end, NULL);
    // printf("SDA_IN:%d.%d\n", end.tv_sec, end.tv_usec);
    for (i = 0; i < 8; i++)
    {
        GpioSetOutputVal(IIC_SCL_PORT, 0);
        usleep(2);
        GpioSetOutputVal(IIC_SCL_PORT, 1);
        receive <<= 1;
        GpioGetInputVal(IIC_SDA_READ, &IntputVal);
        if (IntputVal)
            receive++;
        usleep(1);
    }
    // gettimeofday(&end, NULL);
    // printf("IIC_Read_Byte_for:%d.%d\n", end.tv_sec, end.tv_usec);
    if (!ack)
        IIC_NAck(); //发送nACK
    else
        IIC_Ack(); //发送ACK
    // gettimeofday(&end, NULL);
    // printf("if:%d.%d\n", end.tv_sec, end.tv_usec);
    return receive;
}

//初始化ADXL345.
//返回值:0,初始化成功;1,初始化失败.
uint8_t ADXL345_Init(void)
{
    IoSetFunc(IIC_SCL_PORT, IIC_SCL_FUNC);
    IOSetDriverStrength(WIFI_IOT_GPIO_IDX_6, WIFI_IOT_IO_DRIVER_STRENGTH_1);
    GpioSetDir(WIFI_IOT_GPIO_IDX_6, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(IIC_SDA_PORT, IIC_SDA_FUNC);
    IOSetDriverStrength(WIFI_IOT_GPIO_IDX_5, WIFI_IOT_IO_DRIVER_STRENGTH_1);
    GpioSetDir(WIFI_IOT_GPIO_IDX_5, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_6, 1);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_5, 1);
    uint8_t t = ADXL345_RD_Reg(DEVICE_ID);
    if (t == 0XE5) //读取器件ID
    {
        ADXL345_WR_Reg(DATA_FORMAT, 0X2B); //低电平中断输出,13位全分辨率,输出数据右对齐,16g量程
        ADXL345_WR_Reg(BW_RATE, 0x0A);     //数据输出速度为100Hz
        ADXL345_WR_Reg(POWER_CTL, 0x28);   //链接使能,测量模式
        ADXL345_WR_Reg(INT_ENABLE, 0x00);  //不使用中断
        ADXL345_WR_Reg(OFSX, 0x00);
        ADXL345_WR_Reg(OFSY, 0x00);
        ADXL345_WR_Reg(OFSZ, 0x00);
        return 0;
    }
    else
        printf("%x\n", t);
    return 1;
}

//写ADXL345寄存器
//addr:寄存器地址
//val:要写入的值
//返回值:无
void ADXL345_WR_Reg(uint8_t addr, uint8_t val)
{
    IIC_Start();
    IIC_Send_Byte(ADXL_WRITE); //发送写器件指令
    IIC_Wait_Ack();
    IIC_Send_Byte(addr); //发送寄存器地址
    IIC_Wait_Ack();
    IIC_Send_Byte(val); //发送值
    IIC_Wait_Ack();
    IIC_Stop(); //产生一个停止条件
}

//读ADXL345寄存器
//addr:寄存器地址
//返回值:读到的值
uint8_t ADXL345_RD_Reg(uint8_t addr)
{
    uint8_t temp = 0;
    IIC_Start();
    IIC_Send_Byte(ADXL_WRITE); //发送写器件指令
    temp = IIC_Wait_Ack();
    IIC_Send_Byte(addr); //发送寄存器地址
    temp = IIC_Wait_Ack();
    IIC_Start();              //重新启动
    IIC_Send_Byte(ADXL_READ); //发送读器件指令
    temp = IIC_Wait_Ack();
    temp = IIC_Read_Byte(0); //读取一个字节,不继续再读,发送NAK
    IIC_Stop();              //产生一个停止条件
    return temp;             //返回读到的值
}

//读取ADXL的平均值
//x,y,z:读取10次后取平均值
void ADXL345_RD_Avval(short *x, short *y, short *z)
{
    short tx = 0, ty = 0, tz = 0;
    uint8_t i;
    for (i = 0; i < 10; i++)
    {
        ADXL345_RD_XYZ(x, y, z);
        usleep(1000);
        tx += (short)*x;
        ty += (short)*y;
        tz += (short)*z;
    }
    *x = tx / 10;
    *y = ty / 10;
    *z = tz / 10;
}

//读取3个轴的数据
//x,y,z:读取到的数据
void ADXL345_RD_XYZ(short *x, short *y, short *z)
{
    // gettimeofday(&start, NULL);
    // printf("Start:%d.%d\n", start.tv_sec, start.tv_usec);
    uint8_t buf[6];
    uint8_t i;
    IIC_Start();
    // gettimeofday(&end, NULL);
    // printf("IIC_Start:%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Send_Byte(ADXL_WRITE); //发送写器件指令
    // gettimeofday(&end, NULL);
    // printf("IIC_Send_Byte(ADXL_WRITE):%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Wait_Ack();
    // gettimeofday(&end, NULL);
    // printf("IIC_Wait_Ack:%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Send_Byte(0x32); //发送寄存器地址(数据缓存的起始地址为0X32)
    // gettimeofday(&end, NULL);
    // printf("IIC_Send_Byte:%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Wait_Ack();
    // gettimeofday(&end, NULL);
    // printf("IIC_Wait_Ack:%d.%d\n", end.tv_sec, end.tv_usec);

    IIC_Start(); //重新启动
    // gettimeofday(&end, NULL);
    // printf("IIC_Start:%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Send_Byte(ADXL_READ); //发送读器件指令
    // gettimeofday(&end, NULL);
    // printf("IIC_Send_Byte(ADXL_READ):%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Wait_Ack();
    // gettimeofday(&end, NULL);
    // printf("IIC_Wait_Ack:%d.%d\n", end.tv_sec, end.tv_usec);
    for (i = 0; i < 6; i++)
    {
        if (i == 5)
            buf[i] = IIC_Read_Byte(0); //读取一个字节,不继续再读,发送NACK
        else
            buf[i] = IIC_Read_Byte(1); //读取一个字节,继续读,发送ACK
    }
    // gettimeofday(&end, NULL);
    // printf("for:%d.%d\n", end.tv_sec, end.tv_usec);
    IIC_Stop(); //产生一个停止条件
    // gettimeofday(&end, NULL);
    // printf("IIC_Stop:%d.%d\n", end.tv_sec, end.tv_usec);
    *x = (short)(((uint16_t)buf[1] << 8) + buf[0]);
    *y = (short)(((uint16_t)buf[3] << 8) + buf[2]);
    *z = (short)(((uint16_t)buf[5] << 8) + buf[4]);
}

//自动校准
//xval,yval,zval:x,y,z轴的校准值
void ADXL345_AUTO_Adjust(short *xval, short *yval, short *zval)
{
    short tx, ty, tz;
    uint8_t i;
    short offx = 0, offy = 0, offz = 0;
    ADXL345_WR_Reg(POWER_CTL, 0x00); //先进入休眠模式.
    osDelay(100);
    ADXL345_WR_Reg(DATA_FORMAT, 0X2B); //低电平中断输出,13位全分辨率,输出数据右对齐,16g量程
    ADXL345_WR_Reg(BW_RATE, 0x0A);     //数据输出速度为100Hz
    ADXL345_WR_Reg(POWER_CTL, 0x28);   //链接使能,测量模式
    ADXL345_WR_Reg(INT_ENABLE, 0x00);  //不使用中断

    ADXL345_WR_Reg(OFSX, 0x00);
    ADXL345_WR_Reg(OFSY, 0x00);
    ADXL345_WR_Reg(OFSZ, 0x00);
    osDelay(12);
    for (i = 0; i < 10; i++)
    {
        ADXL345_RD_Avval(&tx, &ty, &tz);
        offx += tx;
        offy += ty;
        offz += tz;
    }
    offx /= 10;
    offy /= 10;
    offz /= 10;
    *xval = -offx / 4;
    *yval = -offy / 4;
    *zval = -(offz - 256) / 4;
    ADXL345_WR_Reg(OFSX, *xval);
    ADXL345_WR_Reg(OFSY, *yval);
    ADXL345_WR_Reg(OFSZ, *zval);
}

//读取ADXL345的数据times次,再取平均
//x,y,z:读到的数据
//times:读取多少次
void ADXL345_Read_Average(short *x, short *y, short *z, uint8_t times)
{
    uint8_t i;
    short tx, ty, tz;
    *x = 0;
    *y = 0;
    *z = 0;
    if (times) //读取次数不为0
    {
        for (i = 0; i < times; i++) //连续读取times次
        {
            ADXL345_RD_XYZ(&tx, &ty, &tz);
            // gettimeofday(&end, NULL);
            // printf("ADXL345_RD_XYZ(&tx, &ty, &tz):%d.%d\n", end.tv_sec, end.tv_usec);
            *x += tx;
            *y += ty;
            *z += tz;
            usleep(5000);
            // gettimeofday(&end, NULL);
            // printf("usleep(5000):%d.%d\n", end.tv_sec, end.tv_usec);
        }
        *x /= times;
        *y /= times;
        *z /= times;
    }
}

//得到角度
//x,y,z:x,y,z方向的重力加速度分量(不需要单位,直接数值即可)
//dir:要获得的角度.0,与Z轴的角度;1,与X轴的角度;2,与Y轴的角度.
//返回值:角度值.单位0.1°.
//res得到的是弧度值，需要将其转换为角度值也就是*180/3.14
short ADXL345_Get_Angle(float x, float y, float z, uint8_t dir)
{
    float temp;
    float res = 0;
    switch (dir)
    {
    case 0: //与自然Z轴的角度
        temp = sqrt((x * x + y * y)) / z;
        res = atan(temp);
        break;
    case 1: //与自然X轴的角度
        temp = x / sqrt((y * y + z * z));
        res = atan(temp);
        break;
    case 2: //与自然Y轴的角度
        temp = y / sqrt((x * x + z * z));
        res = atan(temp);
        break;
    }
    return res * 180 / 3.14;
}

void data_pros() //数据处理函数
{
    short x, y, z;
    static int i = 0;
    //	short xang, yang, zang;
    ADXL345_Read_Average(&x, &y, &z, 1); //读取x,y,z 3个方向的加速度值 总共10次
    // gettimeofday(&end, NULL);
    // printf("ADXL345_Read_Average:%d.%d\n", end.tv_sec, end.tv_usec);
    //		if(x>200||x<-200||y>200||y<-200||z>500||z<0)					if(x>190||x<-190||y>190||y<-190||z>500||z<0)
    //		{
    //			int i;
    //			while(1)
    //			{
    //				i++;
    //				if(i%20==0)
    //				{
    //					beep=!beep;
    //				}
    //				delay_us(10);
    //			}
    //		}
    // if (i == 0)
    // {
    //     ADXL345_AUTO_Adjust(&x, &y, &z);
    //     i = 1;
    // }
    printf("x:%d\r\n", x);
    // GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    // usleep(10000);
    // GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
    printf("y:%d\r\n", y);
    // GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    // usleep(10000);
    // GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
    printf("z:%d\r\n", z - 250);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);
    usleep(100000);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);
    //	xang=ADXL345_Get_Angle(x,y,z,1);//算出与自然X轴的角度
    //	yang=ADXL345_Get_Angle(x,y,z,2);//算出与自然y轴的角度
    //	zang=ADXL345_Get_Angle(x,y,z,0);//算出与自然z轴的角度
}

void ADXL345_task(void)
{
    uint8_t rebuf[10];
    char *data = "adxl\n";
    // while (ADXL345_Init())
    // {
    //     printf("ADXL345 Error!\r\n");
    //     osDelay(10);
    // }
    // printf("ADXL345 OK!\r\n");
    printf("start\n", data);
    while (1)
    {

        //UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, strlen(data));
        //data_pros();
        if (UartRead(WIFI_IOT_UART_IDX_1, rebuf, 10))
            printf("%s\n", rebuf);
        else
            printf("%s\n", data);
        if (strstr((const char *)rebuf, "F"))
        {
            UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)ADXL345_FALL_ORDER, strlen(ADXL345_FALL_ORDER));
        }
        osDelay(10);
    }
}