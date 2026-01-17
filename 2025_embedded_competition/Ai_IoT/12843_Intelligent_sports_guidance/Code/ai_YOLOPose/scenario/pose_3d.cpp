//
// Created by cTony on 2025/6/23.
//
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "sample_comm_nnie.h"
#include "ai_infer_process.h"
#include "media_ai.h"

#define MODEL_FILE_POSE3D "/userdata/models/cnn_pose_detect/MMPose_inst.wk"

#if __cplusplus
extern "C" {
#endif

static uintptr_t g_VideoPose3DModel = 0;

static HI_S32 Pose3DLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = Pose3DCreate(&self, MODEL_FILE_POSE3D);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Pose3DLoad ret:%d\n", ret);

    return ret;
}

HI_S32 Pose3DInit()
{
    return Pose3DLoad(&g_VideoPose3DModel);
}

HI_S32 Pose3DCal(int Keypoints[][17][3], Pose3DInfo *resArr, int front)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)g_VideoPose3DModel;
    int ret = Pose3DCalPoints(self, Keypoints, resArr, front);
    if (ret < 0) {
        SAMPLE_PRT("Pose3DCal FAIL, for cal FAIL, ret:%d\n", ret);
    }
    return ret;
}

static HI_S32 Pose3DUnload(uintptr_t model)
{
    Pose3DDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

HI_S32 Pose3DExit()
{
    return Pose3DUnload(g_VideoPose3DModel);
}

#ifdef __cplusplus
}
#endif