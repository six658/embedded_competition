#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "rtsp_push_client.h"


static int sk_errno (void)
{
#ifdef __WIN32__
    return WSAGetLastError();
#endif
#ifdef __LINUX__
    return (errno);
#endif
}

static const char *sk_strerror (int err)
{
#ifdef __WIN32__
    static char serr_code_buf[24];
    sprintf(serr_code_buf, "WSAE-%d", err);
    return serr_code_buf;
#endif
#ifdef __LINUX__
    return strerror(err);
#endif
}

#define RTP_MAX_PKTSIZ	((1500-42)/4*4)
#define VRTP_MAX_NBPKTS	(300)
#define ARTP_MAX_NBPKTS	(1)
#define VRTP_PT_ID		(96)
#define ARTP_PT_ID		(97)

// 前向声明各动作
static void act_connect_server(void *ctx);
static void act_send_options(void *ctx);
static void act_handle_error(void *ctx);
static void act_send_announce(void *ctx);
static void act_send_setup(void *ctx);
static void act_send_record(void *ctx);
static void act_start_streaming(void *ctx);
static void act_send_teardown(void *ctx);
static void act_cleanup_resources(void *ctx);

/*-- 状态转移表 --*/
// 跳过OPTIONS
static StateTransition transition_table[] = {
    // 初始连接流程
    {S_INIT,          E_START_CONNECT, S_CONNECTING,     act_connect_server},
    {S_CONNECTING,    E_CONNECT_OK,    S_ANNOUNCE_SENT,  act_send_announce},
    {S_CONNECTING,    E_CONNECT_FAIL,  S_ERROR,          act_handle_error},
    // ANNOUNCE处理
    {S_ANNOUNCE_SENT, E_ANNOUNCE_OK,   S_SETUP_VIDEO_SENT, act_send_setup},
    {S_ANNOUNCE_SENT, E_ANNOUNCE_FAIL, S_ERROR,            act_handle_error},
#ifndef AUDIO_SEND_ON // 只有视频
	// 视频SETUP处理
    {S_SETUP_VIDEO_SENT,    E_SETUP_OK,      S_RECORD_SENT,   act_send_record},
    {S_SETUP_VIDEO_SENT,    E_SETUP_FAIL,    S_ERROR,         act_handle_error},
#else                 // 视频 + 音频
    // 视频SETUP处理
    {S_SETUP_VIDEO_SENT, E_SETUP_OK,   S_SETUP_AUDIO_SENT, act_send_setup},
    {S_SETUP_VIDEO_SENT, E_SETUP_FAIL, S_ERROR,         act_handle_error},
    // 音频SETUP处理
    {S_SETUP_AUDIO_SENT, E_SETUP_OK,   S_RECORD_SENT,   act_send_record},
    {S_SETUP_AUDIO_SENT, E_SETUP_FAIL, S_ERROR,         act_handle_error},
#endif
    // RECORD处理
    {S_RECORD_SENT,   E_RECORD_OK,     S_RECORDING,     act_start_streaming},
    {S_RECORD_SENT,   E_RECORD_FAIL,   S_ERROR,         act_handle_error},
	// 推流过程
    {S_RECORDING,     E_RECORD_OK,     S_RECORDING,     NULL}, // 继续推流
    {S_RECORDING,     E_RECORD_FAIL,   S_TEARDOWN_SENT, act_send_teardown},
    {S_RECORDING,     E_GENERIC_ERROR, S_ERROR,         act_handle_error},
    // 终止流程
    {S_ERROR,         E_TEARDOWN_OK,   S_FINISHED,      act_cleanup_resources},
    {S_TEARDOWN_SENT, E_TEARDOWN_OK,   S_FINISHED,      act_cleanup_resources},
    {S_TEARDOWN_SENT, E_GENERIC_ERROR, S_FINISHED,      act_cleanup_resources}  // 即使出错也进入FINISHED状态
};
static const size_t n_trans = sizeof(transition_table)/sizeof(transition_table[0]);
// 状态/事件转字符串
const char *state_to_str(PushClientState s)
{
#ifndef AUDIO_SEND_ON // 只有视频
    static const char *names[] = {
        "S_INIT", "S_CONNECTING", "S_OPTIONS_SENT", "S_ANNOUNCE_SENT",
        "S_SETUP_VIDEO_SENT", "S_RECORD_SENT", "S_RECORDING", "S_TEARDOWN_SENT", "S_FINISHED", "S_ERROR"
    };
#else                 // 视频 + 音频
    static const char *names[] = {
        "S_INIT", "S_CONNECTING", "S_OPTIONS_SENT", "S_ANNOUNCE_SENT",
        "S_SETUP_VIDEO_SENT", "S_SETUP_AUDIO_SENT","S_RECORD_SENT", "S_RECORDING", 
        "S_TEARDOWN_SENT", "S_FINISHED", "S_ERROR"
    };
#endif
    return (s <= S_ERROR) ? names[s] : "UNKNOWN_STATE";
}
const char *event_to_str(PushClientEvent e)
{
    static const char *names[] = {
        "E_START_CONNECT", "E_CONNECT_OK", "E_CONNECT_FAIL",
        "E_OPTIONS_OK", "E_OPTIONS_FAIL", "E_ANNOUNCE_OK", "E_ANNOUNCE_FAIL",
        "E_SETUP_OK", "E_SETUP_FAIL", "E_RECORD_OK", "E_RECORD_FAIL",
        "E_TEARDOWN_OK", "E_GENERIC_ERROR", "E_NO_EVENT"
    };
    return (e <= E_NO_EVENT) ? names[e] : "UNKNOWN_EVENT";
}
// 查找匹配项
// static StateTransition *find_transition(PushClientState state, PushClientEvent event) 
// {
//     for (size_t i = 0; i < n_trans; i++) {
//         if (transition_table[i].cur_state == state && 
//             transition_table[i].event == event)
//             return &transition_table[i];
//     }
//     return NULL;
// }

static StateTransition *find_transition(PushClientState s, PushClientEvent e) 
{
    // info("Finding transition for state=%s, event=%s in %zu entries\n", state_to_str(s), event_to_str(e), n_trans);
    
    for (size_t i = 0; i < n_trans; i++) {
        if (transition_table[i].cur_state == s && transition_table[i].event == e) {
            // info("Found at index %zu: %s -> %s via %s\n", i, state_to_str(transition_table[i].cur_state),state_to_str(transition_table[i].next_state),event_to_str(transition_table[i].event));
            return &transition_table[i];
        }
    }
    
    err("No transition found!\n");
    return NULL;
}

// 创建RTP连接结构
static rtp_connection_c *create_rtp_connection(void)
{
    rtp_connection_c *rtp = (rtp_connection_c *)calloc(1, sizeof(rtp_connection_c));
    if (!rtp) {
        err("Failed to allocate RTP connection structure\n");
        return NULL;
    }
    return rtp;
}

// 状态码转字符串
const char *rtsp_status_code_to_str(uint32_t code)
{
    static struct {
        uint32_t code;
        const char *str;
    } status_map[] = {
        {200, "OK"},
        {400, "Bad Request"},
        {404, "Not Found"},
        {500, "Internal Server Error"},
        {454, "Session Not Found"},
        {459, "Aggregate Operation Not Allowed"},
        {461, "Unsupported Transport"}
    };
    
    for (size_t i = 0; i < sizeof(status_map)/sizeof(status_map[0]); ++i) {
        if (status_map[i].code == code) {
            return status_map[i].str;
        }
    }
    return "Unknown Status";
}

// 生成SDP描述
static void generate_sdp(rtsp_session_c *sess, char *buf, size_t size)
{
#ifndef AUDIO_SEND_ON
    /* 纯视频 */
    snprintf(buf, size,
        "v=0\r\n"
        "o=- %llu %llu IN IP4 0.0.0.0\r\n"
        "s=Stream\r\n"
        "c=IN IP4 0.0.0.0\r\n"
        "t=0 0\r\n"
        "m=video 0 RTP/AVP %d\r\n"
        "a=rtpmap:%d H264/90000\r\n"             // 添加这行！
        "a=fmtp:%d profile-level-id=42e01e\r\n"  // 添加H264参数
        "a=control:track0\r\n",
        (unsigned long long)time(NULL),
        (unsigned long long)time(NULL),
        VRTP_PT_ID,VRTP_PT_ID,VRTP_PT_ID
    );
#else
    /* 视频 + 音频 */
    snprintf(buf, size,
        "v=0\r\n"
        "o=- 0 0 IN IP4 127.0.0.1\r\n"
        "s=Stream Session\r\n"
        "c=IN IP4 0.0.0.0\r\n"
        "t=0 0\r\n"
        "m=video 0 RTP/AVP %d\r\n"
        "a=rtpmap:%d H264/90000\r\n"             // 添加这行！
        "a=fmtp:%d packetization-mode=1;profile-level-id=42e01e\r\n"  // 添加H264参数
        "a=control:track0\r\n"
        "m=audio 0 RTP/AVP %d\r\n"               // 添加音频媒体行
        "a=rtpmap:%d MPEG4-GENERIC/48000/1\r\n"  // AAC 48kHz
        "a=fmtp:%d streamtype=5; profile-level-id=1; mode=AAC-hbr; "
        // "config=1190; sizeLength=13; indexLength=3; indexDeltaLength=3;\r\n"  // 双声道
        "config=1188; sizeLength=13; indexLength=3; indexDeltaLength=3;\r\n"     // 单声道
        "a=control:track1\r\n",
        //(unsigned long long)time(NULL),
        //(unsigned long long)time(NULL),
        VRTP_PT_ID,VRTP_PT_ID,VRTP_PT_ID,
        ARTP_PT_ID,ARTP_PT_ID,ARTP_PT_ID
    );
#endif
}



static struct RTSP_PushClient* __alloc_pc (void)
{
	RTSP_PushClient* pc = (RTSP_PushClient*) calloc(1, sizeof(RTSP_PushClient));
	if (NULL == pc) {
		err("alloc memory for RTSP_PushClient failed!\n");
		return NULL;
	}
	TAILQ_INIT(&pc->sessions_qhead);
	TAILQ_INIT(&pc->connections_qhead);
	return pc;
}

