#include<stdio.h>
#include<string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "iot_config.h"
#include "iot_profile.h"
// char *payload;
int a;
extern char* payload_out;
// extern int test(char* msg1);
hi_void IotPublishSample1(int Bookstatus)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        .reportAction.subDeviceActionBorrow = "Borrow",
        .reportAction.BorrowStatus = Bookstatus, 
    };
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
void OUT(void)
{
    a=test(payload_out);
    if(a==3)
    {
        printf("Row:%d Column:%d\n",iot_Get_Row(),iot_Get_Column());
    }
    if(a==2)
    {
        printf("BOOKNO:%d\n",iot_Get_BookNo());
    }
    if(a==1)
    {
        printf("Start Follow!");
    }
}
