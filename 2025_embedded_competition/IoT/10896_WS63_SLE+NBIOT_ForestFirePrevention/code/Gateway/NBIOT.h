#ifndef __NBIOT_H
#define __NBIOT_H

extern char NBIOT_USART_Buff[1024];
extern unsigned char NBIOT_USART_Len;

void NBIOT_Serial_Init(void);
void NBIOT_Serial_SendByte(unsigned char Byte);
void NBIOT_Serial_SendString(char *String);
void NBIOT_USART_Data_Memset(void);
int Contains_substring(const char *main_string, const char *substring);
int NBIOT_Cmd(const char *str, const char *res, unsigned int timeout_ms);
int NBIOT_QMTCONN_Cmd(unsigned char *sb, unsigned char *cp, unsigned char *key, unsigned int Dms);
int NBIOT_QMTSUB_Cmd(unsigned char *dz, unsigned int Dms);
int NBIOT_QMTCLOSE_Cmd(unsigned int Dms);
char NBIOT_Init(void);
int NBIOT_Get(const char *res1, const char *res2);
void NBIOT_OneJson_Float_Send(unsigned int id, char *name, float value);
void NBIOT_OneJson_UInt_Send(unsigned int id, char *name, unsigned int value);

#endif