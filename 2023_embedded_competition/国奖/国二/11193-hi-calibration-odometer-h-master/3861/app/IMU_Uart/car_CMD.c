#include <stdio.h>
 
#include"car_CMD.h"

#include"im948_CMD.h"   //只取欧拉角 计算在四元数获得之后，因为4个数刷新 1个数稳定 计算位置增量

#include <math.h>
#include<sys/time.h>

#define IMU_Th_err 0.021    //IMU安装角度偏差1.2°
//计算异或校验值
unsigned char Xor_fun(unsigned char *dat, int size)
{
	int i = 0;
	unsigned char res= dat[i];
	for(i=0;i<size-1;i++)
	{
		//dat[i+1] = dat[i+1] ^ dat[i];
		res = res ^ dat[i+1];
	}
	return res;
}
 
#ifdef __carDebug
void carDbp_U8_buf(const char *sBeginInfo, const char *sEndInfo,
                const char *sFormat,
                const unsigned char *Buf, unsigned int Len)
{
    int i;
    if (sBeginInfo)
    {
        carDbp("%s", sBeginInfo);
    }
    for (i = 0; i < Len; i++)
    {
        carDbp(sFormat, Buf[i]);
    }
    if (sEndInfo)
    {
        carDbp("%s", sEndInfo);
    }
}
#endif
unsigned char CheckSum(unsigned char *Buf,unsigned char Len)
{
	unsigned char i =0;
	unsigned char sum =0;
	unsigned char checksum =0;
	for(i=0; i<Len; i++)
		{sum += *Buf++;}
	checksum = sum &0xff;
	return checksum;
}
void pkg_change()
{
    static unsigned char CS=0; // 校验和
    static unsigned char i=0;
    static unsigned char RxIndex=0;

    static unsigned char buf[5+CmdPacketMaxDatSizeRx]; // 接收包缓存
    #define cmdBegin1    buf[0]  // 起始码
    #define cmdAddress1  buf[1]  // 通信地址
    #define cmdLen1      buf[2]  // 长度
    #define cmdDat1     &buf[3]  // 数据体
    #define cmdCS1       buf[3+cmdLen1] // 校验和
    #define cmdEnd1      buf[4+cmdLen1] // 结束码
    unsigned char byte;

    g_buf_for_3516[2] = 0x1b;   //自行扩充6位装原始里程计数据,长度加6字节
    g_buf_for_3516[5] =  0x80;   //原始里程计功能标识 0x8000
    g_buf_for_3516[25+6] = CmdPacket_End;

    for (int j =0 ; j<=31;j++)
    {   
        byte = g_buf_for_3516[j];
        CS += byte; // 边收数据边计算校验码，校验码为地址码开始(包含地址码)到校验码之前的数据的和
        switch (RxIndex)
        {
        case 0: // 起始码
            if (byte == CmdPacket_Begin)
            {
                i = 0;
                buf[i++] = CmdPacket_Begin;
                CS = 0; // 下个字节开始计算校验码
                RxIndex = 1;
            }
            break;
        case 1: // 数据体的地址码
            buf[i++] = byte;
            if (byte == 255)
            { // 255是广播地址，模块作为从机，它的地址不可会出现255
                RxIndex = 0;
                break;
            }
            RxIndex++;

            break;
        case 2: // 数据体的长度
            buf[i++] = byte;
            if ((byte > CmdPacketMaxDatSizeRx) || (byte == 0))
            { // 长度无效
                RxIndex = 0;
                break;
            }
            RxIndex++;

            break;
        case 3: // 获取数据体的数据
            buf[i++] = byte;

            if (i >= cmdLen1+3)
            { // 已收完数据体
                RxIndex++;

            }
            break;
        case 4: // 对比 效验码
            //printf("CS1 = %u\n" ,CS);
            CS -= byte;
            byte = CheckSum(&g_buf_for_3516[1],23+6);
            g_buf_for_3516[j] = byte;
            //printf("CS2 = %u\n" ,CS);
            //printf("buf_for_3516[j] = %u\n" ,g_buf_for_3516[j]);
            if (CS == byte)
            {// 校验正确
                buf[i++] = byte;
                RxIndex++;
            }
            else
            {// 校验失败
                RxIndex = 0;
                printf("failed!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
            }
            break;
        case 5: // 结束码
            RxIndex = 0;
            if (byte == CmdPacket_End)
            {// 捕获到完整包
                buf[i++] = byte;
                {// 地址匹配，是目标设备发来的数据 才处理
                    Dbp_U8_buf("数据: ", "\r\n",
                            "%02X ",
                            buf, i);
                    return ;
                }
            }
            break;
        default:
            RxIndex = 0;
            break;
        }

        
    }
    
}
signed int ox = 0;         //x y 坐标  在串口程序发给3516
signed int oy = 0;         //
signed int fake_z = (signed short)(1.7*1000.0f);      //高度待测
int send_to_3516 = 0;
int pause_copy_buf = 0;
float deltaT = 0.;
float time_last = 0.;
struct timeval  time_now;
//计算x,y坐标增量  累积到里程计
void calcu_xy(signed int Vl,signed int Vr)
{

    //oy = oy + (signed int)(cos(g_th_xy+ IMU_Th_err)*deltaT * (Vl+Vr)/2);
    //ox = ox + (-(signed int)(sin(g_th_xy+ IMU_Th_err)*deltaT * (Vl+Vr)/2));
    oy = oy + (signed int)(cos(g_th_xy+ IMU_Th_err)*deltaT * (25./66.*Vl+41./66.*Vr));
    ox = ox + (-(signed int)(sin(g_th_xy+ IMU_Th_err)*deltaT * (25./66.*Vl+41./66.*Vr)));
    printf("now odom is x = %d  y = %d  th = %f detT = %f\n ",ox,oy,180*(g_th_xy+ IMU_Th_err)/3.1416,deltaT);
    /*一共16位2进制  最多到±65.536 m*/
    g_buf_for_3516[18] = (unsigned char)ox&0xff; 
    g_buf_for_3516[19] = (unsigned char)(ox>>8)&0xff;
    g_buf_for_3516[20] = (unsigned char)oy&0xff; 
    g_buf_for_3516[21] = (unsigned char)(oy>>8)&0xff;
    g_buf_for_3516[22] = (unsigned char)fake_z&0xff; 
    g_buf_for_3516[23] = (unsigned char)(fake_z>>8)&0xff;

    

}
signed int ox_wheel = 0;         //x y 坐标  在串口程序发给3516
signed int oy_wheel = 0;         //
float th_wheel = 0.;
void calcu_xy_wheel(signed int Vl,signed int Vr)
{

    //oy = oy + (signed int)(cos(g_th_xy+ IMU_Th_err)*deltaT * (Vl+Vr)/2);
    //ox = ox + (-(signed int)(sin(g_th_xy+ IMU_Th_err)*deltaT * (Vl+Vr)/2));
    th_wheel = th_wheel + (Vr - Vl)/(310.)*deltaT;
    oy_wheel = oy_wheel + (signed int)(cos(th_wheel)*deltaT * (25./66.*Vl+41./66.*Vr));
    ox_wheel = ox_wheel + (-(signed int)(sin(th_wheel)*deltaT * (25./66.*Vl+41./66.*Vr)));
    printf("now odom is x_wheel = %d  y_wheel = %d  th_wheel = %f detT = %f\n ",ox_wheel,oy_wheel,180*(th_wheel)/3.1416,deltaT);
    /*一共16位2进制  最多到±65.536 m*/
    g_buf_for_3516[24] = (unsigned char)ox_wheel&0xff; 
    g_buf_for_3516[25] = (unsigned char)(ox_wheel>>8)&0xff;
    g_buf_for_3516[26] = (unsigned char)oy_wheel&0xff; 
    g_buf_for_3516[27] = (unsigned char)(oy_wheel>>8)&0xff;
    g_buf_for_3516[28] = (unsigned char)fake_z&0xff; 
    g_buf_for_3516[29] = (unsigned char)(fake_z>>8)&0xff;
    

}
static void car_RxUnpack(unsigned char *buf, unsigned char DLen)
{
    unsigned short ctl;
    unsigned char L;
    unsigned char tmpU8;
    unsigned short tmpU16;
    unsigned int tmpU32;
    signed int  VM1, VM2, VM3, VM4;

    switch (buf[0])
    {
        /*
        线速度单位为：mm/s；
        转向角度单位为：1 度；
        角速度单位为：0.01rad/s；
        电压单位为：0.1V；
        Pitch/ Roll/Yaw : 0.01°
        */
    case 0x03: // 电机转速      发过来之前已经 speed = _encoder * 20 * 3.1416 * 125  / 432; //125mm轮胎直径  432编码器线数   20Hz编码器获取方波的频率
        {
            
            L =1; 
            VM1 = (signed int)(((signed int)buf[L]<<8) | buf[L+1]) ; L += 2; if(VM1 >= 0X8000) VM1 = -(VM1 - 0X8000); carDbp("\twM1: %d\r\n", VM1);  //
            VM2 = (signed int)(((signed int)buf[L]<<8) | buf[L+1]) ; L += 2; //carDbp("\twM2: %d\r\n", VM2); // 电机2转速
            VM3 = (signed int)(((signed int)buf[L]<<8) | buf[L+1]) ; L += 2; //carDbp("\twM3: %d\r\n", VM3); // 电机3转速
            VM4 = (signed int)(((signed int)buf[L]<<8) | buf[L+1]) ; L += 2; if(VM4 >= 0X8000) VM4 = -(VM4 - 0X8000); carDbp("\twM4: %d\r\n", VM4); // 电机4转速 
           
            
            
            gettimeofday( &time_now, NULL );
            if (time_last != (float)0.)     //这里浮点数比较会出错吗
            {
                deltaT = time_now.tv_sec + 0.000001*time_now.tv_usec  -  time_last ;
                pause_copy_buf = 1;
                calcu_xy(VM1,VM4);
                calcu_xy_wheel(VM1,VM4);
                pkg_change();
                send_to_3516 = 1;
                
            }
            time_last = time_now.tv_sec + 0.000001*time_now.tv_usec;
           
        }
        break;
    

        default:
            break;
    }

}


unsigned char Car_GetPkt(unsigned char byte)
{
    static unsigned char Xor=0; // 异或
    static unsigned char i=0;
    static unsigned char RxIndex=0;

    static unsigned char buf[3+CarPacketMaxDatSizeRx]; // 接收包缓存
    #define cmdBegin    buf[0]  // 起始码
    #define cmdLen      buf[1]  // 长度
    #define cmdDat     &buf[2]  // 数据体
    #define cmdXor       buf[2+cmdLen] // 校验和
 

    switch (RxIndex)
    {
    case 0: // 起始码
        if (byte == CarPacket_Begin)
        {
            i = 0;
            buf[i++] = CarPacket_Begin;
            RxIndex = 1;
        }
        break;
    case 1: // 数据体的长度
        buf[i++] = byte;
        if ((byte > CarPacketMaxDatSizeRx) || (byte == 0))
        { // 长度无效
            RxIndex = 0;
            break;
        }
        RxIndex++;
        break;
    case 2: // 获取数据体的数据
        buf[i++] = byte;
        if (i >= cmdLen+2)
        { // 已收完数据体
            RxIndex++;
        }
        break;
    case 3: // 对比 效验码
        RxIndex = 0;
        Xor = Xor_fun(&buf[2],cmdLen);
        if (Xor == byte)
        {// 校验正确
            buf[i++] = byte;
            //carDbp_U8_buf("rx: ", "\r\n",
            //               "%02X ",
            //               buf, i);
            car_RxUnpack(&buf[2], i-3); // 处理数据包的数据体
            return 1;
        }
        else
        {// 校验失败
            printf("计算的Xor = %02x\n" ,Xor);
            printf("收到的Xor = %02x\n" ,byte);
        }
        break;
    default:
        RxIndex = 0;
        break;
    }

    return 0;
}