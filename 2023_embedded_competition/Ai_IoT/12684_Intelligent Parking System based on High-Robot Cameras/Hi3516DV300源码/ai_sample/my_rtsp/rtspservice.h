#ifndef _RTSP_H
#define _RTSP_H
#include "rtsputils.h"

#if __cplusplus
extern "C" {
#endif

#define RTSP_DEBUG 1
#define RTP_DEFAULT_PORT 5004

void PrefsInit();
void RTP_port_pool_init(int port);
void CallBackNotifyRtspExit(char s8IsExit);
void *ThreadRtsp(void *pArgs);
int rtsp_server(RTSP_buffer *rtsp);
void IntHandl(int i);
void UpdateSps(unsigned char *data,int len);
void UpdatePps(unsigned char *data,int len);
void EventLoop(int s32MainFd);

#ifdef __cplusplus
}
#endif
#endif /* _RTSP_H */
