#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "common.h"
#include "sle_uart_server.h"
#include "los_memory.h"



uint8_t Checksum(uint8_t *data, uint8_t length) 
{
    uint8_t sum = 0;
    for (int i = 0; i < length; i++) 
  	{
        sum += data[i];
    }
    return sum;
}

void SendSensorDataBatch(Slave_ID id, SensorDataItem *items, uint8_t itemCount)
{
    if (itemCount == 0 || itemCount > 5) {
        return;
    }
    // 计算所需内存大小：header + items[] + checksum + endByte
    size_t totalsize = sizeof(SensorDataPacket_Header) + itemCount * sizeof(SensorDataItem) + 2;
    // 分配内存
    uint8_t *buf = osal_kmalloc(totalsize, 0);
    if (!buf) {
        return;
    }
    // 强制转换为结构体指针
    SensorDataPacket_Header *packet = (SensorDataPacket_Header *)buf;
    // 填充头部
    packet->startByte1 = PACKET_START_BYTE1;
    packet->startByte2 = PACKET_START_BYTE2;
    packet->itemCount = itemCount;
    packet->deviceId = id;
    // 填充数据项
    memcpy(packet->items, items, itemCount * sizeof(SensorDataItem));
    // 填充尾部（checksum + endByte）
    uint8_t *tail = buf + sizeof(SensorDataPacket_Header) + itemCount * sizeof(SensorDataItem);
    uint8_t *checksum = tail;
    uint8_t *endByte = tail + 1;
    *checksum = Checksum(buf, totalsize - 2); // 校验不包括自己和 endByte
    *endByte = PACKET_END_BYTE;
    // 发送数据包
    sle_uart_server_send_report_by_handle(buf, totalsize) ;
    osal_kfree(buf);
    
}

SensorDataPacket_Header* ParseSensorDataHeader(const uint8_t *data, size_t len)
{
    // 检查最小长度是否满足协议头大小
    if (len < sizeof(SensorDataPacket_Header)) {
        return NULL;
    }

    SensorDataPacket_Header *header = (SensorDataPacket_Header *)data;

    if (header->startByte1 != PACKET_START_BYTE1 || header->startByte2 != PACKET_START_BYTE2) {
        return NULL;
    }

    // 验证设备ID是否合法（可选）
    if (header->deviceId != Slave1_Anfang && header->deviceId != Slave2_Sleep) {
        return NULL;
    }
    if(header->startByte1!=PACKET_START_BYTE1||header->startByte2!=PACKET_START_BYTE2)
    {
        return NULL;
    }
    // 返回解析后的头部指针
    return header;
}

