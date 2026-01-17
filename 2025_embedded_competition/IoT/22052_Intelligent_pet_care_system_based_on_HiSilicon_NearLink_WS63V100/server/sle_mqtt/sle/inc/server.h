#ifndef SERVER_H
#define SERVER_H

#include "sle_ssap_server.h"


#define SLE_UUID_SERVER_SERVICE 0xABCD


#define SLE_UUID_SERVER_NTF_REPORT 0x1122


#define SLE_UUID_SERVER_PROPERTY 0x3344

int sle_connect(const char *arg);
void mqtt_on(void);
void mqtt_off(void);

#endif
