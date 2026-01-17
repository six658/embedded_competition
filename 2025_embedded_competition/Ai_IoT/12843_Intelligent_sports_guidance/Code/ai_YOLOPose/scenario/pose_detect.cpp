/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <sys/prctl.h>
#include <iostream>
#include "pose_detect.h"
#include "sample_comm_nnie.h"
#include "media_ai.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "posix_help.h"
#include "base_interface.h"
#include "osd_img.h"
#include "sample_comm_ive.h"
#include "misc_util.h"
#include "classify.h"
#include "postprocess.h"
#include "pose_3d.h"
#include "uart.h"

#define MODEL_FILE_POSE "/userdata/models/cnn_pose_detect/YOLOPose_inst.wk"
#define DETECT_OBJ_MAX     1
#define DRAW_RETC_THICK    8
#define DRAW_KEYPOINTS_THICK 8
#define POSE_FRM_WIDTH     640
#define POSE_FRM_HEIGHT    384
#define POSE_AVERAGE_NUM   27 // ai_infer里也要改

using namespace std;

static int objKeypoints_last[POSE_AVERAGE_NUM][17][3] = {{{0}}};
static int front = 0, rear = 0, is_solid = 0;
static PoseSmoother poseSmoother;
static unsigned long last_frame_time = 0;
static int SportsName = 0, SportsNumber = 0;

int is_send = 0, is_recv = 0;
char uartSendBuff[2048] = {0};
extern char uartReadBuff[];

static uint64_t get_current_time_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts); // 使用单调时钟避免系统时间变化影响
    return (uint64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

HI_S32 pose_detect::PoseDetectLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = YOLOPoseCreate(&self, MODEL_FILE_POSE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("load pose detect model, ret:%d\n", ret);

    Pose3DInit();

    return ret;
}

/*
 * 先进行预处理，再使用NNIE进行硬件加速推理，不支持层通过AI CPU进行计算
 * Perform preprocessing first, and then use NNIE for hardware accelerated inference,
 * and do not support layers to be calculated by AI CPU
 */
HI_S32 pose_detect::PoseDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    // SAMPLE_PRT("begin YOLOPoseCal\n");
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    IVE_IMAGE_S img;

    PoseDetectObjInfo objs[DETECT_OBJ_MAX] = {0};
    Pose3DInfo objs_3d[DETECT_OBJ_MAX] = {0};
    RectBox objBoxs[DETECT_OBJ_MAX] = {0};
    int objKeypoints[17][3] = {0};
    int objNum = 0;
    int count = 0;
    HI_S32 ret;

    last_frame_time = get_current_time_ns();

    ret = FrmToOrigImg(srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "for Frm2Img FAIL, ret=%x\n", ret);

    YOLOPoseCalImg(self, &img, objs, DETECT_OBJ_MAX, &objNum);
    // SAMPLE_PRT("objNum? %d\n", objNum);

    if (is_recv == 1) {
        process_string(uartReadBuff, &SportsName, &SportsNumber);
        // SAMPLE_PRT("SportsName? %d\n", SportsName);
        is_recv = 0;
    }
    // SAMPLE_PRT("SportsName? %d\n", SportsName);

    if (objNum > 0) {
        objBoxs[0] = objs[0].box;
        RectBoxTran(objBoxs, POSE_FRM_WIDTH, POSE_FRM_HEIGHT, dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height, 0, 0);
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_RED, DRAW_RETC_THICK); // Target hand objnum is equal to 1

        vector<Point2D> smoothedPoints = poseSmoother.smooth(objs[0].keypoint);
        for (int i = 0; i < 17; i++) {
            objKeypoints[i][0] = smoothedPoints[i].x;
            objKeypoints[i][1] = smoothedPoints[i].y;
            objKeypoints[i][2] = objs[0].keypoint[i][2];
            // SAMPLE_PRT("[%d, %d], ", objKeypoints[i][0], objKeypoints[i][1]);
        }
        KeypointsTran(objKeypoints, POSE_FRM_WIDTH, POSE_FRM_HEIGHT, dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height, 0, 0);
        MppFrmDrawKeypoints(dstFrm, objKeypoints, 1, RGB888_GREEN, DRAW_KEYPOINTS_THICK);

        rear++;
        rear %= POSE_AVERAGE_NUM;
        if (rear == front)
            front = (front + 1) % POSE_AVERAGE_NUM;

        if (front == POSE_AVERAGE_NUM - 1) {
            is_solid = 1;
        }

        for (int i = 0; i < 17; i++) {
            objKeypoints_last[rear][i][0] = objKeypoints[i][0];
            objKeypoints_last[rear][i][1] = 1080 - objKeypoints[i][1];
            objKeypoints_last[rear][i][2] = objKeypoints[i][2];
            // SAMPLE_PRT("[%d, %d]\n", objKeypoints_last[rear][i][0], objKeypoints_last[rear][i][1]);
        }

        if (is_solid) {
            ret = Pose3DCal(objKeypoints_last, objs_3d, front);
            SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
            if (SportsName != 0)
                classify_and_count(objKeypoints, &objs_3d[0], SportsName);
        }
    }
    else {
        memset(objKeypoints_last, 0, sizeof(objKeypoints_last));
        front = 0;
        rear = 0;
        is_solid = 0;

        poseSmoother.resetAll();
    }

    unsigned long current_frame_time = get_current_time_ns();
    float delta_time = (float)(current_frame_time - last_frame_time) / 1e9f; // 转换为秒
    last_frame_time = current_frame_time;
    float fps = 1.0f / delta_time;
    SAMPLE_PRT("Frame Time: %.4fms, FPS: %.2f\n", delta_time * 1000, fps);

    return ret;
}

HI_S32 pose_detect::PoseDetectUnload(uintptr_t model)
{
    YOLOPoseDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    SAMPLE_PRT("unload YOLOPose model success\n");
    Pose3DExit();
    SAMPLE_PRT("unload Pose3D model success\n");

    return HI_SUCCESS;
}