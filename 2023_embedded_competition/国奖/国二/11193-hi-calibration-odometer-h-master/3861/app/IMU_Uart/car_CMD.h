
#ifndef _car_CMD_h
#define _car_CMD_h



#define CarPacket_Begin  0xFD   // 起始码
#define CarPacketMaxDatSizeRx 50  // 模块发来的   数据包的数据体最大长度

#define TIRE_SPACE 310      //轮胎间距


unsigned char Xor_fun(unsigned char *dat, int size);

unsigned char Car_GetPkt(unsigned char byte);

// ===============================调试信息开关====================================
    #define __carDebug  // 使用调试口输出调试信息,不使用调试信息屏蔽本句即可
    #ifdef __carDebug
        #define carDbp(fmt, args...)  printf(fmt, ##args) // 若需要使用调试信息, 用户对接Dbp函数名即可
        extern void carDbp_U8_buf(const char *sBeginInfo, const char *sEndInfo, const char *sFormat, const unsigned char *Buf, unsigned int Len);
    #else
        #define carDbp(fmt, args...)
        #define carDbp_U8_buf(sBeginInfo, sEndInfo, sFormat, Buf, Len)
    #endif


extern int send_to_3516;
extern int pause_copy_buf;
#endif