static rtsp_session_c *__alloc_session (RTSP_PushClient* pc)
{
	rtsp_session_c *s = (rtsp_session_c*) calloc(1, sizeof(rtsp_session_c));
	if (NULL == s) {
		err("alloc memory for rtsp_session_c failed\n");
		return NULL;
	}

	s->pc = pc;
	TAILQ_INIT(&s->connections_qhead);
	TAILQ_INSERT_TAIL(&pc->sessions_qhead, s, pc_entry);
	return s;
}

static int rtsp_set_socket_with_server (int sockfd)
{
    int ret;

#ifdef __WIN32__
		unsigned long nonblocked = 1;
		int sndbufsiz = 1024 * 512;
		int keepalive = 1;
		struct tcp_keepalive alive_in, alive_out;
		unsigned long alive_retlen;
		struct linger ling;

		ret = ioctlsocket(sockfd, FIONBIO, &nonblocked);
		if (ret == SOCKET_ERROR) {
			warn("ioctlsocket FIONBIO failed: %s\n", sk_strerror(sk_errno()));
		}

		ret = setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, (const char*)&sndbufsiz, sizeof(sndbufsiz));
		if (ret == SOCKET_ERROR) {
			warn("setsockopt SO_SNDBUF failed: %s\n", sk_strerror(sk_errno()));
		}

		ret = setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, (const char*)&keepalive, sizeof(keepalive));
		if (ret == SOCKET_ERROR) {
			warn("setsockopt setsockopt SO_KEEPALIVE failed: %s\n", sk_strerror(sk_errno()));
		}

		alive_in.onoff = TRUE;
		alive_in.keepalivetime = 60000;
		alive_in.keepaliveinterval = 30000;
		ret = WSAIoctl(sockfd, SIO_KEEPALIVE_VALS, &alive_in, sizeof(alive_in), 
			&alive_out, sizeof(alive_out), &alive_retlen, NULL, NULL);
		if (ret == SOCKET_ERROR) {
			warn("WSAIoctl SIO_KEEPALIVE_VALS failed: %s\n", sk_strerror(sk_errno()));
		}

		memset(&ling, 0, sizeof(ling));
		ling.l_onoff = 1;
		ling.l_linger = 0;
		ret = setsockopt(sockfd, SOL_SOCKET, SO_LINGER, (const char*)&ling, sizeof(ling)); //resolve too many TCP CLOSE_WAIT
		if (ret == SOCKET_ERROR) {
			warn("setsockopt SO_LINGER failed: %s\n", sk_strerror(sk_errno()));
		}
#endif

#ifdef __LINUX__
    int sndbufsiz = 1024 * 512;
    int keepalive = 1;
    int keepidle = 60;
    int keepinterval = 3;
    int keepcount = 5;
    struct linger ling;

    ret = fcntl(sockfd, F_GETFL, 0);
    if (ret < 0) {
        warn("fcntl F_GETFL failed: %s\n", strerror(errno));
    } else {
        ret |= O_NONBLOCK;
        ret = fcntl(sockfd, F_SETFL, ret);
        if (ret < 0) {
            warn("fcntl F_SETFL failed: %s\n", strerror(errno));
        }
    }

    ret = setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, (const char*)&sndbufsiz, sizeof(sndbufsiz));
    if (ret == SOCKET_ERROR) {
        warn("setsockopt SO_SNDBUF failed: %s\n", sk_strerror(sk_errno()));
    }

    ret = setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, (const char*)&keepalive, sizeof(keepalive));
    if (ret == SOCKET_ERROR) {
        warn("setsockopt SO_KEEPALIVE failed: %s\n", sk_strerror(sk_errno()));
    }

    ret = setsockopt(sockfd, SOL_TCP, TCP_KEEPIDLE, (const char*)&keepidle, sizeof(keepidle));
    if (ret == SOCKET_ERROR) {
        warn("setsockopt TCP_KEEPIDLE failed: %s\n", sk_strerror(sk_errno()));
    }

    ret = setsockopt(sockfd, SOL_TCP, TCP_KEEPINTVL, (const char*)&keepinterval, sizeof(keepinterval));
    if (ret == SOCKET_ERROR) {
        warn("setsockopt TCP_KEEPINTVL failed: %s\n", sk_strerror(sk_errno()));
    }

    ret = setsockopt(sockfd, SOL_TCP, TCP_KEEPCNT, (const char*)&keepcount, sizeof(keepcount));
    if (ret == SOCKET_ERROR) {
        warn("setsockopt TCP_KEEPCNT failed: %s\n", sk_strerror(sk_errno()));
    }

    memset(&ling, 0, sizeof(ling));
    ling.l_onoff = 1;
    ling.l_linger = 0;
    ret = setsockopt(sockfd, SOL_SOCKET, SO_LINGER, (const char*)&ling, sizeof(ling)); //resolve too many TCP CLOSE_WAIT
    if (ret == SOCKET_ERROR) {
        warn("setsockopt SO_LINGER failed: %s\n", sk_strerror(sk_errno()));
    }
#endif
	return 0;
}

static void __server_connection_bind_session (rtsp_server_connection* cc, rtsp_session_c* s)
{
	if (cc->session == NULL) {
		cc->session = s;
		TAILQ_INSERT_TAIL(&s->connections_qhead, cc, session_entry);
	}
}

static rtsp_server_connection* __alloc_server_connection (RTSP_PushClient* pc)
{
	rtsp_server_connection* cc = (rtsp_server_connection*) calloc(1, sizeof(rtsp_server_connection));
	if (NULL == cc) {
		err("alloc memory for rtsp_server_connection failed\n");
		return NULL;
	}

	cc->pc = pc;
	TAILQ_INSERT_TAIL(&pc->connections_qhead, cc, pc_entry);
	return cc;
}

int rtsp_set_video_c (rtsp_session_c* session, int codec_id, const uint8_t *codec_data, int data_len)
{
	rtsp_session_c* s = (rtsp_session_c*)session;
	if (!s || (s->vcodec_id != RTSP_CODEC_ID_NONE && s->vcodec_id != codec_id))
		return -1;
	
	switch (codec_id) 
    {
        case RTSP_CODEC_ID_VIDEO_H264:
        case RTSP_CODEC_ID_VIDEO_H265:
		    break;
        default:
            err("not supported codec_id %d for video\n", codec_id);
            return -1;
	}

	s->vcodec_id = codec_id;
	s->vrtpe.pt = VRTP_PT_ID;
	s->vrtpe.seq = 0;
	s->vrtpe.ssrc = 0;
	s->vrtpe.sample_rate = 90000;
	memset(&s->vcodec_data, 0, sizeof(s->vcodec_data));

	if (codec_data && data_len > 0) {
		switch (codec_id) {
		case RTSP_CODEC_ID_VIDEO_H264:
			if (rtsp_codec_data_parse_from_user_h264(codec_data, data_len, &s->vcodec_data.h264) <= 0) {
				warn("parse codec_data failed\n");
				break;
			}
			break;
		case RTSP_CODEC_ID_VIDEO_H265:
			if (rtsp_codec_data_parse_from_user_h265(codec_data, data_len, &s->vcodec_data.h265) <= 0) {
				warn("parse codec_data failed\n");
				break;
			}
			break;
		}
	}
	/*为RTSP会话分配并初始化一个视频流队列。
	​通过计算RTP数据包的最大有效负载大小，并根据需要的最大数据包数量，
	调用streamq_alloc函数分配足够的内存来存储数据包的长度信息和内容。
	​这种内存布局优化了数据访问效率，减少了内存分配次数*/
	if (!s->vstreamq) {
		s->vstreamq = streamq_alloc(RTP_MAX_PKTSIZ, VRTP_MAX_NBPKTS * 2 + 1);
		if (!s->vstreamq) {
			err("alloc memory for video rtp queue failed\n");
			s->vcodec_id = RTSP_CODEC_ID_NONE;
			return -1;
		}
	}

	return 0;
}

int rtsp_set_audio_c (rtsp_session_c* session, int codec_id, const uint8_t *codec_data, int data_len)
{
	rtsp_session_c* s = (rtsp_session_c*)session;
	if (!s || (s->acodec_id != RTSP_CODEC_ID_NONE && s->acodec_id != codec_id))
		return -1;

	switch (codec_id) 
    {
        case RTSP_CODEC_ID_AUDIO_G711A:
        case RTSP_CODEC_ID_AUDIO_G711U:
        case RTSP_CODEC_ID_AUDIO_G726:
        case RTSP_CODEC_ID_AUDIO_AAC:
            break;
        default:
            err("not supported codec_id %d for audio\n", codec_id);
            return -1;
	}

	s->acodec_id = codec_id;
	s->artpe.pt = ARTP_PT_ID;
	s->artpe.seq = 0;
	s->artpe.ssrc = 0;
	s->artpe.sample_rate = 48000;
	memset(&s->acodec_data, 0, sizeof(s->acodec_data));

	if (codec_data && data_len > 0) {
		switch (codec_id) 
        {
            case RTSP_CODEC_ID_AUDIO_G726:
                if (rtsp_codec_data_parse_from_user_g726(codec_data, data_len, &s->acodec_data.g726) <= 0) {
                    warn("parse codec_data failed\n");
                    break;
                }
            break;

            case RTSP_CODEC_ID_AUDIO_AAC:
                if (rtsp_codec_data_parse_from_user_aac(codec_data, data_len, &s->acodec_data.aac) <= 0) {
                    warn("parse codec_data failed\n");
                    break;
                }
                s->artpe.sample_rate = s->acodec_data.aac.sample_rate;
            break;
		}
	}
	/*为RTSP会话分配并初始化一个音频流队列。
	​通过计算RTP数据包的最大有效负载大小，并根据需要的最大数据包数量，
	调用streamq_alloc函数分配足够的内存来存储数据包的长度信息和内容。
	​这种内存布局优化了数据访问效率，减少了内存分配次数*/
	if (!s->astreamq) {
		s->astreamq = streamq_alloc(RTP_MAX_PKTSIZ, ARTP_MAX_NBPKTS * 2 + 1);
		if (!s->astreamq) {
			err("alloc memory for audio rtp queue failed\n");
			s->acodec_id = RTSP_CODEC_ID_NONE;
			return -1;
		}
	}

	return 0;
}

