#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "mqtt.h"
#include "sel_uart.h"

union HexToFloat {
	unsigned int hex;
	float f;
};

typedef struct {
	uint8_t Effect_Flag;
	uint8_t Month;
	uint8_t Day;
	uint8_t Hours;
	uint8_t Minutes;
	char Longitude_Direction;
	char Latitude_Direction;
	double Longitude;
	double Latitude;
    double Hearding;

} Position_Struct;

extern Position_Struct Position_Analyse,Position_Analyse_Net;
extern unsigned char Longitude_Latitude_Hearding_Buff[4];
extern char Sel_Send_Buff[25];

extern char buffer1[50];
extern char buffer2[50];
extern char buffer3[50];

extern MQTTClient client;
extern char send_data[256];
extern uint8_t Net_recv_Init_Flag;
extern uint8_t GPS_recv_Flag;

float hex_array_to_float(unsigned char hex_array[4]) {
	union HexToFloat converter;
	// 将四个十六进制数合并成一个32位整数
	converter.hex = (hex_array[0] << 24) | (hex_array[1] << 16) | (hex_array[2] << 8) | hex_array[3];
	return converter.f;
}

void Uart_Position_Requste(uint8_t *Buff) {
	Position_Analyse.Effect_Flag = *(Buff + 4);
	Position_Analyse.Month = *(Buff + 8);
	Position_Analyse.Day = *(Buff + 10);
	Position_Analyse.Hours = *(Buff + 12) + 8;
	Position_Analyse.Minutes = *(Buff + 14);
	Position_Analyse.Longitude_Direction = *(Buff + 18);
	Position_Analyse.Latitude_Direction = *(Buff + 24);
	Longitude_Latitude_Hearding_Buff[0] = *(Buff + 19);
	Longitude_Latitude_Hearding_Buff[1] = *(Buff + 20);
	Longitude_Latitude_Hearding_Buff[2] = *(Buff + 21);
	Longitude_Latitude_Hearding_Buff[3] = *(Buff + 22);
	Position_Analyse.Longitude = hex_array_to_float(Longitude_Latitude_Hearding_Buff);
	Longitude_Latitude_Hearding_Buff[0] = *(Buff + 25);
	Longitude_Latitude_Hearding_Buff[1] = *(Buff + 26);
	Longitude_Latitude_Hearding_Buff[2] = *(Buff + 27);
	Longitude_Latitude_Hearding_Buff[3] = *(Buff + 28);
	Position_Analyse.Latitude = hex_array_to_float(Longitude_Latitude_Hearding_Buff);
    Longitude_Latitude_Hearding_Buff[0] = *(Buff + 33);
	Longitude_Latitude_Hearding_Buff[1] = *(Buff + 34);
	Longitude_Latitude_Hearding_Buff[2] = *(Buff + 35);
	Longitude_Latitude_Hearding_Buff[3] = *(Buff + 36);
	Position_Analyse.Hearding = hex_array_to_float(Longitude_Latitude_Hearding_Buff);
}


void Uart_Position_Print(const void *buffer)
{
    uint8_t *buff = (uint8_t *)buffer;
    Uart_Position_Requste(buff);

	osal_printk("月份%d\r\n", Position_Analyse.Month);//调试输出
    sprintf(Sel_Send_Buff,"page0.t0.txt=\"%d\"\xff\xff\xff\xff\xff\xff",Position_Analyse.Month);//转存
    sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));//串口
    osDelay(10);
	osal_printk("天数%d\r\n", Position_Analyse.Day);
    sprintf(Sel_Send_Buff,"page0.t1.txt=\"%d\"\xff\xff\xff\xff\xff\xff",Position_Analyse.Day);
    sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    osDelay(10);
	osal_printk("小时%d\r\n", Position_Analyse.Hours);
    sprintf(Sel_Send_Buff,"page0.t2.txt=\"%d\"\xff\xff\xff\xff\xff\xff",Position_Analyse.Hours);
    sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    osDelay(10);
	osal_printk("分钟%d\r\n", Position_Analyse.Minutes);
    sprintf(Sel_Send_Buff,"page0.t3.txt=\"%d\"\xff\xff\xff\xff\xff\xff",Position_Analyse.Minutes);
    sle_uart_client_send_data((uint8_t*)Sel_Send_Buff,strlen(Sel_Send_Buff));
    osDelay(10);

	osal_printk("经度方向%c\r\n", Position_Analyse.Latitude_Direction);//经度方向
	osal_printk("纬度方向%c\r\n", Position_Analyse.Longitude_Direction);//纬度方向
    // uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Position_Analyse.Latitude_Direction,strlen(Position_Analyse.Latitude_Direction), 50);
    // uapi_uart_write(CONFIG_UART_BUS_ID,(uint8_t*)Position_Analyse.Longitude_Direction,strlen(Position_Analyse.Longitude_Direction), 50);  
    
    snprintf(buffer1, sizeof(buffer1), "%.6f", Position_Analyse.Latitude);//经度
    osal_printk("经度: %s\n", buffer1);
    snprintf(buffer2, sizeof(buffer2), "%.6f", Position_Analyse.Longitude);//纬度
    osal_printk("纬度: %s\n", buffer2);
    snprintf(buffer3, sizeof(buffer3), "%.6f", Position_Analyse.Hearding);//对地航向
    osal_printk("对地航向: %s\n", buffer3);

    sprintf(send_data,
        "{"
        "\"services\": ["
            "{"
            "\"service_id\": \"stm32\","
            "\"properties\": {"
                "\"Latitude\": %s"
                "\"Longitude\": %s"
            "}"
            "}"
        "]"
        "}",buffer1,buffer2);
        if(Net_recv_Init_Flag==1)//&&Net_recv_Flag==0)
        {
            osal_printk("Publishi to Net\r\n");
            publish(client,"$oc/devices/685e17b3d582f200183589d3_dev1/sys/properties/report",send_data);
            osal_msleep(1000);
            // while(Net_recv_Flag!=1)
            // osal_msleep(10);
            // Net_recv_set_Flag=1;
        }
        GPS_recv_Flag=1;
}