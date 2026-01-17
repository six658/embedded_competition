#include "uart_CMD.h"

unsigned char targetDeviceAddress=255;

#ifdef __Debug
void Dbp_U8_buf(const char *sBeginInfo, const char *sEndInfo,
                const char *sFormat,
                const unsigned char *Buf, unsigned int Len)
{
    int i;
    if (sBeginInfo)
    {
        Dbp("%s", sBeginInfo);
    }
    for (i = 0; i < Len; i++)
    {
        Dbp(sFormat, Buf[i]);
    }
    if (sEndInfo)
    {
        Dbp("%s", sEndInfo);
    }
}
#endif
// 计算和校验的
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
float goal_x=0;
float goal_y=0;
float goal_z=0;
static void Cmd_RxUnpack(unsigned char *buf, unsigned char DLen)
{
    unsigned short ctl;
    unsigned char L;
    unsigned char tmpU8;
    unsigned short tmpU16;
    unsigned int tmpU32;
    float  tmpX, tmpY, tmpZ, tmpAbs;

    switch (buf[0])
    {
    case 0x11: // 获取订阅的功能数据 回复或主动上报
        {
            
            ctl = ((unsigned short)buf[2] << 8) | buf[1];// 字节[2-1] 为功能订阅标识，指示当前订阅了哪些功能
             Dbp("\t subscribe tag: 0x%04X\r\n", ctl);
            Dbp("\t ms: %u\r\n", (unsigned int)(((unsigned int)buf[6]<<24) | ((unsigned int)buf[5]<<16) | ((unsigned int)buf[4]<<8) | ((unsigned int)buf[3]<<0))); // 字节[6-3] 为模块开机后的时间戳(单位ms)

            L =7; // 从第7字节开始根据 订阅标识tag来解析剩下的数据

            if ((ctl & 0x0020) != 0)
            {// 四元素 wxyz 使用时需*scaleQuat
                tmpAbs = (signed short)(((signed short)buf[L+1]<<8) | buf[L]) * scaleQuat; L += 2; Dbp("\tw: %.3f\r\n", tmpAbs); // w
                tmpX =   (signed short)(((signed short)buf[L+1]<<8) | buf[L]) * scaleQuat; L += 2; Dbp("\tx: %.3f\r\n", tmpX); // x
                tmpY =   (signed short)(((signed short)buf[L+1]<<8) | buf[L]) * scaleQuat; L += 2; Dbp("\ty: %.3f\r\n", tmpY); // y
                tmpZ =   (signed short)(((signed short)buf[L+1]<<8) | buf[L]) * scaleQuat; L += 2; Dbp("\tz: %.3f\r\n", tmpZ); // z

            }
            if ((ctl & 0x0080) != 0)
            {// xyz 空间位移 单位mm 转为 m
                tmpX = (signed short)(((signed short)buf[L+1]<<8) | buf[L]) / 1000.0f; L += 2; Dbp("\toffsetX: %.3f\r\n", tmpX); // x坐标
                tmpY = (signed short)(((signed short)buf[L+1]<<8) | buf[L]) / 1000.0f; L += 2; Dbp("\toffsetY: %.3f\r\n", tmpY); // y坐标
                tmpZ = (signed short)(((signed short)buf[L+1]<<8) | buf[L]) / 1000.0f; L += 2; Dbp("\toffsetZ: %.3f\r\n", tmpZ); // z坐标
                goal_x = tmpX * 1000.0f;  //转为mm
                goal_y = tmpY * 1000.0f;
                goal_z = tmpZ * 1000.0f;
            }
           

        }
        break;
    

        default:
            break;
    }

}

/**
 * 用于捕获数据包, 用户只需把接收到的每字节数据传入该函数即可
 * @param byte 传入接收到的每字节数据
 * @return unsigned char 1=接收到完整数据包, 0未获取到完整数据包
 */
unsigned char Cmd_GetPkt(unsigned char byte)
{
    static unsigned char CS=0; // 校验和
    static unsigned char i=0;
    static unsigned char RxIndex=0;

    static unsigned char buf[5+CmdPacketMaxDatSizeRx]; // 接收包缓存
    #define cmdBegin    buf[0]  // 起始码
    #define cmdAddress  buf[1]  // 通信地址
    #define cmdLen      buf[2]  // 长度
    #define cmdDat     &buf[3]  // 数据体
    #define cmdCS       buf[3+cmdLen] // 校验和
    #define cmdEnd      buf[4+cmdLen] // 结束码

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
        if (i >= cmdLen+3)
        { // 已收完数据体
            RxIndex++;
        }
        break;
    case 4: // 对比 效验码
        //printf("before CS -= byte; CS = %u\n" ,CS);
        //printf("byteS           = %u\n" ,byte);
        CS -= byte;
        //printf("after CS -= byte; CS = %u\n" ,CS);
        if (CS == byte)
        {// 校验正确
            buf[i++] = byte;
            RxIndex++;
        }
        else
        {// 校验失败
            RxIndex = 0;
        }
        break;
    case 5: // 结束码
        RxIndex = 0;
        if (byte == CmdPacket_End)
        {// 捕获到完整包
            buf[i++] = byte;
            if ((targetDeviceAddress == cmdAddress) || (targetDeviceAddress == 255))
            {// 地址匹配，是目标设备发来的数据 才处理
                Dbp_U8_buf("rx: ", "\r\n",
                           "%02X ",
                           buf, i);
                Cmd_RxUnpack(&buf[3], i-5); // 处理数据包的数据体
                return 1;
            }
        }
        break;
    default:
        RxIndex = 0;
        break;
    }

    return 0;
}