static int rtsp_path_match (const char *main_path, const char *full_path)
{
	char path0[64] = {0};
	char path1[64] = {0};

	strncpy(path0, main_path, sizeof(path0) - 2);
	strncpy(path1, full_path, sizeof(path1) - 2);

	if (path0[strlen(path0) - 1] != '/')
		strcat(path0, "/");
	if (path1[strlen(path1) - 1] != '/')
		strcat(path1, "/");

	if (strncmp(path0, path1, strlen(path0)))
		return 0;
	return 1;
}

rtsp_session_c* rtsp_new_session_c (RTSP_PushClient* pc, const char *path)
{
	rtsp_session_c* s = NULL;

	if (!pc || !path || strlen(path) == 0) {
		err("param invalid\n");
		goto fail;
	}

	TAILQ_FOREACH(s, &pc->sessions_qhead, pc_entry) {
		if (rtsp_path_match(s->path, path) || rtsp_path_match(path, s->path)) {
			err("path:%s (%s) is exist!!!\n", s->path, path);//如果匹配上了,则错误
			goto fail;
		}
	}

	s = __alloc_session(pc);
	if (NULL == s) {
		goto fail;
	}

	strncpy(s->path, path, sizeof(s->path) - 1);
	s->vcodec_id = RTSP_CODEC_ID_NONE;
	s->acodec_id = RTSP_CODEC_ID_NONE;

	dbg("add session path: %s\n", s->path);
	return s;
fail:
	if (s) {
		free(s);
	}
	return NULL;
}

// 创建RTSP推流客户端(摄像头)的全局状态管理句柄
RTSP_PushClient* Create_Rtsp_Pc()
{
    RTSP_PushClient* pc = NULL;

    pc = __alloc_pc();
    if (NULL == pc) {
        err("__alloc_pc failed\n");
		return NULL;
	}

    info("RTSP_PushClient create\n");
    EPT("RTSP_PushClient create\n");
    return pc;
}

static int __rtp_udp_local_setup (rtp_connection_c *rtp)
{
	int i, ret;

	for (i = 65536/4*3/2*2; i < 65536; i += 2) {
		SOCKET rtpsock, rtcpsock;
		struct sockaddr_in inaddr;
		uint16_t port;

		rtpsock = socket(AF_INET, SOCK_DGRAM, 0);
		if (rtpsock == INVALID_SOCKET) {
			err("create rtp socket failed: %s\n", sk_strerror(sk_errno()));
			return -1;
		}

		rtcpsock = socket(AF_INET, SOCK_DGRAM, 0);
		if (rtcpsock == INVALID_SOCKET) {
			err("create rtcp socket failed: %s\n", sk_strerror(sk_errno()));
			closesocket(rtpsock);
			return -1;
		}

		port = i;
		memset(&inaddr, 0, sizeof(inaddr));
		inaddr.sin_family = AF_INET;
		inaddr.sin_addr.s_addr = htonl(INADDR_ANY);
		inaddr.sin_port = htons(port);
		ret = bind(rtpsock, (struct sockaddr*)&inaddr, sizeof(inaddr));
		if (ret == SOCKET_ERROR) {
			closesocket(rtpsock);
			closesocket(rtcpsock);
			continue;
		}

		port = i + 1;
		memset(&inaddr, 0, sizeof(inaddr));
		inaddr.sin_family = AF_INET;
		inaddr.sin_addr.s_addr = htonl(INADDR_ANY);
		inaddr.sin_port = htons(port);
		ret = bind(rtcpsock, (struct sockaddr*)&inaddr, sizeof(inaddr));
		if (ret == SOCKET_ERROR) {
			closesocket(rtpsock);
			closesocket(rtcpsock);
			continue;
		}

#ifdef __WIN32__
		{
			unsigned long nonblocked = 1;
			ret = ioctlsocket(rtpsock, FIONBIO, &nonblocked);
			if (ret == SOCKET_ERROR) {
				warn("ioctlsocket FIONBIO failed: %s\n", sk_strerror(sk_errno()));
			}
			ret = ioctlsocket(rtcpsock, FIONBIO, &nonblocked);
			if (ret == SOCKET_ERROR) {
				warn("ioctlsocket FIONBIO failed: %s\n", sk_strerror(sk_errno()));
			}
		}
#endif
#ifdef __LINUX__
		ret = fcntl(rtpsock, F_GETFL, 0);
		if (ret < 0) {
			warn("fcntl F_GETFL failed: %s\n", strerror(errno));
		} else {
			ret |= O_NONBLOCK;
			ret = fcntl(rtpsock, F_SETFL, ret);
			if (ret < 0) {
				warn("fcntl F_SETFL failed: %s\n", strerror(errno));
			}
		}
		ret = fcntl(rtcpsock, F_GETFL, 0);
		if (ret < 0) {
			warn("fcntl F_GETFL failed: %s\n", strerror(errno));
		} else {
			ret |= O_NONBLOCK;
			ret = fcntl(rtcpsock, F_SETFL, ret);
			if (ret < 0) {
				warn("fcntl F_SETFL failed: %s\n", strerror(errno));
			}
		}
#endif
		rtp->is_over_tcp = 0;
		rtp->udp_sockfd[0] = rtpsock;
		rtp->udp_sockfd[1] = rtcpsock;
		rtp->udp_localport[0] = i;
		rtp->udp_localport[1] = i + 1;

		return 0;
	}

	err("not found free local port for rtp/rtcp\n");
	return -1;
}

// 建立与服务器连接的socket
static rtsp_server_connection* create_rtsp_server_connection(RTSP_PushClient* pc,const char *server_ip, int server_port)
{
	rtsp_server_connection* cc = NULL;

    cc = __alloc_server_connection(pc);
    if (cc == NULL) 
		return NULL;
    /* 填充基本字段（还没 connect） */
    cc->pc = pc;
    cc->state       = S_INIT;
    cc->pending     = E_NO_EVENT;  // 还没任何 Event
    cc->session     = NULL;
    cc->vrtp        = NULL;
    cc->artp        = NULL;
    /* 创建 TCP socket，并设置非阻塞、keepalive、缓冲区等 */
    cc->sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (cc->sockfd < 0) {
        err("socket() failed: %s\n", strerror(errno));
        goto fail;
    }
    /* 对非阻塞模式、sendbuffer、keepalive、linger 等做配置 */
    rtsp_set_socket_with_server(cc->sockfd);
    /* 填充 peer 地址结构,供后面connect使用 */
    memset(&cc->server_addr, 0, sizeof(cc->server_addr));
    cc->server_addr.sin_family = AF_INET;
    cc->server_addr.sin_port   = htons(server_port);// 服务器端口
    if (inet_aton(server_ip, &cc->server_addr.sin_addr) == 0) {
        warn("Invalid server_ip '%s', peer_addr unset\n", server_ip);
    }
    cc->peer_addr = cc->server_addr.sin_addr;  // 存储 IP 地址
    info("Prepared RTSP server connection for %s:%d (sockfd=%d)\n",server_ip, server_port, cc->sockfd);
    EPT("Prepared RTSP server connection for %s:%d (sockfd=%d)\n",server_ip, server_port, cc->sockfd);
	return cc;

fail:
    if (cc->sockfd >= 0)
        close(cc->sockfd);
    free(cc);
    return NULL;
}

// 创建rtsp会话,并且准备好与将要与服务器连接的socket信息(客户端主动向服务器推流使用)
rtsp_session_c* create_rtsp_session_c(RTSP_PushClient* pc, const char *path, const char *sever_ip, int server_port)
{
    rtsp_session_c* session = NULL;
    rtsp_server_connection* connection = NULL;

    session = rtsp_new_session_c(pc,path); // 创建会话
    rtsp_set_video_c(session, RTSP_CODEC_ID_VIDEO_H264, NULL, 0);
#ifdef AUDIO_SEND_ON
    rtsp_set_audio_c(session, RTSP_CODEC_ID_AUDIO_AAC,  NULL, 0);
#endif
    connection = create_rtsp_server_connection(pc,sever_ip,server_port);// 建立与服务器连接的socket
    __server_connection_bind_session(connection,session); //将连接与会话绑定

    return session;
}

static int rtsp_send_msg(rtsp_server_connection *cc, rtsp_msg_s *msg) 
{
	char szbuf[1024] = "";
	int ret = rtsp_msg_build_to_array(msg, szbuf, sizeof(szbuf));
	if (ret < 0) {
		err("rtsp_msg_build_to_array failed\n");
		return -1;
	}

	ret = send(cc->sockfd, szbuf, ret, 0);
	if (ret == SOCKET_ERROR) {
		err("rtsp response send failed: %s\n", sk_strerror(sk_errno()));
		return -1;
	}

	//dbg("sent %d bytes rtsp message to %s\n", ret, inet_ntoa(cc->peer_addr));
	return ret;
}

// 动作1：建立TCP连接
// static void act_connect_server(RTSP_PushClient *pc)
static void act_connect_server(void *ctx)
{
	RTSP_PushClient* pc = (RTSP_PushClient*)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    // 确保socket是非阻塞模式（重要！）
    rtsp_set_socket_with_server(conn->sockfd); // 重用之前设置非阻塞的代码

    int ret = connect(conn->sockfd, (struct sockaddr*)&conn->server_addr, sizeof(conn->server_addr));
	if (ret == 0)
	{
        // 极少数情况立即连接成功
        info("Connected immediately to %s:%d\n",inet_ntoa(conn->server_addr.sin_addr),ntohs(conn->server_addr.sin_port));
        conn->pending = E_CONNECT_OK;
        return;
    }
	/* 连接失败 */
    if (ret < 0 && sk_errno() != SK_EINPROGRESS) // SK_EINPROGRESS表示正在连接中
	{
        err("Connect failed: %s\n", sk_strerror(sk_errno()));
        conn->pending = E_CONNECT_FAIL;
        return;
    }
    
	/*等待连接完成（非阻塞模式需要）*/
    fd_set wfds;
    struct timeval tv = {5, 0}; // 5秒超时
	FD_ZERO(&wfds);
    FD_SET(conn->sockfd, &wfds);
	ret = select(conn->sockfd + 1, NULL, &wfds, NULL, &tv);
	if (ret <= 0) {
        err("Connection timeout (%s)\n", ret == 0 ? "timeout" : "select error");
        conn->pending = E_CONNECT_FAIL;
        return;
    }

    /*检查socket错误状态*/
    int sockerr = 0;
    socklen_t len = sizeof(sockerr);
    if (getsockopt(conn->sockfd, SOL_SOCKET, SO_ERROR, (char*)&sockerr, &len) < 0) 
    {
        err("getsockopt error: %s\n", sk_strerror(sk_errno()));
        conn->pending = E_CONNECT_FAIL;
        return;
    }
    if (sockerr != 0) {
        err("Connection failed: %s (errcode=%d)\n",sk_strerror(sockerr), sockerr);
        conn->pending = E_CONNECT_FAIL;
        return;
    }

    info("Successfully connected to server %s:%d\n",inet_ntoa(conn->server_addr.sin_addr),ntohs(conn->server_addr.sin_port));
    conn->pending = E_CONNECT_OK; // 触发发送OPTIONS
}

