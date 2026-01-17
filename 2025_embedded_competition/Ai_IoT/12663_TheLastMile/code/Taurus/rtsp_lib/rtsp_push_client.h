#ifndef __RTSP_PUSH_CLIENT_H__
#define __RTSP_PUSH_CLIENT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

#include "comm.h"
#include "rtsp_demo.h"
#include "rtsp_msg.h"
#include "rtp_enc.h"
#include "queue.h"
#include "stream_queue.h"
#include "utils.h"
#include "../jeep_car/CarUtil.h"

#ifdef __WIN32__
#include <mstcpip.h>
#define MSG_DONTWAIT 0
#define SK_EAGAIN   (WSAEWOULDBLOCK)
#define SK_EINTR    (WSAEINTR)
typedef int SOCKLEN;
#define SK_EINPROGRESS  WSAEWOULDBLOCK
#define SK_EWOULDBLOCK  WSAEWOULDBLOCK
#define SK_EAGAIN       WSAEWOULDBLOCK
#endif

#ifdef __LINUX__
#include <fcntl.h>
#include <netinet/tcp.h>
#define SOCKET_ERROR    (-1)
#define INVALID_SOCKET  (-1)
#define SK_EAGAIN   (EAGAIN)
#define SK_EINTR    (EINTR)
#define closesocket(x)  close(x)
typedef int SOCKET;
typedef socklen_t SOCKLEN;
#define SK_EINPROGRESS  EINPROGRESS
#define SK_EWOULDBLOCK  EWOULDBLOCK
#define SK_EAGAIN       EAGAIN
#endif 

// 状态机状态定义
typedef enum {
    S_INIT,          	// 初始状态
    S_CONNECTING,    	// 正在连接服务器
    S_OPTIONS_SENT,  	// 已发送OPTIONS请求
    S_ANNOUNCE_SENT, 	// 已发送ANNOUNCE请求
    S_SETUP_VIDEO_SENT, // 已发送视频SETUP请求
#ifdef AUDIO_SEND_ON
	S_SETUP_AUDIO_SENT, // 已发送音频SETUP请求
#endif
	S_RECORD_SENT,   	// 已发送RECORD请求
    S_RECORDING,     	// 正在推流
    S_TEARDOWN_SENT, 	// 已发送TEARDOWN
    S_FINISHED,      	// 推流完成
    S_ERROR          	// 错误状态
} PushClientState;

// 触发事件定义
typedef enum {
    E_START_CONNECT,   // 开始连接
    E_CONNECT_OK,      // 连接成功
    E_CONNECT_FAIL,    // 连接失败
    E_OPTIONS_OK,      // OPTIONS成功
    E_OPTIONS_FAIL,    // OPTIONS失败
    E_ANNOUNCE_OK,     // ANNOUNCE成功  
    E_ANNOUNCE_FAIL,   // ANNOUNCE失败
    E_SETUP_OK,        // SETUP成功
    E_SETUP_FAIL,      // SETUP失败
    E_RECORD_OK,       // RECORD成功
    E_RECORD_FAIL,     // RECORD失败
    E_TEARDOWN_OK,     // TEARDOWN成功
    E_GENERIC_ERROR,    // 通用错误
	E_NO_EVENT
} PushClientEvent;

// 状态转移条目
typedef struct {
    PushClientState cur_state;
    PushClientEvent event;
    PushClientState next_state;
    void (*action)(void*); // 状态转移时执行的动作
} StateTransition;

typedef struct _rtp_connection
{
	int is_over_tcp;
	SOCKET tcp_sockfd; //if is_over_tcp=1. rtsp socket
	int tcp_interleaved[2];//if is_over_tcp=1. [0] is rtp interleaved, [1] is rtcp interleaved
    SOCKET udp_sockfd[2]; //if is_over_tcp=0. [0] is rtp socket, [1] is rtcp socket
	uint16_t udp_localport[2]; //if is_over_tcp=0. [0] is rtp local port, [1] is rtcp local port
	uint16_t udp_peerport[2]; //if is_over_tcp=0. [0] is rtp peer port, [1] is rtcp peer port
	struct in_addr peer_addr; //peer ipv4 addr
	int streamq_index;
	uint32_t ssrc;
	uint32_t rtcp_packet_count;
	uint32_t rtcp_octet_count;
	uint64_t rtcp_last_ts;
}rtp_connection_c;

