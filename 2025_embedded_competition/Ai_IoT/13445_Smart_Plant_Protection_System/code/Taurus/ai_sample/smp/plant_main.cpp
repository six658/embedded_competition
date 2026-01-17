#include <iostream>
#include "unistd.h"
#include "sdk.h"
#include "plant_ai.h"
#include "wifi.h"
/*
 * 函数：显示用法
 * function: show usage
 */
static void PLANT_AI_Usage(void)
{
    printf("index:\n");
    printf("plant_classify.\n");
}


/*
 * 函数：palnt_ai主函数
 * function : palnt_ai main function
 */
int main(void)
{
    PLANT_AI_Usage();

    sdk_init();

    /*
    * MIPI为GPIO55，开启液晶屏背光
    * MIPI is GPIO55, Turn on the backlight of the LCD screen
    */
    system("cd /sys/class/gpio/;echo 55 > export;echo out > gpio55/direction;echo 1 > gpio55/value");

    PLANT_DETECT();     //主函数0：植物识别


    sdk_exit();

    return 0;
}