// 动作:发送OPTIONS请求
static void act_send_options(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 构建请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_OPTIONS;
	// 修复：使用 strncpy 而不是直接赋值
    strncpy(req.hdrs.startline.reqline.uri.abspath, conn->session->path, sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 发送请求
    if (rtsp_send_msg(conn, &req) < 0) {
        conn->pending = E_GENERIC_ERROR;
    }
    
    rtsp_msg_free(&req);
}
#ifndef AUDIO_SEND_ON // 只有视频
// 发送视频的SETUP请求
static void act_send_setup(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    rtsp_session_c *sess = conn->session;

    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 构建基本请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_SETUP;
    strncpy(req.hdrs.startline.reqline.uri.abspath, conn->session->path, sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);
    req.hdrs.startline.reqline.uri.port = ntohs(conn->server_addr.sin_port);
    strncpy(req.hdrs.startline.reqline.uri.ipaddr,inet_ntoa(conn->peer_addr),sizeof(req.hdrs.startline.reqline.uri.ipaddr)-1);
    // req.hdrs.startline.reqline.uri.abspath[sizeof(req.hdrs.startline.reqline.uri.abspath) - 1] = '\0';
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 创建Transport头部
    req.hdrs.transport = rtsp_mem_alloc(sizeof(rtsp_msg_transport_s));
    if (req.hdrs.transport) {
        rtsp_msg_transport_s *t = req.hdrs.transport;
        
        // 根据客户端首选来选择TCP或UDP
        int prefer_tcp = 0;  // 设置为0使用UDP，设置为1使用TCP
        
        if (prefer_tcp) {
            // 选择TCP传输
            t->type = RTSP_MSG_TRANSPORT_TYPE_RTP_AVP_TCP;
            t->flags |= RTSP_MSG_TRANSPORT_FLAG_INTERLEAVED;
            t->interleaved = 0;  // 建议使用的RTP通道号
            
            // 准备RTP连接
            if (!conn->vrtp) {
                conn->vrtp = (rtp_connection_c*)calloc(1, sizeof(rtp_connection_c));
            }
            conn->vrtp->is_over_tcp = 1;
            conn->vrtp->tcp_sockfd = conn->sockfd;
            conn->vrtp->tcp_interleaved[0] = 0;  // 希望使用的RTP通道号
            conn->vrtp->tcp_interleaved[1] = 1;  // 希望使用的RTCP通道号
        } else {
            // 选择UDP传输
            t->type = RTSP_MSG_TRANSPORT_TYPE_RTP_AVP;
            t->flags |= RTSP_MSG_TRANSPORT_FLAG_UNICAST;
            
            // 准备RTP连接 - 创建UDP套接字
            if (!conn->vrtp) {
                conn->vrtp = (rtp_connection_c*)calloc(1, sizeof(rtp_connection_c));
            }
            conn->vrtp->is_over_tcp = 0;
            conn->vrtp->peer_addr = conn->peer_addr;
            conn->vrtp->streamq_index = streamq_tail(sess->vstreamq);
            // 创建和绑定本地UDP套接字
            if(__rtp_udp_local_setup(conn->vrtp) < 0){
                free(conn->vrtp);
                err("err __rtp_udp_local_setup\n");
                conn->pending = E_GENERIC_ERROR;
            }
            // 获取分配的本地端口
            struct sockaddr_in addr;
            socklen_t addr_len = sizeof(addr);
            getsockname(conn->vrtp->udp_sockfd[0], (struct sockaddr*)&addr, &addr_len);
            conn->vrtp->udp_localport[0] = ntohs(addr.sin_port);
            
            // 同样为RTCP创建套接字
            // ... [创建RTCP UDP套接字的代码] ...
            
            // 设置Transport头部中的客户端端口
            t->flags |= RTSP_MSG_TRANSPORT_FLAG_CLIENT_PORT;
            t->client_port = conn->vrtp->udp_localport[0];
        }
    }
    
    // 发送请求
    if (rtsp_send_msg(conn, &req) < 0) {
        conn->pending = E_GENERIC_ERROR;
    }
    conn->pending = E_NO_EVENT; // 发送SETUP成功,等待响应
    rtsp_msg_free(&req);
}
#else                 // 视频 + 音频
static void act_send_setup(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    rtsp_session_c *sess = conn->session;

    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 判断当前是视频还是音频SETUP
    printf("准备发送SETUP请求,当前状态为%s\n",state_to_str(conn->state));
    int is_audio = (conn->state == S_SETUP_VIDEO_SENT); // 这里的状态其实是上一个状态,这个函数执行完才会转向下一个状态
    const char *track = is_audio ? "track1" : "track0"; // track0视频,track1音频

    // 构建请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_SETUP;
    
    // 格式: path/track0 或 path/track1
    snprintf(req.hdrs.startline.reqline.uri.abspath, 
             sizeof(req.hdrs.startline.reqline.uri.abspath),
             "%s/%s", sess->path, track);
    req.hdrs.startline.reqline.uri.port = ntohs(conn->server_addr.sin_port);
    strncpy(req.hdrs.startline.reqline.uri.ipaddr,inet_ntoa(conn->peer_addr),sizeof(req.hdrs.startline.reqline.uri.ipaddr)-1);  
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 创建Transport头部
    req.hdrs.transport = rtsp_mem_alloc(sizeof(rtsp_msg_transport_s));
    if (!req.hdrs.transport) {
        conn->pending = E_GENERIC_ERROR;
        return;
    }
    
    rtsp_msg_transport_s *t = req.hdrs.transport;
    int prefer_tcp = 0;  // 设置为0使用UDP，设置为1使用TCP
    
    if (is_audio) {
        // 音频设置
        t->type = RTSP_MSG_TRANSPORT_TYPE_RTP_AVP;
        t->flags |= RTSP_MSG_TRANSPORT_FLAG_UNICAST;
        
        // 创建音频RTP连接
        if (!conn->artp) {
            conn->artp = create_rtp_connection();
            if (!conn->artp) {
                conn->pending = E_GENERIC_ERROR;
                return;
            }
        }
        
        conn->artp->is_over_tcp = 0;
        conn->artp->peer_addr = conn->peer_addr;
        conn->artp->streamq_index = streamq_tail(sess->astreamq);
        
        // 设置UDP端口
        if (__rtp_udp_local_setup(conn->artp) < 0) {
            free(conn->artp);
            conn->artp = NULL;
            conn->pending = E_GENERIC_ERROR;
            return;
        }
        // 获取分配的本地端口
        struct sockaddr_in addr;
        socklen_t addr_len = sizeof(addr);
        getsockname(conn->artp->udp_sockfd[0], (struct sockaddr*)&addr, &addr_len);
        conn->artp->udp_localport[0] = ntohs(addr.sin_port);
        // 设置Transport头部中的客户端端口
        t->flags |= RTSP_MSG_TRANSPORT_FLAG_CLIENT_PORT;
        t->client_port = conn->artp->udp_localport[0];
    } 
    else {
        // 视频设置 (与原始实现类似，但需要区分track)
        // ... [保持原有视频SETUP代码，但修改track路径] ...
        t->type = RTSP_MSG_TRANSPORT_TYPE_RTP_AVP;
        t->flags |= RTSP_MSG_TRANSPORT_FLAG_UNICAST;
        // 准备视频RTP连接 - 创建UDP套接字
        if (!conn->vrtp) {
            conn->vrtp = (rtp_connection_c*)calloc(1, sizeof(rtp_connection_c));
        }
        conn->vrtp->is_over_tcp = 0;
        conn->vrtp->peer_addr = conn->peer_addr;
        conn->vrtp->streamq_index = streamq_tail(sess->vstreamq);
        // 创建和绑定本地UDP套接字
        if(__rtp_udp_local_setup(conn->vrtp) < 0){
            free(conn->vrtp);
            err("err __rtp_udp_local_setup\n");
            conn->pending = E_GENERIC_ERROR;
        }
        // 获取分配的本地端口
        struct sockaddr_in addr;
        socklen_t addr_len = sizeof(addr);
        getsockname(conn->vrtp->udp_sockfd[0], (struct sockaddr*)&addr, &addr_len);
        conn->vrtp->udp_localport[0] = ntohs(addr.sin_port);
        // 设置Transport头部中的客户端端口
        t->flags |= RTSP_MSG_TRANSPORT_FLAG_CLIENT_PORT;
        t->client_port = conn->vrtp->udp_localport[0];
    }

    // 发送请求
    if (rtsp_send_msg(conn, &req) < 0) {
        conn->pending = E_GENERIC_ERROR;
    } else {
        conn->pending = E_NO_EVENT;
    }
    
    rtsp_msg_free(&req);
}
#endif
// 发送TEARDOWN请求
static void act_send_teardown(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    if (!conn || conn->sockfd < 0 || !conn->session) {
        // 连接无效或会话无效，直接跳到清理阶段
        if (conn) conn->pending = E_TEARDOWN_OK;
        return;
    }
    
    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 构建请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_TEARDOWN;
    
    // 安全地处理URI路径
    if (conn->session && conn->session->path[0] != '\0') {
        // 使用实际的session路径
        strncpy(req.hdrs.startline.reqline.uri.abspath, 
                conn->session->path, 
                sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);
    } else {
        // 使用默认路径
        strncpy(req.hdrs.startline.reqline.uri.abspath, 
                "/", 
                sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);
    }
    
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 添加会话ID (如果有)
    if (conn->session_id) {
        req.hdrs.session = rtsp_mem_alloc(sizeof(rtsp_msg_session_s));
        if (req.hdrs.session) {
            req.hdrs.session->session = conn->session_id;
        }
    }
    
    // 发送请求 - 即使失败也继续清理
    info("Sending TEARDOWN request\n");
    rtsp_send_msg(conn, &req);
    
    rtsp_msg_free(&req);
    info("TEARDOWN request sent or attempted\n");
    
    // 设置待处理事件，允许状态机继续
    conn->pending = E_TEARDOWN_OK;
}

// 发送ANNOUNCE请求
static void act_send_announce(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    rtsp_session_c *sess = conn->session;
    
    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 构建请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_ANNOUNCE;
    
    // 使用 strncpy 而不是直接赋值字符串
    strncpy(req.hdrs.startline.reqline.uri.abspath, sess->path, sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);// 路径赋值
    req.hdrs.startline.reqline.uri.port = ntohs(conn->server_addr.sin_port);// 服务器端口
    strncpy(req.hdrs.startline.reqline.uri.ipaddr,inet_ntoa(conn->peer_addr),sizeof(req.hdrs.startline.reqline.uri.ipaddr)-1);// 服务器IP赋值
    // req.hdrs.startline.reqline.uri.abspath[sizeof(req.hdrs.startline.reqline.uri.abspath) - 1] = '\0';
    
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 生成SDP
    char sdp[512];
    generate_sdp(sess, sdp, sizeof(sdp));
    req.hdrs.content_type = rtsp_mem_dup("application/sdp", 15);
    req.hdrs.content_length = rtsp_mem_alloc(sizeof(rtsp_msg_content_length_s));
    
    // 修复: 正确访问 content_length 结构体的 length 字段
    req.hdrs.content_length->length = strlen(sdp);
    
    req.body.body = rtsp_mem_dup(sdp, strlen(sdp));
    
    // 发送请求
    if (rtsp_send_msg(conn, &req) < 0) {
        conn->pending = E_GENERIC_ERROR;
    }
    conn->pending = E_NO_EVENT; // 发送ANNOUNCE成功,等待响应
    rtsp_msg_free(&req);
}

// 动作：发送RECORD请求
static void act_send_record(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    rtsp_msg_s req;
    rtsp_msg_init(&req);
    
    // 构建请求
    req.type = RTSP_MSG_TYPE_REQUEST;
    req.hdrs.startline.reqline.method = RTSP_MSG_METHOD_RECORD;
    strncpy(req.hdrs.startline.reqline.uri.abspath, conn->session->path, sizeof(req.hdrs.startline.reqline.uri.abspath) - 1);
    req.hdrs.startline.reqline.uri.port = ntohs(conn->server_addr.sin_port);// 服务器端口
    strncpy(req.hdrs.startline.reqline.uri.ipaddr,inet_ntoa(conn->peer_addr),sizeof(req.hdrs.startline.reqline.uri.ipaddr)-1);// 服务器IP赋值
    // req.hdrs.startline.reqline.uri.abspath[sizeof(req.hdrs.startline.reqline.uri.abspath) - 1] = '\0';
    rtsp_msg_set_cseq(&req, ++conn->cseq);
    
    // 添加会话头
    if (conn->session_id) {
        rtsp_msg_set_session(&req, conn->session_id);
    }
    
    // 设置范围头 (range) - 使用正确的字段结构
    req.hdrs.range = rtsp_mem_alloc(sizeof(rtsp_msg_range_s));
    if (req.hdrs.range) {
        // 设置为 NPT 时间类型
        req.hdrs.range->type = RTSP_MSG_TIME_TYPE_NPT;
        
        // 设置开始时间为 0
        req.hdrs.range->start.npt.secords = 0;  // 注意字段名是 secords 不是 sec
        req.hdrs.range->start.npt.usecords = 0; // 注意字段名是 usecords 不是 usec
        
        // 对于直播推流，不设置结束时间（表示无限期）
        // 通常可以通过一些特殊值来表示
        // 可以设置为 0 或保持默认的初始化值
        // rtsp_mem_alloc 已经用 0 初始化了内存
    }
    
    // 发送请求
    if (rtsp_send_msg(conn, &req) < 0) {
        conn->pending = E_GENERIC_ERROR;
    } else {
        info("Sent RTSP RECORD request\n");
        // 此处不创建推流线程，等待服务器响应
    }
    conn->pending = E_NO_EVENT; // 发送RECORD成功,等待响应
    rtsp_msg_free(&req);
}


// 动作：开始实际推流（在收到RECORD请求的肯定响应后调用）
static void act_start_streaming(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    info("Starting RTSP media streaming!\n");
    
    // 创建推流线程
    pthread_t tid;
    // if (pthread_create(&tid, NULL, streaming_thread, conn) != 0) {
    //     err("Failed to create streaming thread\n");
    //     conn->pending = E_GENERIC_ERROR;
    //     return;
    // }
    // pthread_detach(tid);
}

// 推流线程
static void *streaming_thread(void *arg)
{
    rtsp_server_connection *conn = (rtsp_server_connection *)arg;
    
    while (conn->state == S_RECORDING) {
        // 从队列获取视频帧
        // rtp_packet *pkt = streamq_pop(conn->session->vstreamq);
        // if (!pkt) {
        //     usleep(10000);
        //     continue;
        // }
        
        // 发送RTP包
        // send_rtp_packet(conn, pkt);
        
        // free_rtp_packet(pkt);
    }
    return NULL;
}

// 动作：处理错误
static void act_handle_error(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    if (!conn) {
        err("No connection available in error handler\n");
        return;
    }
    
    err("Error handler called in state=%d (%s)\n", conn->state, state_to_str(conn->state));
    
    // 如果连接已经建立，则尝试发送TEARDOWN
    if (conn->sockfd >= 0 && conn->session) {
        // 不直接调用act_send_teardown，而是设置事件
        conn->pending = E_TEARDOWN_OK; // 直接进入FINISHED状态
    } else {
        // 直接进入FINISHED状态
        conn->state = S_FINISHED;
    }
}

static void act_cleanup_resources(void *ctx)
{
    RTSP_PushClient *pc = (RTSP_PushClient *)ctx;
    rtsp_server_connection *conn = TAILQ_FIRST(&pc->connections_qhead);
    
    if (!conn) {
        info("No connection to clean up\n");
        return;  // 添加检查，防止空指针访问
    }
    
    info("Cleaning up resources...\n");
    
    // 关闭socket连接
    if (conn->sockfd >= 0) {
        closesocket(conn->sockfd);
        conn->sockfd = -1;
    }
    
    // 释放RTP连接资源
    if (conn->vrtp) {
        free(conn->vrtp);
        conn->vrtp = NULL;
    }
    
    if (conn->artp) {
        free(conn->artp);
        conn->artp = NULL;
    }
    
    // 从连接队列和会话队列中安全地移除连接
    if (conn->session) {
        if (!TAILQ_EMPTY(&conn->session->connections_qhead)) {
            TAILQ_REMOVE(&conn->session->connections_qhead, conn, session_entry);
        }
        conn->session = NULL;
    }
    
    // 从客户端队列中移除并释放连接
    if (!TAILQ_EMPTY(&pc->connections_qhead)) {
        TAILQ_REMOVE(&pc->connections_qhead, conn, pc_entry);
    }
    free(conn);
    
    info("Resource cleanup completed\n");
}

// 客户端接收消息处理
static int rtsp_client_recv_msg(rtsp_server_connection *conn, rtsp_msg_s *msg)
{
    // 接收新数据
    int ret = recv(conn->sockfd, conn->reqbuf + conn->reqlen,sizeof(conn->reqbuf) - conn->reqlen - 1, MSG_DONTWAIT);
    
    if (ret == 0) {
        info("Connection closed by server\n");
        return -1;
    }
    
    if (ret == SOCKET_ERROR) {
        if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
            err("Recv error: %s\n", sk_strerror(sk_errno()));
            return -1;
        }
        return 0; // 没有新数据
    }
    
    conn->reqlen += ret;              // 更新已接收数据的总长度
    conn->reqbuf[conn->reqlen] = '\0';// 在缓冲区的末尾添加 null 字符 0，保证缓冲区的数据是一个以 0 结尾的字符串

    // 解析消息
    int processed = rtsp_msg_parse_from_array(msg, conn->reqbuf, conn->reqlen);
    if (processed < 0) {
        err("Failed to parse RTSP message\n");
        return -1;
    }

    if (processed == 0) 
		return 0; // 消息不完整

    // 移除已处理数据
    memmove(conn->reqbuf, conn->reqbuf + processed, conn->reqlen - processed);
    conn->reqlen -= processed;

    return processed;
}
#ifndef AUDIO_SEND_ON
// 解析SETUP响应
static void parse_setup_response(rtsp_server_connection *conn, rtsp_msg_s *msg)
{
    if (msg->hdrs.transport) {
        rtsp_msg_transport_s *t = msg->hdrs.transport;
        
        // TCP interleaved模式
        if (t->type == RTSP_MSG_TRANSPORT_TYPE_RTP_AVP_TCP) {
            conn->vrtp->is_over_tcp = 1;  // 设置为TCP模式
            conn->vrtp->tcp_sockfd = conn->sockfd;  // 使用RTSP socket
            conn->vrtp->tcp_interleaved[0] = t->interleaved;  // RTP通道
            conn->vrtp->tcp_interleaved[1] = t->interleaved + 1;  // RTCP通道（通常是RTP通道+1）
            
            dbg("RTP over TCP, channel:%d", t->interleaved);
        }
        // UDP模式
        else if (t->type == RTSP_MSG_TRANSPORT_TYPE_RTP_AVP) {
            conn->vrtp->is_over_tcp = 0;  // 设置为UDP模式
            
            // 服务器端口 - 需要发送RTP数据的目标端口
            conn->vrtp->udp_peerport[0] = t->server_port;  // RTP端口
            conn->vrtp->udp_peerport[1] = t->server_port + 1;  // RTCP端口（通常是RTP端口+1）
            
            // 客户端本地端口可能已经在发送SETUP请求前设置
            // 这里可以记录服务器确认的端口信息
            if (t->flags & RTSP_MSG_TRANSPORT_FLAG_CLIENT_PORT) {
                conn->vrtp->udp_localport[0] = t->client_port;
                conn->vrtp->udp_localport[1] = t->client_port + 1;
            }
            
            // 设置对端IP地址（如果需要）
            conn->vrtp->peer_addr = conn->peer_addr;
            
            info("RTP over UDP, server port:%d\n", t->server_port);
        }
        
        // 记录SSRC（如果有）
        if (t->flags & RTSP_MSG_TRANSPORT_FLAG_SSRC) {
            conn->vrtp->ssrc = t->ssrc;
        }
    }
}
#else
// 解析SETUP响应（支持视频和音频）
static void parse_setup_response(rtsp_server_connection *conn, rtsp_msg_s *msg)
{
    if (!msg->hdrs.transport) return;
    
    rtsp_msg_transport_s *t = msg->hdrs.transport;
    rtp_connection_c *rtp = NULL;
    const char *type_str = "unknown";
    printf("收到SETUP回复,当前状态为%s\n",state_to_str(conn->state));
    // 根据当前状态确定是视频还是音频
    if (conn->state == S_SETUP_VIDEO_SENT) {
        rtp = conn->vrtp;
        type_str = "video";
    } else if (conn->state == S_SETUP_AUDIO_SENT) {
        rtp = conn->artp;
        type_str = "audio";
    }
    
    if (!rtp) {
        err("No RTP connection for %s setup\n", type_str);
        return;
    }
    
    // TCP interleaved模式
    if (t->type == RTSP_MSG_TRANSPORT_TYPE_RTP_AVP_TCP) {
        rtp->is_over_tcp = 1;
        rtp->tcp_sockfd = conn->sockfd;
        rtp->tcp_interleaved[0] = t->interleaved;
        rtp->tcp_interleaved[1] = t->interleaved + 1;
        
        dbg("%s over TCP, channel:%d", type_str, t->interleaved);
    }
    // UDP模式
    else if (t->type == RTSP_MSG_TRANSPORT_TYPE_RTP_AVP) {
        rtp->is_over_tcp = 0;
        rtp->udp_peerport[0] = t->server_port;
        rtp->udp_peerport[1] = t->server_port + 1;
        rtp->peer_addr = conn->peer_addr;
        if(conn->state == S_SETUP_AUDIO_SENT){
            g_audioSend_Port = rtp->udp_peerport[0]; // 记录音频RTP发送至服务器的端口
        }
        // 处理客户端端口
        if (t->flags & RTSP_MSG_TRANSPORT_FLAG_CLIENT_PORT) {
            rtp->udp_localport[0] = t->client_port;
            rtp->udp_localport[1] = t->client_port + 1;
        }
        
        info("%s over UDP, server port:%d\n", type_str, t->server_port);
    }
    
    // 处理SSRC
    if (t->flags & RTSP_MSG_TRANSPORT_FLAG_SSRC) {
        rtp->ssrc = t->ssrc;
        dbg("%s SSRC: 0x%08X\n", type_str, rtp->ssrc);
    }
    
    // 处理模式参数 (AAC需要)
    // if (t->mode) {
    //     dbg("%s mode: %s\n", type_str, t->mode);
    // }
}
#endif
// 服务器响应处理
static void handle_server_response(rtsp_server_connection *conn, rtsp_msg_s *msg)
{
    if (msg->type != RTSP_MSG_TYPE_RESPONSE) {
        warn("Received non-response message type:%d\n", msg->type);
        return;
    }

    // 验证CSeq
    if (!msg->hdrs.cseq || msg->hdrs.cseq->cseq != conn->cseq) {
        err("CSeq mismatch! Expected:%d Received:%d\n", conn->cseq, msg->hdrs.cseq ? msg->hdrs.cseq->cseq : 0);
        conn->pending = E_GENERIC_ERROR;
        return;
    }

    // 处理状态码
    uint32_t status = msg->hdrs.startline.resline.status_code;
    dbg("Received response: %d %s\n", status, rtsp_status_code_to_str(status));

    switch (conn->state) {
        case S_OPTIONS_SENT:
            if (status == 200) conn->pending = E_OPTIONS_OK;
            else conn->pending = E_OPTIONS_FAIL;
            break;
            
        case S_ANNOUNCE_SENT:
            if (status == 200) conn->pending = E_ANNOUNCE_OK;
            else conn->pending = E_ANNOUNCE_FAIL;
            break;
            
        case S_SETUP_VIDEO_SENT:
            if (status == 200) {
                parse_setup_response(conn, msg);
                conn->pending = E_SETUP_OK;
            } else {
                conn->pending = E_SETUP_FAIL;
            }
            break;
#ifdef AUDIO_SEND_ON
        case S_SETUP_AUDIO_SENT:
            if (status == 200) {
                parse_setup_response(conn, msg);
                conn->pending = E_SETUP_OK;
            } else {
                conn->pending = E_SETUP_FAIL;
            }
            break;
#endif
        case S_RECORD_SENT:
            if (status == 200) conn->pending = E_RECORD_OK;
            else conn->pending = E_RECORD_FAIL;
            break;

        case S_RECORDING:
            if (status != 200) conn->pending = E_GENERIC_ERROR;
            break;
            
        default:
            warn("Unexpected response in state:%d\n", conn->state);
            conn->pending = E_GENERIC_ERROR;
    }

    // 提取Session
    if (msg->hdrs.session) {
        conn->session_id = msg->hdrs.session->session;
        dbg("Updated session ID: %lu\n", conn->session_id);
    }
}

