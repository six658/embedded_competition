#ifndef VIDEO_FACE_MQTT_ADAPTER_H
#define VIDEO_FACE_MQTT_ADAPTER_H

#include "hi_type.h"

#ifdef __cplusplus
extern "C" {
#endif

// 参考sample_media_ai.c的常量定义
#define AIC_VPSS_GRP            0
#define AIC_VPSS_ZOUT_CHN       0
#define AICSTART_VI_OUTWIDTH    640
#define AICSTART_VI_OUTHEIGHT   480

/**
 * @brief 初始化视频人脸MQTT适配器
 * @return HI_SUCCESS 成功，其他 失败
 */
HI_S32 VideoFaceMqttAdapter_Init(void);

/**
 * @brief 启动视频人脸MQTT适配器
 * @return HI_SUCCESS 成功，其他 失败
 */
HI_S32 VideoFaceMqttAdapter_Start(void);

/**
 * @brief 等待系统运行直到退出
 * @return HI_SUCCESS 成功，其他 失败
 */
HI_S32 VideoFaceMqttAdapter_WaitForExit(void);

/**
 * @brief 清理视频人脸MQTT适配器
 * @return HI_SUCCESS 成功，其他 失败
 */
HI_S32 VideoFaceMqttAdapter_Cleanup(void);

#ifdef __cplusplus
}
#endif

#endif // VIDEO_FACE_MQTT_ADAPTER_H 