#ifndef UART2_H
#define UART2_H



extern uint8_t longitude_bytes[8];  // 经度的字节表示
extern uint8_t latitude_bytes[8];   // 纬度的字节表示

#define FLOAT_SIZE sizeof(double)  // 双精度浮点数大小
#define GPS_PACKET_SIZE (2 * FLOAT_SIZE)  // 打包后的大小（经度 + 纬度）
extern uint8_t gps_packet[GPS_PACKET_SIZE];  // 打包后的GPS数据

uint32_t uart2_send_buff(uint8_t *str, uint16_t len);
void uart2_init(void);
void ec800_Call_Phone(void);
void ec800_send_msg(void);
void uart2_recv_GPS_Data(void);
void GPS_Info(void);
#endif