// 处理网络事件
static void handle_network_events(rtsp_server_connection *conn)
{
    fd_set rfds;
    struct timeval tv = {5, 0}; // 5秒超时
    
    FD_ZERO(&rfds);
    FD_SET(conn->sockfd, &rfds);

    info("当前状态%s,等待接收服务器响应\n",state_to_str(conn->state));
    int ret = select(conn->sockfd + 1, &rfds, NULL, NULL, &tv);
    if (ret < 0) {
        err("Select error: %s", sk_strerror(sk_errno()));
        conn->pending = E_GENERIC_ERROR;
        return;
    }
    if(ret == 0){
        err("等待5s超时,未收到服务器响应\n");
    }
    if (FD_ISSET(conn->sockfd, &rfds)) 
	{
        rtsp_msg_s msg;
        rtsp_msg_init(&msg);
        
        int parse_ret = rtsp_client_recv_msg(conn, &msg);
        if (parse_ret > 0) 
		{
            handle_server_response(conn, &msg);
        }
		else if (parse_ret < 0) 
		{
            conn->pending = E_GENERIC_ERROR;
        }
        rtsp_msg_free(&msg);
    }
}

// 状态机主驱动函数
static void drive_state_machine(rtsp_server_connection *conn)
{
    int max_iterations = 30; // 防止无限循环
    int iterations = 0;

    while (conn->state != S_FINISHED && conn->state != S_ERROR && iterations < max_iterations) 
    {
        iterations++;
        
        // 处理网络事件 (只在特定状态下且没有待处理事件时)
        if (conn->pending == E_NO_EVENT && conn->state >= S_OPTIONS_SENT && conn->state <= S_RECORDING) {
            handle_network_events(conn);
        }
        
        // 没有待处理事件时跳过
        if (conn->pending == E_NO_EVENT) {
            usleep(10000); // 等待10毫秒
            continue;
        }
        
        info("Processing event: %s in state: %s\n", event_to_str(conn->pending), state_to_str(conn->state));
        
        // 查找匹配的状态转移
        StateTransition *t = find_transition(conn->state, conn->pending);
        
        if (!t) {
            warn("No transition for state:%s event:%s\n", state_to_str(conn->state), event_to_str(conn->pending));
            
            // 任何未处理的事件都视为错误
            if (conn->pending != E_GENERIC_ERROR) {
                conn->pending = E_GENERIC_ERROR;
            } 
            else {
                // 避免E_GENERIC_ERROR无法处理导致的无限循环
                err("Cannot handle E_GENERIC_ERROR in state %s, forcing ERROR state\n", state_to_str(conn->state));
                conn->state = S_ERROR;
                break;
            }
            continue;
        }
        
        // 保存当前事件
        PushClientEvent current_event = conn->pending;//E_START_CONNECT
        
        // 保存当前状态
        PushClientState old_state = conn->state;//S_INIT

        // 执行动作
        if (t->action) {
            info("[STATE] %s -> %s via %s\n",state_to_str(old_state),state_to_str(t->next_state),event_to_str(current_event));
            t->action(conn->pc);
            conn->state = t->next_state;// 执行完动作,状态转移
        }
    }

    // 最终状态处理
    // if (conn->state == S_FINISHED) {
    //     info("RTSP workflow completed successfully\n");
    // } 
    // else {
    //     err("RTSP workflow terminated with errors\n");
    // }

    if (iterations >= max_iterations && conn->state != S_RECORDING) 
    {
        err("State machine exceeded maximum iterations, stopping\n");
        conn->state = S_ERROR;
        act_handle_error(conn->pc);
    }
}



