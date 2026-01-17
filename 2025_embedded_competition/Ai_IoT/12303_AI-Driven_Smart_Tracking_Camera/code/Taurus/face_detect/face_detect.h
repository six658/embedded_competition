
#ifndef FACE_DETECT_H
#define FACE_DETECT_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hi_comm_video.h"
#include "hi_comm_ive.h"        // IVE_IMAGE_S
#include "ai_infer_process.h"   // DetectObjInfo, RectBox

#ifdef __cplusplus
extern "C" {
#endif

// Facenet模型文件路径
#ifndef MODEL_FILE_FACENET
#define MODEL_FILE_FACENET "/userdata/models/face_detect/Facenet.wk"
#endif

// Facenet主推理接口
HI_S32 FaceNetLoad(uintptr_t* model);      // 加载Facenet模型
HI_S32 FaceNetUnload(uintptr_t model);     // 卸载Facenet模型
HI_S32 FaceNetCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm); // 推理主接口

// 兼容性接口（可选，便于与旧代码对接）
HI_S32 FaceNetDetectLoad(uintptr_t* model);
HI_S32 FaceNetDetectUnload(uintptr_t model);
HI_S32 FaceNetDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

// 人脸检测底层推理接口（直接对IVE_IMAGE_S推理，返回检测到的人脸框）
HI_S32 FaceDetectInit(void);    // 初始化Facenet模型（内部调用FaceNetCreate）
HI_S32 FaceDetectExit(void);    // 释放Facenet模型
HI_S32 FaceDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]); // 推理，返回检测到的人脸个数

// UART通信接口
//unsigned int UartOpenInit(void);      // 打开串口，已统一到hisignalling.c实现
void   UartClose(void);         // 关闭串口
HI_S32 UartSendMessage(const char* message); // 发送消息

#ifdef __cplusplus
}
#endif

#endif // FACE_DETECT_H