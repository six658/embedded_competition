#include "bozhong.h"
void bozhong_init(void)
{
    uapi_gpio_init();
    uapi_gpio_set_dir(0,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(1,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(2,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(3,GPIO_DIRECTION_OUTPUT);
}
void BOZHONG(int step4)
{
    bozhong_init();
    for(int i=0;i<8;i+=(8/step4))
    {
        switch(i)
        {
            case 7: IN1_A(1);IN2_B(0);IN3_C(0);IN4_D(0);break;
            case 6: IN1_A(1);IN2_B(1);IN3_C(0);IN4_D(0);break;
            case 5: IN1_A(0);IN2_B(1);IN3_C(0);IN4_D(0);break;
            case 4: IN1_A(0);IN2_B(1);IN3_C(1);IN4_D(0);break;
            case 3: IN1_A(0);IN2_B(0);IN3_C(1);IN4_D(0);break;
            case 2: IN1_A(0);IN2_B(0);IN3_C(1);IN4_D(1);break;
            case 1: IN1_A(0);IN2_B(0);IN3_C(0);IN4_D(1);break;
            case 0: IN1_A(1);IN2_B(0);IN3_C(0);IN4_D(1);break;

        }
        osDelay(1);
    }
    
}