// 启动推流程序的主入口
int rtsp_push_client_run(RTSP_PushClient* pc)
{
    rtsp_server_connection *conn = NULL;
    int ret = -1;
    
    // 参数检查
    if (!pc) {
        err("Invalid parameters\n");
        return -1;
    }
    
    // 获取第一个连接
    conn = TAILQ_FIRST(&pc->connections_qhead);
    if (!conn) {
        err("No connections available\n");
        goto cleanup;
    }
    
    // 设置初始事件
    conn->pending = E_START_CONNECT;
    
    // 运行状态机
    drive_state_machine(conn);
    
    // 检查最终状态
    if (conn->state == S_FINISHED) {
        ret = 0;  // 成功
    }
    
cleanup:
    // 资源释放
    // 注意: 如果状态机正常运行完成，drive_state_machine已经清理了资源
    if (pc && TAILQ_EMPTY(&pc->connections_qhead)) {
        free(pc);
    }
    
    return ret;
}

static int rtp_tx_data (rtp_connection_c *c, const uint8_t *data, int size)
{
	if (c->is_over_tcp) {
		SOCKET sockfd = c->tcp_sockfd;
		int ret = -1;
#if 0 //XXX
		uint8_t szbuf[RTP_MAX_PKTSIZ + 4];
		sockfd = c->tcp_sockfd;
		szbuf[0] = '$';
		szbuf[1] = c->tcp_interleaved[0];
		*((uint16_t*)&szbuf[2]) = htons(size);
		memcpy(szbuf + 4, data, size);
		data = szbuf;
		size += 4;
#else
		uint8_t szbuf[4];
		sockfd = c->tcp_sockfd;
		szbuf[0] = '$';
		szbuf[1] = c->tcp_interleaved[0];
		*((uint16_t*)&szbuf[2]) = htons(size);
		ret = send(sockfd, (const char*)szbuf, 4, 0);
		if (ret == SOCKET_ERROR) {
		    if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
			    warn("rtp over tcp send interlaced frame to %s failed: %s\n",
                        inet_ntoa(c->peer_addr), sk_strerror(sk_errno()));
			    return -1;
            }
            return 0;
		}
#endif
		ret = send(sockfd, (const char*)data, size, 0);
		if (ret == SOCKET_ERROR) {
		    if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
			    warn("rtp over tcp send %d bytes to %s failed: %s\n", size, inet_ntoa(c->peer_addr), sk_strerror(sk_errno()));
			    return -1;
            }
            return 0;
		}
	} 
    else {
		struct sockaddr_in inaddr;
		SOCKET sockfd = c->udp_sockfd[0];
		int ret = -1;

		memset(&inaddr, 0, sizeof(inaddr));
		inaddr.sin_family = AF_INET;
		inaddr.sin_addr = c->peer_addr;
		inaddr.sin_port = htons(c->udp_peerport[0]);

		ret = sendto(sockfd, (const char*)data, size, 0, (struct sockaddr*)&inaddr, sizeof(inaddr));
		if (ret == SOCKET_ERROR) {
		    if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
			    warn("rtp over udp send %d bytes to %s failed: %s\n", size, inet_ntoa(c->peer_addr), sk_strerror(sk_errno()));
			    return -1;
            }
            return 0;
		}
        // printf("音频socket发送成功,size = %d\n",size);
	}
	return size;
}

