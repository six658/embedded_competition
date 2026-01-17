#include "bj.h"
/*void bjinit(void)
{
    bj_init_driver_lr_right(int step3)
 
    uapi_gpio_init();
    uapi_gpio_set_dir(0,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(1,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(2,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(3,GPIO_DIRECTION_OUTPUT);
}*/
void bjinit_on_off(void)
{
    
 
    uapi_gpio_init();
    uapi_gpio_set_dir(11,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(12,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(13,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(14,GPIO_DIRECTION_OUTPUT);
}

void bjinit_left_right(void)
{

    uapi_gpio_init();
    uapi_gpio_set_dir(0,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(1,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(2,GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(3,GPIO_DIRECTION_OUTPUT);
 


}

/*
void bjy_advance(uint8_t step,uint8_t dir,uint8_t angle,uint8_t sta)
{
    bjinit();
    int i = 0;
    uint16_t j = 0;
    if(sta == 1)
    {
        if(dir == 1)
        {
            for(j = 0;j< 64*angle/45;j++)
            {
                for(i =0;i<8;i+=(8/step))
                {
                    switch (i)
                    {
                        case 0: IN1(1);IN2(0);IN3(0);IN4(0);break;
                        case 1: IN1(1);IN2(1);IN3(0);IN4(0);break;
                        case 2: IN1(0);IN2(1);IN3(0);IN4(0);break;
                        case 3: IN1(0);IN2(1);IN3(1);IN4(0);break;
                        case 4: IN1(0);IN2(0);IN3(1);IN4(0);break;
                        case 5: IN1(0);IN2(0);IN3(1);IN4(1);break;
                        case 6: IN1(0);IN2(0);IN3(0);IN4(1);break;
                        case 7: IN1(1);IN2(0);IN3(0);IN4(1);break;
                    }
                    //osal_msleep(1000);
                    osDelay(1);
                }
            }
        }
        else{
            for(j = 0;j< 64*angle/45;j++)
            {
                for(i=0;i<8;i+=(8/step))
                {
                    switch (i)
                    {
                        case 0: IN1(1);IN2(0);IN3(0);IN4(1);break;
                        case 1: IN1(0);IN2(0);IN3(0);IN4(1);break;
                        case 2: IN1(0);IN2(0);IN3(1);IN4(1);break;
                        case 3: IN1(0);IN2(0);IN3(1);IN4(0);break;
                        case 4: IN1(0);IN2(1);IN3(1);IN4(0);break;
                        case 5: IN1(0);IN2(1);IN3(0);IN4(0);break;
                        case 6: IN1(1);IN2(1);IN3(0);IN4(0);break;
                        case 7: IN1(1);IN2(0);IN3(0);IN4(1);break;
                    }
                    osDelay(1);
                }

        }

    } 
}
}
void bj_init_driver_left(int step1)
{
    bjinit();
    for(int i=0;i<8;i+=(8/step1))
    {
        switch(i)
        {
            case 0: IN1(1);IN2(0);IN3(0);IN4(0);break;
            case 1: IN1(1);IN2(1);IN3(0);IN4(0);break;
            case 2: IN1(0);IN2(1);IN3(0);IN4(0);break;
            case 3: IN1(0);IN2(1);IN3(1);IN4(0);break;
            case 4: IN1(0);IN2(0);IN3(1);IN4(0);break;
            case 5: IN1(0);IN2(0);IN3(1);IN4(1);break;
            case 6: IN1(0);IN2(0);IN3(0);IN4(1);break;
            case 7: IN1(1);IN2(0);IN3(0);IN4(1);break;
        }
                    //osal_msleep(1000);
        osDelay(1);
    }
    
}
void bj_init_driver_right(int step2)
{
    bjinit();
    for(int i=0;i<8;i+=(8/step2))
    {
        switch(i)
        {
            case 7: IN1(1);IN2(0);IN3(0);IN4(0);break;
            case 6: IN1(1);IN2(1);IN3(0);IN4(0);break;
            case 5: IN1(0);IN2(1);IN3(0);IN4(0);break;
            case 4: IN1(0);IN2(1);IN3(1);IN4(0);break;
            case 3: IN1(0);IN2(0);IN3(1);IN4(0);break;
            case 2: IN1(0);IN2(0);IN3(1);IN4(1);break;
            case 1: IN1(0);IN2(0);IN3(0);IN4(1);break;
            case 0: IN1(1);IN2(0);IN3(0);IN4(1);break;
        }
                    //osal_msleep(1000);
        osDelay(1);
    }
}
*/
void bj_init_driver_lr_right(int step3)
{
    
    bjinit_left_right();
    for(int i=0;i<8;i+=(8/step3))
    {
        switch(i)
        {
            case 7: IN1_LR(1);IN2_LR(0);IN3_LR(0);IN4_LR(0);break;
            case 6: IN1_LR(1);IN2_LR(1);IN3_LR(0);IN4_LR(0);break;
            case 5: IN1_LR(0);IN2_LR(1);IN3_LR(0);IN4_LR(0);break;
            case 4: IN1_LR(0);IN2_LR(1);IN3_LR(1);IN4_LR(0);break;
            case 3: IN1_LR(0);IN2_LR(0);IN3_LR(1);IN4_LR(0);break;
            case 2: IN1_LR(0);IN2_LR(0);IN3_LR(1);IN4_LR(1);break;
            case 1: IN1_LR(0);IN2_LR(0);IN3_LR(0);IN4_LR(1);break;
            case 0: IN1_LR(1);IN2_LR(0);IN3_LR(0);IN4_LR(1);break;
        }
        osDelay(1);
    }
}
void bj_init_driver_lr_left(int step4)
{
    
    bjinit_left_right();
    for(int i=0;i<8;i+=(8/step4))
    {
        switch(i)
        {
            case 0: IN1_LR(1);IN2_LR(0);IN3_LR(0);IN4_LR(0);break;
            case 1: IN1_LR(1);IN2_LR(1);IN3_LR(0);IN4_LR(0);break;
            case 2: IN1_LR(0);IN2_LR(1);IN3_LR(0);IN4_LR(0);break;
            case 3: IN1_LR(0);IN2_LR(1);IN3_LR(1);IN4_LR(0);break;
            case 4: IN1_LR(0);IN2_LR(0);IN3_LR(1);IN4_LR(0);break;
            case 5: IN1_LR(0);IN2_LR(0);IN3_LR(1);IN4_LR(1);break;
            case 6: IN1_LR(0);IN2_LR(0);IN3_LR(0);IN4_LR(1);break;
            case 7: IN1_LR(1);IN2_LR(0);IN3_LR(0);IN4_LR(1);break;
        }
        osDelay(1);
    } 
}
void bj_init_driver_of_on(int step5)
{
    
    bjinit_on_off();
    for(int i=0;i<8;i+=(8/step5))
    {
        switch(i)
        {
            case 7: IN1_OF(1);IN2_OF(0);IN3_OF(0);IN4_OF(0);break;
            case 6: IN1_OF(1);IN2_OF(1);IN3_OF(0);IN4_OF(0);break;
            case 5: IN1_OF(0);IN2_OF(1);IN3_OF(0);IN4_OF(0);break;
            case 4: IN1_OF(0);IN2_OF(1);IN3_OF(1);IN4_OF(0);break;
            case 3: IN1_OF(0);IN2_OF(0);IN3_OF(1);IN4_OF(0);break;
            case 2: IN1_OF(0);IN2_OF(0);IN3_OF(1);IN4_OF(1);break;
            case 1: IN1_OF(0);IN2_OF(0);IN3_OF(0);IN4_OF(1);break;
            case 0: IN1_OF(1);IN2_OF(0);IN3_OF(0);IN4_OF(1);break;
        }
        osDelay(1);
    }
}
void bj_init_driver_of_off(int step4)
{
    
    bjinit_on_off();
    for(int i=0;i<8;i+=(8/step4))
    {
        switch(i)
        {
            case 0: IN1_OF(1);IN2_OF(0);IN3_OF(0);IN4_OF(0);break;
            case 1: IN1_OF(1);IN2_OF(1);IN3_OF(0);IN4_OF(0);break;
            case 2: IN1_OF(0);IN2_OF(1);IN3_OF(0);IN4_OF(0);break;
            case 3: IN1_OF(0);IN2_OF(1);IN3_OF(1);IN4_OF(0);break;
            case 4: IN1_OF(0);IN2_OF(0);IN3_OF(1);IN4_OF(0);break;
            case 5: IN1_OF(0);IN2_OF(0);IN3_OF(1);IN4_OF(1);break;
            case 6: IN1_OF(0);IN2_OF(0);IN3_OF(0);IN4_OF(1);break;
            case 7: IN1_OF(1);IN2_OF(0);IN3_OF(0);IN4_OF(1);break;
        }
        osDelay(1);
    } 
}