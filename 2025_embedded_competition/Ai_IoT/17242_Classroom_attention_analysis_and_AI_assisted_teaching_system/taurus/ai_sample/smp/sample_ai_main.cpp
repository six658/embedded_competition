
/*
 * 该cpp文件为ai sample的主函数文件，通过编译ai sample会生成一个可执行文件，可通过
 * ./可执行文件+index方式可以选择运行相关场景。index 0代表运行纯人脸检测（重构版），
 * index 1代表运行人脸检测+注意力分类。可通过enter键进行退出。
 *
 * The cpp file is the main function file of the ai sample.
 * After compiling the ai sample, an executable file will be generated.
 * You can choose to run related scenarios through the ./executable file+index method.
 * Index 0 means running pure face detection (refactored version), 
 * index 1 means running face detection + attention classify.
 * It can be exited by pressing the enter key.
 */

#include <iostream>
#include "unistd.h"
#include "sdk.h"
#include "sample_media_ai.h"

using namespace std;

/*
 * 函数：显示用法
 * function: show usage
 */
static void SAMPLE_AI_Usage(char* pchPrgName)
{
    printf("Usage : %s <index> \n", pchPrgName);
    printf("index:\n");
    printf("\t 0) pure face detection (refactored yolov3).\n");
    printf("\t 1) face detect + attention classify (yolov3+resnet18+cbam).\n");
    printf("\t 2) enhanced face detection with real-time display (yolov3 + drawing).\n");
}

/*
 * 函数：ai sample主函数
 * function : ai sample main function
 */
int main(int argc, char *argv[])
{
    HI_S32 s32Ret = HI_FAILURE;
    if (argc < 2 || argc > 2) { // 2: argc indicates the number of parameters
        SAMPLE_AI_Usage(argv[0]);
        return HI_FAILURE;
    }

    if (!strncmp(argv[1], "-h", 2)) { // 2: used to compare the first 2 characters
        SAMPLE_AI_Usage(argv[0]);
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
            printf("Starting pure face detection demo (refactored version)...\n");
            s32Ret = SAMPLE_MEDIA_FACE_DETECTION_ONLY();
            break;

        // case '1':
        //     printf("Starting face detection + attention classify demo (yolov3+resnet18+cbam)...\n");
        //     s32Ret = ();
        //     break;
        default:
            SAMPLE_AI_Usage(argv[0]);
            break;
    }
    
    sdk_exit();
    SAMPLE_PRT("\nsdk exit success\n");
    return s32Ret;
}