static int rtsp_tx_video_packet (rtsp_server_connection *cc)
{
//	struct rtsp_demo *d = cc->demo;
	rtsp_session_c *s = cc->session;
	struct stream_queue *q = s->vstreamq;
	rtp_connection_c *rtp = cc->vrtp;
	uint8_t *ppacket = NULL;
	int     *ppktlen = NULL;
	int count = 0;

	/*dbg("index=%d head=%d tail=%d used=%d\n",
		rtp->streamq_index,
		streamq_head(q),
		streamq_tail(q),
		streamq_inused(q, rtp->streamq_index));*/

	while (streamq_inused(q, rtp->streamq_index) > 0) {
		streamq_query(q, rtp->streamq_index, (char**)&ppacket, &ppktlen);

		if (*ppktlen > 0) {
			*((uint32_t*)(&ppacket[8])) = htonl(rtp->ssrc); //modify ssrc
			if (rtp_tx_data(rtp, ppacket, *ppktlen) != *ppktlen) {
				break;
			}

			rtp->rtcp_packet_count ++;
			rtp->rtcp_octet_count += *ppktlen - 12;//XXX
		}
		rtp->streamq_index = streamq_next(q, rtp->streamq_index);
		count ++;
	}

	return count;
}

struct rtcp_sr {
#ifdef __BIG_ENDIAN__
	uint16_t pt:8;
	uint16_t v:2;
	uint16_t p:1;
	uint16_t rc:5;
#else
	uint16_t rc:5;
	uint16_t p:1;
	uint16_t v:2;
	uint16_t pt:8;
#endif
	uint16_t length;
	uint32_t ssrc;
	uint32_t ntpts_msw;
	uint32_t ntpts_lsw;
	uint32_t rtp_ts;
	uint32_t packet_count;
	uint32_t octet_count;
};

static int rtcp_try_tx_sr (rtp_connection_c *c, uint64_t ntptime_of_zero_ts, uint64_t ts, uint32_t sample_rate)
{
	struct rtcp_sr sr = {0};
	uint32_t ntpts_msw = 0;
	uint32_t ntpts_lsw = 0;
	uint32_t rtp_ts = 0;
	int size = sizeof(sr);

	if (c->rtcp_last_ts && ts < c->rtcp_last_ts + 5000000ULL) {
		return 0;
	}

	ntpts_msw = (uint32_t)((ntptime_of_zero_ts + ts) / 1000000ULL);
	ntpts_lsw = (uint32_t)(((ntptime_of_zero_ts + ts) % 1000000ULL) * (1ULL << 32) / 1000000ULL);
	rtp_ts = (uint32_t)(ts * sample_rate / 1000000ULL);

	sr.v = 2;
	sr.p = 0;
	sr.rc = 0;
	sr.pt = 200;
	sr.length = htons(size / 4 - 1);
	sr.ssrc = htonl(c->ssrc);
	sr.ntpts_msw = htonl(ntpts_msw);
	sr.ntpts_lsw = htonl(ntpts_lsw);
	sr.rtp_ts = htonl(rtp_ts);
	sr.packet_count = htonl(c->rtcp_packet_count);
	sr.octet_count = htonl(c->rtcp_octet_count);

	if (c->is_over_tcp) {
		SOCKET sockfd = c->tcp_sockfd;
		int ret = -1;
		uint8_t szbuf[4 + sizeof(struct rtcp_sr)];

		sockfd = c->tcp_sockfd;
		szbuf[0] = '$';
		szbuf[1] = c->tcp_interleaved[1];
		*((uint16_t*)&szbuf[2]) = htons(size);
		memcpy(&szbuf[4], &sr, size);

		ret = send(sockfd, (const char*)szbuf, sizeof(szbuf), 0);
		if (ret == SOCKET_ERROR) {
		    if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
			    warn("rtcp over tcp send frame to %s failed: %s\n", inet_ntoa(c->peer_addr), sk_strerror(sk_errno()));
			    return -1;
            }
            return 0;
		}
	} else {
		struct sockaddr_in inaddr;
		SOCKET sockfd = c->udp_sockfd[1];
		int ret = -1;

		memset(&inaddr, 0, sizeof(inaddr));
		inaddr.sin_family = AF_INET;
		inaddr.sin_addr = c->peer_addr;
		inaddr.sin_port = htons(c->udp_peerport[1]);

		ret = sendto(sockfd, (const char*)&sr, size, 0, (struct sockaddr*)&inaddr, sizeof(inaddr));
		if (ret == SOCKET_ERROR) {
		    if (sk_errno() != SK_EAGAIN && sk_errno() != SK_EINTR) {
			    warn("rtcp over udp send %d bytes to %s failed: %s\n", size, inet_ntoa(c->peer_addr), sk_strerror(sk_errno()));
			    return -1;
            }
            return 0;
		}
	}

	c->rtcp_last_ts = ts;
	return size;
}

