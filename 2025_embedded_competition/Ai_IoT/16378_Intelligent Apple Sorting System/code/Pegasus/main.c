#include "ohos_init.h"
#include <stdio.h>

#include "uart_ex.h"
// #include "oled_demo.h"

void SUT327_demo()
{
    printf("3861 start!\n");
    UartTransmit();
    // OledDemo();
}
SYS_RUN(SUT327_demo);



