// client.h
#ifndef WIFICONNECTION_CLIENT_H
#define WIFICONNECTION_CLIENT_H

int WifiSendIint(void);
int WifiSendRead(int cfd, char *buf);
int WifiSendClose(int cfd);
#endif