#include "sdk.h"

#include "media.h"
#include "utils.h"

#include "model.h"
#include "task.h"
#include "rtsp_ai.h"
#include "switch.h"


extern MODEL_OUT_DEVICE_E g_eOutDevice;


int main(int argc, char *argv[])
{
    HI_S32 s32Ret = HI_FAILURE;
    sdk_init();
    
    /*
     * MIPI为GPIO55，开启液晶屏背光
     * MIPI is GPIO55, Turn on the backlight of the LCD screen
     */
    system("cd /sys/class/gpio/;echo 55 > export;echo out > gpio55/direction;echo 1 > gpio55/value");

    int* pfd;
    int switch_id;
    InitSwitch();
    printf("Press switch F1 to use MIPI screen, or F2 to use RTSP~\n");
    while(1){
        switch_id = GetPressedSwitch();
        if(switch_id != -1) break;
    }
    if(switch_id == SWITCH_1)   g_eOutDevice = MODEL_OUT_MIPI;
    else if(switch_id == SWITCH_2)  g_eOutDevice = MODEL_OUT_RTSP;
    
    s32Ret = StartVideo(pfd);
    UnbindVPSSandVO();
    
    if(g_eOutDevice == MODEL_OUT_RTSP) RTSPInit();
    
    LoadModel();
    PrintModelInfo();
    InitNNIE();
    InitAIResultStorage();

    PrePostProcessThreadStart();
    EnhanceThreadStart();    
    
    while(GetPressedSwitch() == -1) usleep(50000);
    
    EnhanceThreadStop();
    PrePostProcessThreadStop();

    DeinitAIResultStorage();
    DeinitNNIE();
    UnloadModel();
    if(g_eOutDevice == MODEL_OUT_RTSP) RTSPDeInit();
    
    s32Ret = StopVideo(*pfd);
    DeinitSwitch();

    system("echo 0 > /sys/class/gpio/gpio55/value");
    sdk_exit();
    SAMPLE_PRT("\nsdk exit success\n");
    return s32Ret;
}