//--- 2. Forward declare actions and context ---
struct RTSP_PushClient;
struct rtsp_session_c;
struct rtsp_server_connection;

/*定义了一个名为 rtsp_session_c_queue_head 的队列头结构，用于管理 rtsp_session_c 类型的元素*/
TAILQ_HEAD(rtsp_session_c_queue_head, rtsp_session_c);//rtsp_session_c_queue_head是队列的名称,rtsp_session_c是队列中元素的类型
TAILQ_HEAD(rtsp_server_connection_queue_head, rtsp_server_connection);

// RTSP推流客户端(摄像头)的全局状态信息
typedef struct RTSP_PushClient {
    // int local_sockfd;	                                    // 由于摄像头作为客户端,不需要监听socket
    struct rtsp_session_c_queue_head sessions_qhead;            // 会话队列
    struct rtsp_server_connection_queue_head connections_qhead; // 连接队列
}RTSP_PushClient;

// 这个会话是摄像头作为客户端主动向服务器推流使用
typedef struct rtsp_session_c
{
	char path[64]; // 存储 RTSP 流的路径，通常是一个 URL 路径，指向媒体资源
	int  vcodec_id;// 视频编解码器的 ID，用于表示视频流的编码方式（例如 H264, H265 等）
	int  acodec_id;// 音频编解码器的 ID，用于表示音频流的编码方式（例如 AAC, G726 等）
	// 视频编解码器的具体数据
	union {
		struct codec_data_h264 h264;// H264 编码数据结构
		struct codec_data_h265 h265;// H265 编码数据结构
	} vcodec_data;
	// 音频编解码器的具体数据
	union {
		struct codec_data_g726 g726;// G726 音频数据结构
		struct codec_data_aac aac;// AAC 音频数据结构
	} acodec_data;

	rtp_enc vrtpe;// 视频 RTP 编码结构
	rtp_enc artpe;// 音频 RTP 编码结构
	struct stream_queue *vstreamq;// 指向视频数据流的队列，用于存储视频数据包
	struct stream_queue *astreamq;// 指向音频数据流的队列，用于存储音频数据包

	uint64_t video_ntptime_of_zero_ts;// 视频流的时间戳起始时间
	uint64_t audio_ntptime_of_zero_ts;// 音频流的时间戳起始时间
	
	RTSP_PushClient *pc; // 指向RTSP推流客户端(摄像头)的全局状态信息
	struct rtsp_server_connection_queue_head connections_qhead;// 服务器连接队列头部
	TAILQ_ENTRY(rtsp_session_c) pc_entry;// 将该会话挂入 RTSP_PushClient 会话链表中
}rtsp_session_c;

// 摄像头与服务器之间的连接
typedef struct rtsp_server_connection
{
	// 状态管理
    PushClientState state;    // 当前状态
    PushClientEvent pending;  // 待处理事件
	int      sockfd;		   // 与服务器连接的socket文件描述符
    struct   sockaddr_in server_addr;// 执行connect时需要,这个很关键,存储了服务器端的所有关键信息(IP 端口)
    // char     *server_host;     // 服务器地址(这3个没有都行)
    // int      server_port;      // 服务器端口(这3个没有都行)
	struct in_addr peer_addr;  // peer ipv4 addr(这3个没有都行)

	unsigned long session_id;  // session id
	uint32_t cseq;

	char reqbuf[1024];
	int  reqlen;

	rtp_connection_c *vrtp;
	rtp_connection_c *artp;

	RTSP_PushClient *pc;      // 指向RTSP推流客户端(摄像头)的全局状态信息
	rtsp_session_c  *session;
	TAILQ_ENTRY(rtsp_server_connection) pc_entry;
	TAILQ_ENTRY(rtsp_server_connection) session_entry;
}rtsp_server_connection;

RTSP_PushClient* Create_Rtsp_Pc();
rtsp_session_c* create_rtsp_session_c(RTSP_PushClient* pc, const char *path, const char *sever_ip, int server_port);
int rtsp_push_client_run(RTSP_PushClient* pc);
int rtsp_client_tx_video (RTSP_PushClient* pc,rtsp_session_c* session, const uint8_t *frame, int len, uint64_t ts);
int rtsp_client_tx_audio (RTSP_PushClient* pc,rtsp_session_c* session, const uint8_t *frame, int len, uint64_t ts);
#ifdef __cplusplus
}
#endif
#endif