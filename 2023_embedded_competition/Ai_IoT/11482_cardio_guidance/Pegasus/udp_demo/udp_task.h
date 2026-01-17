#ifndef _UDP_TASK_H
#define _UDP_TASK_H

void UDPTransport(int mode);

int UdpTransportInit(struct sockaddr_in serAddr, struct sockaddr_in remoteAddr);

#endif