int rtsp_client_tx_video (RTSP_PushClient* pc,rtsp_session_c* session, const uint8_t *frame, int len, uint64_t ts)
{
	// struct rtsp_session *s = (struct rtsp_session*) session;//获取 RTSP 会话数据
	struct stream_queue *q = NULL;        //用于存储视频数据包的队列
	rtsp_server_connection *cc = NULL;    //指向 RTSP 客户端连接的指针
	uint8_t *packets[VRTP_MAX_NBPKTS+1] = {NULL};//指向存储视频数据包的指针数组
	int  pktsizs[VRTP_MAX_NBPKTS+1] = {0}; //存储每个数据包的最大大小
	int *pktlens[VRTP_MAX_NBPKTS] = {NULL};//存储每个实际数据包的实际长度
	int i, index, count, start;

	if (!session || !frame || session->vcodec_id == RTSP_CODEC_ID_NONE)
		return -1;

	/*从流队列中获取空闲的缓冲区，准备将视频帧数据填充到这些缓冲区中(我理解是为后续做准备,准备后续push数据到队列里面)*/
	q = session->vstreamq;   // 用于存储视频数据包的队列
	index = streamq_tail(q); // index 获取队列尾部的索引位置
	for (i = 0; i < VRTP_MAX_NBPKTS; i++) {
		//首先检查队列是否已满（streamq_next(q, index) == streamq_head(q)）如果是,则会从队列中弹出最旧的数据包（streamq_pop(q)）,腾出空间用于存储新数据包
		if (streamq_next(q, index) == streamq_head(q))
			streamq_pop(q);
		streamq_query(q, index, (char**)&packets[i], &pktlens[i]);//查询队列中的一个空闲缓冲区（packets[i]），并获取其长度（pktlens[i]）
		pktsizs[i] = RTP_MAX_PKTSIZ;//1456 Byte
		index = streamq_next(q, index);
	}
	/*最后确保数组 packets 的最后一项指针为空，确保没有未初始化的内容*/
	packets[i] = NULL;
	pktsizs[i] = 0;

	TAILQ_FOREACH(cc, &session->connections_qhead, session_entry) {//cc是指向当前遍历到的rtsp_client_connection的指针,每次循环都会指向队列中的下一个客户端连接
		rtp_connection_c *rtp = cc->vrtp;//获取当前客户端连接cc对应的RTP连接 rtp
		if (cc->state != S_RECORDING || !rtp)//如果当前连接的状态不是 "正在播放" 或者 rtp 为空（即没有 RTP 连接），就跳过这个连接，不进行处理。
			continue;
		if (!streamq_inused(q, rtp->streamq_index) && rtp->streamq_index != streamq_tail(q)) {//检查 rtp->streamq_index 是否在流队列 q 中被使用
			rtp->streamq_index = streamq_head(q);
			warn("client %s will lost video packet\n", inet_ntoa(cc->peer_addr));
		}
	}
	/*这段代码的目的是处理 RTSP 会话中的视频编码信息，
	具体是检查并解析视频流中的 SPS（Sequence Parameter Set）、
	PPS（Picture Parameter Set）以及 VPS（Video Parameter Set）数据
	SPS、PPS 和 VPS 是视频编码过程中的关键参数，提供了视频解码所需的配置信息
	这段代码确保每个视频流在播放之前，必要的编码配置信息（SPS/PPS/VPS）被正确解析和存储
	*/
	switch (session->vcodec_id) {
        case RTSP_CODEC_ID_VIDEO_H264:
            if (session->vcodec_data.h264.pps_len == 0 || session->vcodec_data.h264.pps_len == 0) {
                if (rtsp_codec_data_parse_from_frame_h264(frame, len, &session->vcodec_data.h264) < 0) {
                    warn("rtsp_codec_data_parse_from_frame_h264 failed\n");
                } else {
    //				dbg("rtsp_codec_data_parse_from_frame_h264 sps:%u pps:%u success\n",
    //					s->vcodec_data.h264.sps_len, s->vcodec_data.h264.pps_len);
                }
            }
            break;
        case RTSP_CODEC_ID_VIDEO_H265:
            if (session->vcodec_data.h265.pps_len == 0 || session->vcodec_data.h265.pps_len == 0 || session->vcodec_data.h265.vps_len == 0) {
                if (rtsp_codec_data_parse_from_frame_h265(frame, len, &session->vcodec_data.h265) < 0) {
                    warn("rtsp_codec_data_parse_from_frame_h265 failed\n");
                } else {
    //				dbg("rtsp_codec_data_parse_from_frame_h265 vps:%u sps:%u pps:%u success\n",
    //					s->vcodec_data.h265.vps, s->vcodec_data.h265.sps_len, s->vcodec_data.h265.pps_len);
                }
            }
            break;
	}

	start = 0;//指示当前数据包的起始位置
	count = 0;//当前已经处理的视频包数量
	while (start < len && packets[count] && pktsizs[count] > 0) {
		const uint8_t *p = NULL;//指向 NALU 数据的指针
		int size = 0;//NALU 的大小
		int ret;//这个NALU被分到了多少个RTP数据包中

		p = rtsp_find_h264_h265_nalu(frame + start, len - start, &size);
		if (!p) {
			warn("not found nal header\n");
			break;
		}
		//dbg("size:%d\n", size);
		/*RTP封装,我的理解是每个RTP包都有RTP头,因此这里要向前面准备好的缓冲区packets中填数据*/
		switch (session->vcodec_id) 
        {
            case RTSP_CODEC_ID_VIDEO_H264:
                ret = rtp_enc_h264(&session->vrtpe, p, size, ts, &packets[count], &pktsizs[count]);//pktsizs在这个函数中会被重新赋值成:每个实际RTP数据包的实际长度
                if (ret <= 0) {
                    err("rtp_enc_h264 ret = %d\n", ret);
                    return -1;
                }
                break;
            case RTSP_CODEC_ID_VIDEO_H265:
                ret = rtp_enc_h265(&session->vrtpe, p, size, ts, &packets[count], &pktsizs[count]);
                if (ret <= 0) {
                    err("rtp_enc_h265 ret = %d\n", ret);
                    return -1;
                }
                break;
		}

		count += ret;
		start = p - frame + size;
	}

	for (i = 0; i < count; i++) {
		*pktlens[i] = pktsizs[i];
		streamq_push(q);//实际的RTP数据包入队
	}

	//first send
	/*发送 RTP/RTCP 数据包*/
	TAILQ_FOREACH(cc, &session->connections_qhead, session_entry) {//遍历 RTSP 会话队列，获取每一个连接 cc
		rtp_connection_c *rtp = cc->vrtp;//获取当前连接的 RTP 连接结构体
		if (cc->state != S_RECORDING || !rtp)
			continue;

		// rtcp_try_tx_sr(rtp, session->video_ntptime_of_zero_ts, ts, session->vrtpe.sample_rate);//尝试发送 RTCP SR（Sender Report）
		rtsp_tx_video_packet(cc);//发送RTP包
        // printf("发送RTP数据包\n");
	}

    // rtsp_do_event(demo);

	return len;
}

static int rtsp_tx_audio_packet (rtsp_server_connection *cc)
{
	rtsp_session_c *s = cc->session;
	struct stream_queue *q = s->astreamq;
	rtp_connection_c *rtp = cc->artp;
	uint8_t *ppacket = NULL;
	int     *ppktlen = NULL;
	int count = 0;

	while (streamq_inused(q, rtp->streamq_index) > 0) {
		streamq_query(q, rtp->streamq_index, (char**)&ppacket, &ppktlen);

		if (*ppktlen > 0) {
			*((uint32_t*)(&ppacket[8])) = htonl(rtp->ssrc); //modify ssrc
			if (rtp_tx_data(rtp, ppacket, *ppktlen) != *ppktlen) {
				break;
			}

			rtp->rtcp_packet_count ++;
			rtp->rtcp_octet_count += *ppktlen - 12;
		}
		rtp->streamq_index = streamq_next(q, rtp->streamq_index);
		count ++;
	}

	return count;
}

int rtsp_client_tx_audio (RTSP_PushClient* pc,rtsp_session_c* session, const uint8_t *frame, int len, uint64_t ts)
{
	struct stream_queue *q = NULL;                // 用于存储音频数据包的队列
	rtsp_server_connection *cc = NULL;            // 指向 RTSP 客户端连接的指针
	uint8_t *packets[ARTP_MAX_NBPKTS+1] = {NULL}; // 指向存音频频数据包的指针数组
	int  pktsizs[ARTP_MAX_NBPKTS+1] = {0};        // 存储每个数据包的最大大小
	int *pktlens[ARTP_MAX_NBPKTS] = {NULL};       // 存储每个实际数据包的实际长度
	int i, index, count, start;

	if (!session || !frame || session->acodec_id == RTSP_CODEC_ID_NONE)
		return -1;

	/*从流队列中获取空闲的缓冲区，准备将视频帧数据填充到这些缓冲区中(我理解是为后续做准备,准备后续push数据到队列里面)*/
	q = session->astreamq;      // 用于存储视频数据包的队列
	index = streamq_tail(q);    // index 获取队列尾部的索引位置
	for (i = 0; i < ARTP_MAX_NBPKTS; i++) {
		if (streamq_next(q, index) == streamq_head(q))// 首先检查队列是否已满如果是,则会从队列中弹出最旧的数据包（streamq_pop(q)）,腾出空间用于存储新数据包
			streamq_pop(q);
		streamq_query(q, index, (char**)&packets[i], &pktlens[i]);// 查询队列中的一个空闲缓冲区（packets[i]），并获取其长度（pktlens[i]）
		pktsizs[i] = RTP_MAX_PKTSIZ; // 1456 Byte
		index = streamq_next(q, index);
	}
    /*最后确保数组 packets 的最后一项指针为空，确保没有未初始化的内容*/
	packets[i] = NULL;
	pktsizs[i] = 0;

	// cc是指向当前遍历到的rtsp_client_connection的指针,每次循环都会指向队列中的下一个客户端连接
	TAILQ_FOREACH(cc, &session->connections_qhead, session_entry) {
		rtp_connection_c *rtp = cc->artp; // 获取当前客户端连接cc对应的RTP连接 rtp
		if (cc->state != S_RECORDING || !rtp)  // 如果当前连接的状态不是 "正在播放" 或者 rtp 为空（即没有 RTP 连接），就跳过这个连接，不进行处理。
			continue;
		if (!streamq_inused(q, rtp->streamq_index) && rtp->streamq_index != streamq_tail(q)) //检查 rtp->streamq_index 是否在流队列 q 中被使用
        {
			rtp->streamq_index = streamq_head(q);
			warn("client %s will lost audio packet\n", inet_ntoa(cc->peer_addr));
		}
	}

	switch (session->acodec_id) {
	case RTSP_CODEC_ID_AUDIO_G711A:
	case RTSP_CODEC_ID_AUDIO_G711U:
		count = rtp_enc_g711(&session->artpe, frame, len, ts, packets, pktsizs);
		if (count <= 0) {
			err("rtp_enc_g711 ret = %d\n", count);
			return -1;
		}
		break;
	case RTSP_CODEC_ID_AUDIO_G726:
		count = rtp_enc_g726(&session->artpe, frame, len, ts, packets, pktsizs);
		if (count <= 0) {
			err("rtp_enc_g726 ret = %d\n", count);
			return -1;
		}
		break;
	case RTSP_CODEC_ID_AUDIO_AAC:
		if (session->acodec_data.aac.audio_specific_config_len == 0) {
            printf("audio_specific_config_len = %d,sample_rate = %d\n",session->acodec_data.aac.audio_specific_config_len,session->acodec_data.aac.sample_rate);
			if (rtsp_codec_data_parse_from_frame_aac(frame, len, &session->acodec_data.aac) < 0) {
				warn("rtsp_codec_data_parse_from_frame_aac failed\n");
			}
            else {
				dbg("rtsp_codec_data_parse_from_frame_aac success,sample_rate = %d\n",session->acodec_data.aac.sample_rate);
				session->artpe.sample_rate = session->acodec_data.aac.sample_rate;
			}
		}
		count = rtp_enc_aac(&session->artpe, frame, len, ts, packets, pktsizs);
        // dbg("count=%d,audio_specific_config_len=%d,sample_rate = %d,len=%d,ts=%d\n",count,session->acodec_data.aac.audio_specific_config_len,session->acodec_data.aac.sample_rate,len,ts);
		if (count <= 0) {
			err("rtp_enc_aac ret = %d\n", count);
			return -1;
		}
		break;
	}

	for (i = 0; i < count; i++) {
		*pktlens[i] = pktsizs[i];
		streamq_push(q);
	}

	//first send
    /*发送 RTP/RTCP 数据包*/
	TAILQ_FOREACH(cc, &session->connections_qhead, session_entry) {
		rtp_connection_c *rtp = cc->artp;
		if (cc->state != S_RECORDING || !rtp)
			continue;

		// rtcp_try_tx_sr(rtp, session->audio_ntptime_of_zero_ts, ts, session->artpe.sample_rate);
		rtsp_tx_audio_packet(cc);
	}

	return len;
}