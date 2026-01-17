#ifndef SERIAL_H
#define SERIAL_H

void Serial_init();
void Serial_SendByte(uint8_t _Byte);
void Serial_SendString(char* _string,int n);

#endif