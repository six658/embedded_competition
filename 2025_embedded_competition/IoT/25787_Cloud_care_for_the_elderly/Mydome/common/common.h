#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define PACKET_START_BYTE1 (0x2C)
#define PACKET_START_BYTE2 (0x12)
#define PACKET_END_BYTE (0x5B)
typedef enum{
  Slave1_Anfang,
  Slave2_Sleep
}Slave_ID;

typedef enum{ 
  Mq2,
  Mq7,
  Body_Act,
  Hr,
  Breathe,
  Sleep_time,
  Bed_Act
}Data_Type;
#pragma pack(1)
// 单个传感器数据项
typedef struct {
    Data_Type dataType;
    int32_t value; 
} SensorDataItem;
#pragma pack()
// 批量数据包结构体

#pragma pack(1)
typedef struct {
    uint8_t startByte1;      // 起始标志 0x2C
    uint8_t startByte2;      // 起始标志 0x12
    Slave_ID deviceId;        
    uint8_t itemCount;       // 数据项数量
    SensorDataItem items[];
} SensorDataPacket_Header;


#pragma pack()



void SendSensorDataBatch(Slave_ID id,SensorDataItem *items, uint8_t itemCount);
SensorDataPacket_Header* ParseSensorDataHeader(const uint8_t *data, size_t len);
#endif 