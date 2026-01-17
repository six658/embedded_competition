#ifndef __MY_PTZ_H__
#define __MY_PTZ_H__

#if __cplusplus
extern "C" {
#endif

typedef struct
{
    int date_length;
    char data_type;
    char data_cmd;
    char data_content[3];
}Data_Struct;

int Device_Init(int sockfd);
int PTZ_Control(int sockfd);
int Device_Uninit(int sockfd);

#ifdef __cplusplus
}
#endif

#endif
