//
// Created by cTony on 2025/5/20.
//
#include <iostream>
#include "unistd.h"
#include "sdk.h"
#include "media_ai.h"
#include "media_self.h"

using namespace std;

static void AI_Usage(char* pchPrgName)
{
    printf("Usage : %s <index> \n", pchPrgName);
    printf("index:\n");
    printf("\t 0) Cnn Pose(YOLOv8s-pose).\n");
}

int main(int argc, char *argv[])
{
    HI_S32 s32Ret = HI_FAILURE;
    pthread_t threadId = 0;
    media_self mediaOpencv;
    if (argc < 2 || argc > 2) { // argc indicates the number of parameters
        AI_Usage(argv[0]);
        return HI_FAILURE;
    }
    if (!strncmp(argv[1], "-h", 2)) { // 2: used to compare the first 2 characters
        AI_Usage(argv[0]);
        return HI_SUCCESS;
    }
    sdk_init();
    /*
     * MIPI为GPIO55，开启液晶屏背光
     * MIPI is GPIO55, Turn on the backlight of the LCD screen
     */
    system("cd /sys/class/gpio/;echo 55 > export;echo out > gpio55/direction;echo 1 > gpio55/value");

    switch (*argv[1]) {
        case '0':
            mediaOpencv.MEDIA_POSE_DETECT();
            break;
        default:
            AI_Usage(argv[0]);
            break;
    }
    sdk_exit();
    SAMPLE_PRT("\nsdk exit success\n");
    return s32Ret;
}