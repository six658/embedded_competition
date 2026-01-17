#ifndef __YS_DEMO_H
#define __YS_DEMO_H

#define UDP_RECV_LEN (255)
#define UDP_TASK_STACKSIZE  10 * 1024
#define UDP_TASK_PRIOR 27
#define UDP_TASK_NAME "UDP_demo"


#define INVAILD_SOCKET          (-1)
#define FREE_CPU_TIME_20MS      (20)
#define INVALID_VALUE           "202.202.202.202"

#define WECHAT_MSG_LIGHT_ON     "_light_on"
#define WECHAT_MSG_LIGHT_OFF    "_light_off"
#define DEVICE_MSG_LIGHT_ON     "device_light_on"
#define DEVICE_MSG_LIGHT_OFF    "device_light_off"
#define WECHAT_MSG_UNLOAD_PAGE  "UnoladPage"
#define RECV_DATA_FLAG_OTHER    (2)
#define HOST_PORT               (5566)
#define DEVICE_PORT             (6655)

#define IOT_UART_IDX_1  (1)
#define IOT_UART_IDX_2  (2)
#define STACK_SIZE   (1024)
#define DELAY_US     (100000)

typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
}FunctionCallback;


void DeviceConfigInit(hi_gpio_value val);
int  DeviceMsgCallback(FnMsgCallBack msgCallBack);
void WeChatControlDeviceMsg(hi_gpio_value val);
int  UdpTransportInit(struct sockaddr_in serAddr, struct sockaddr_in remoteAddr);
void wei_app(int sServer,char recvData[], struct sockaddr_in remoteAddr, int addrLen);
void sendcmd(unsigned char cmd[5]);
void usr_uart_config(void);
void JY901_read(void);
void ASRPOR_read(void);

#endif