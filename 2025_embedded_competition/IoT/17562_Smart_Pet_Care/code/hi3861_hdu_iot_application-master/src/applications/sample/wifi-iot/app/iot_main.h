#ifndef IOT_MAIN_H
#define IOT_MAIN_H

typedef void  (*FnMsgCallBack)(int qos, char *topic, char *payload);

void IoTMain(void);
int IoTSetMsgCallback(FnMsgCallBack msgCallback);
int IotSendMsg(int qos, char *topic, char *payload);

#endif