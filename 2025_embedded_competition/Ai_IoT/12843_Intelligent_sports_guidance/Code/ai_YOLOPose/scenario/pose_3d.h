//
// Created by cTony on 2025/6/23.
//

#ifndef POSE_3D_H
#define POSE_3D_H

#include <iostream>
#include "sample_comm_nnie.h"

#if __cplusplus
extern "C" {
#endif

HI_S32 Pose3DInit();

HI_S32 Pose3DCal(int Keypoints[][17][3], Pose3DInfo *resArr, int front);

HI_S32 Pose3DExit();

#ifdef __cplusplus
}
#endif
#endif //POSE_3D_H
