#include "uart1.h"
#include "make_coffee_handle.h"
#include <stdio.h>
#include <unistd.h>
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "PCA9685_control.h"
#include "spi_HX711.h"
#include "uart1.h"

#define MAKE_COFFEE_SLEEP_HANDLE_SLEEP 100

extern make_coffee_struct coffee_uart1;
extern uint8_t UART1_recieve_flag;
extern float initial_weight;
extern float initial_weight_0;
extern float weight_g;
extern flag_Hx711 flag_Hx711_1;
extern short delta_water_weight_set;
extern uint8_t Bujin_Enable;

make_coffee_state_machine state_machine_1;
coffee_machine_data data1;
extern uint16_t time_cnt;
extern uart1_test_struct test1;
extern uint8_t UART2_Tx_flag;

int flag_time_block = 1;
extern int alarm_flag;

void State_reflect(coffee_machine_data* data)
{
    if(data->Duoji2 == 1)
    {
        Bujin_Enable = 1;
    }
    else
        Bujin_Enable = 0;
    test1.Duoji1 = data->Duoji1;
    test1.Bujin_pos = data->Bujin_pos;
    test1.temp_set = data->temp_set_now;
    UART2_Tx_flag = 1;

}

void make_coffee_handle_Task(void)
{
    state_machine_1 = SLEEP;
    
    
    while(1)
    {
        switch (state_machine_1)
        {
        case SLEEP:
            time_cnt = 0;
            data1.Duoji1 = DUOJI1_CENTER_POS;
            data1.Duoji2 = DUOJI2_STOP;
            data1.water_limit = 0;
            data1.Bujin_pos = BUJIN_STAY;
            data1.water_speed = 0;
            data1.temp_set_now = 80;
            flag_time_block = 1;
            State_reflect(&data1);
            if(UART1_recieve_flag)
            {
                if(coffee_uart1.mode == 0)
                    state_machine_1 = SLEEP;
                else if(coffee_uart1.mode == 1)
                    state_machine_1 = HUOSHAN;
                else if(coffee_uart1.mode == 2)
                    state_machine_1 = YIDAOLIU;
                else if(coffee_uart1.mode == 3)
                    state_machine_1 = SANDUANSHI;
                else if(coffee_uart1.mode == 4)
                    state_machine_1 = SILIUFA;
                // else if(coffee_uart1.mode == 5)
                //     state_machine_1 = POTWARM;
                else
                    state_machine_1 = SLEEP;
                UART1_recieve_flag = 0;
                printf("coffee mode changed as %d\n",state_machine_1);
                
            }
            break;
        
        // case POTWARM:
        //     if(time_cnt<200) //闷蒸阶段
        //     {
        //         if(time_cnt == 0)
        //         {
        //             printf("pot warm state");
        //             initial_weight = weight_g;
        //             initial_weight_0 = weight_g;
        //             delta_water_weight_set = 50;
        //             flag_Hx711_1.flag_water_flowing = 1;
        //             flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
        //         }
        //         data1.Duoji1 = DUOJI1_MIDDLE_POS;
        //         data1.Duoji2 = DUOJI2_POSTIVE;
        //         data1.water_limit = 50;
        //         data1.Bujin_pos = BUJIN_MIDDLE;
        //         data1.water_speed = 6;
        //         data1.temp_set_now = 80;
        //         State_reflect(&data1);
        //     }
        //     else if(time_cnt>=200)
        //     {
        //         printf("pot warm done");
        //         time_cnt = 0;
        //         state_machine_1 = SLEEP;
        //         data1.Duoji1 = DUOJI1_CENTER_POS;
        //         data1.Duoji2 = DUOJI2_STOP;
        //         data1.water_limit = 0;
        //         data1.Bujin_pos = BUJIN_MIDDLE;
        //         data1.water_speed = 0;
        //         data1.temp_set_now = 80;
        //         State_reflect(&data1);
        //     }
        //     else
        //     {
        //         time_cnt = 0;
        //         state_machine_1 = SLEEP;
        //         data1.Duoji1 = DUOJI1_CENTER_POS;
        //         data1.Duoji2 = DUOJI2_STOP;
        //         data1.water_limit = 0;
        //         data1.Bujin_pos = BUJIN_MIDDLE;
        //         data1.water_speed = 0;
        //         data1.temp_set_now = 80;
        //         State_reflect(&data1);
        //     }
        //     time_cnt++;
        //     break;
        case HUOSHAN:
            
            if(time_cnt<350) //闷蒸阶段
            {
                if(time_cnt == 0)
                {
                    printf("Waiting for powder");
                    flag_time_block = 1;
                    initial_weight = weight_g;
                    initial_weight_0 = weight_g;
                    data1.Duoji1 = DUOJI1_CENTER_POS;
                    data1.Duoji2 = DUOJI2_STOP;
                    data1.water_limit = 0;
                    data1.Bujin_pos = BUJIN_STAY;
                    data1.water_speed = 0;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                    time_cnt++;
                    // delta_water_weight_set = coffee_uart1.water_1 /6;
                    // flag_Hx711_1.flag_water_flowing = 1;
                    // flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                if(time_cnt == 1)
                {
                    if(weight_g - initial_weight >=coffee_uart1.powder)
                    {
                        flag_time_block = 0;
                        alarm_flag = 1;
                        UART2_Tx_flag = 1;
                    }
                    else
                    {
                        break;
                    }
                }
                if(time_cnt >= 50)
                {
                    if(time_cnt == 50)
                    {
                        printf("Huoshan state 1");
                        initial_weight = weight_g;
                        initial_weight_0 = weight_g;
                        delta_water_weight_set = coffee_uart1.water_1 /6;
                        flag_Hx711_1.flag_water_flowing = 1;
                        flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                    }
                    data1.Duoji1 = DUOJI1_MIDDLE_POS;
                    data1.Duoji2 = DUOJI2_POSTIVE;
                    data1.water_limit = coffee_uart1.water_1 /6;
                    data1.Bujin_pos = BUJIN_MIDDLE;
                    data1.water_speed = coffee_uart1.speed;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                }
            }
            else if(time_cnt>=350 && time_cnt <1550)
            {
                if(time_cnt == 350)
                {
                    printf("Huoshan state 2");
                    initial_weight = weight_g;
                    delta_water_weight_set = coffee_uart1.water_1 - coffee_uart1.water_1 /6;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_SMALL_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = coffee_uart1.water_1 - coffee_uart1.water_1 /6;
                data1.Bujin_pos = BUJIN_LOW;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=1550)
            {
                printf("Huoshan done");
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            else
            {
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            if(flag_time_block==0)
                time_cnt++;
            break;
        case YIDAOLIU:
            
            if(time_cnt<350) //闷蒸阶段
            {
                if(time_cnt == 0)
                {
                    printf("Waiting for powder");
                    flag_time_block = 1;
                    initial_weight = weight_g;
                    initial_weight_0 = weight_g;
                    data1.Duoji1 = DUOJI1_CENTER_POS;
                    data1.Duoji2 = DUOJI2_STOP;
                    data1.water_limit = 0;
                    data1.Bujin_pos = BUJIN_STAY;
                    data1.water_speed = 0;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                    time_cnt++;
                    // delta_water_weight_set = coffee_uart1.water_1 /6;
                    // flag_Hx711_1.flag_water_flowing = 1;
                    // flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                if(time_cnt == 1)
                {
                    if(weight_g - initial_weight >=coffee_uart1.powder)
                    {
                        flag_time_block = 0;
                        alarm_flag = 1;
                        UART2_Tx_flag = 1;
                    }
                    else
                    {
                        break;
                    }
                }
                if(time_cnt >=50)
                {
                    if(time_cnt == 50)
                    {
                        printf("Yidaoliu state 1");
                        initial_weight_0 = weight_g;
                        initial_weight = weight_g;
                        delta_water_weight_set = coffee_uart1.water_1 /6;
                        flag_Hx711_1.flag_water_flowing = 1;
                        flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                    }
                    data1.Duoji1 = DUOJI1_MIDDLE_POS;
                    data1.Duoji2 = DUOJI2_POSTIVE;
                    data1.water_limit = coffee_uart1.water_1 /6;
                    data1.Bujin_pos = BUJIN_MIDDLE;
                    data1.water_speed = coffee_uart1.speed;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                }
            }
            else if(time_cnt>=350 && time_cnt <1250)
            {
                
                if(time_cnt == 350)
                {
                    printf("Yidaoliu state 2");
                    initial_weight = weight_g;
                    delta_water_weight_set = coffee_uart1.water_1 - coffee_uart1.water_1 /6;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = coffee_uart1.water_1 - coffee_uart1.water_1 /6;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=1250)
            {
                printf("Yidaoliu done");
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            else
            {
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            if(flag_time_block==0)
                time_cnt++;
            break;
        
        case SANDUANSHI:
            
            if(time_cnt<350) //闷蒸阶段
            {
                if(time_cnt == 0)
                {
                    printf("Waiting for powder");
                    flag_time_block = 1;
                    initial_weight = weight_g;
                    initial_weight_0 = weight_g;
                    data1.Duoji1 = DUOJI1_CENTER_POS;
                    data1.Duoji2 = DUOJI2_STOP;
                    data1.water_limit = 0;
                    data1.Bujin_pos = BUJIN_STAY;
                    data1.water_speed = 0;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                    time_cnt++;
                    // delta_water_weight_set = coffee_uart1.water_1 /6;
                    // flag_Hx711_1.flag_water_flowing = 1;
                    // flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                if(time_cnt == 1)
                {
                    if(weight_g - initial_weight >=coffee_uart1.powder)
                    {
                        flag_time_block = 0;
                        alarm_flag = 1;
                        UART2_Tx_flag = 1;
                    }
                    else
                    {
                        break;
                    }
                }
                if(time_cnt>=50)
                {
                    if(time_cnt == 50)
                    {
                        printf("Sanduanshi state 1");
                        initial_weight_0 = weight_g;
                        initial_weight = weight_g;
                        delta_water_weight_set = coffee_uart1.water_1;
                        flag_Hx711_1.flag_water_flowing = 1;
                        flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                    }
                    data1.Duoji1 = DUOJI1_MIDDLE_POS;
                    data1.Duoji2 = DUOJI2_POSTIVE;
                    data1.water_limit = coffee_uart1.water_1;
                    data1.Bujin_pos = BUJIN_MIDDLE;
                    data1.water_speed = coffee_uart1.speed;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                }
            }
            else if(time_cnt>=350 && time_cnt <950)
            {
                if(time_cnt == 350)
                {
                    printf("Sanduanshi state 2");
                    initial_weight = weight_g;
                    delta_water_weight_set = coffee_uart1.water_2;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = coffee_uart1.water_2;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_2;
                State_reflect(&data1);
            }
            else if(time_cnt>=950 && time_cnt <1850)
            {
                if(time_cnt == 950)
                {
                    printf("Sanduanshi state 3");
                    initial_weight = weight_g;
                    delta_water_weight_set = coffee_uart1.water_3;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_SMALL_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = coffee_uart1.water_3;
                data1.Bujin_pos = BUJIN_HIGH;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_3;
                State_reflect(&data1);
            }
            else if(time_cnt>=1850)
            {
                printf("Sanduanshi done");
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            else
            {
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            if(flag_time_block==0)
                time_cnt++;
            break;
        case SILIUFA:
            
            if(time_cnt<500) //闷蒸阶段
            {
                if(time_cnt == 0)
                {
                    printf("Waiting for powder");
                    flag_time_block = 1;
                    initial_weight = weight_g;
                    initial_weight_0 = weight_g;
                    data1.Duoji1 = DUOJI1_CENTER_POS;
                    data1.Duoji2 = DUOJI2_STOP;
                    data1.water_limit = 0;
                    data1.Bujin_pos = BUJIN_STAY;
                    data1.water_speed = 0;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                    time_cnt++;
                    // delta_water_weight_set = coffee_uart1.water_1 /6;
                    // flag_Hx711_1.flag_water_flowing = 1;
                    // flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                if(time_cnt == 1)
                {
                    if(weight_g - initial_weight >=coffee_uart1.powder)
                    {
                        flag_time_block = 0;
                        alarm_flag = 1;
                        UART2_Tx_flag = 1;
                    }
                    else
                    {
                        break;
                    }
                }
                if(time_cnt >=50)
                {
                    if(time_cnt == 50)
                    {
                        printf("Siliufa state 1");
                        initial_weight_0 = weight_g;
                        initial_weight = weight_g;
                        delta_water_weight_set = 2*coffee_uart1.water_1 /10;
                        flag_Hx711_1.flag_water_flowing = 1;
                        flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                    }
                    data1.Duoji1 = DUOJI1_MIDDLE_POS;
                    data1.Duoji2 = DUOJI2_POSTIVE;
                    data1.water_limit = 2*coffee_uart1.water_1 /10;
                    data1.Bujin_pos = BUJIN_MIDDLE;
                    data1.water_speed = coffee_uart1.speed;
                    data1.temp_set_now = coffee_uart1.temp_1;
                    State_reflect(&data1);
                }
            }
            else if(time_cnt>=500 && time_cnt <950)
            {
                if(time_cnt == 500)
                {
                    initial_weight = weight_g;
                    delta_water_weight_set = 2*coffee_uart1.water_1 /10;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = 2*coffee_uart1.water_1 /10;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=950 && time_cnt <1400)
            {
                if(time_cnt == 950)
                {
                    printf("Siliufa state 2");
                    initial_weight = weight_g;
                    delta_water_weight_set = 2*coffee_uart1.water_1 /10;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = 2*coffee_uart1.water_1 /10;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=1400 && time_cnt <1850)
            {
                if(time_cnt == 1400)
                {
                    initial_weight = weight_g;
                    delta_water_weight_set = 2*coffee_uart1.water_1 /10;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = 2*coffee_uart1.water_1 /10;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=1850 && time_cnt <2300)
            {
                if(time_cnt == 1850)
                {
                    initial_weight = weight_g;
                    delta_water_weight_set = 2*coffee_uart1.water_1 /10;
                    flag_Hx711_1.flag_water_flowing = 1;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                }
                data1.Duoji1 = DUOJI1_MIDDLE_POS;
                data1.Duoji2 = DUOJI2_POSTIVE;
                data1.water_limit = 2*coffee_uart1.water_1 /10;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = coffee_uart1.speed;
                data1.temp_set_now = coffee_uart1.temp_1;
                State_reflect(&data1);
            }
            else if(time_cnt>=2300)
            {
                printf("Siliufa done");
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            else
            {
                time_cnt = 0;
                state_machine_1 = SLEEP;
                data1.Duoji1 = DUOJI1_CENTER_POS;
                data1.Duoji2 = DUOJI2_STOP;
                data1.water_limit = 0;
                data1.Bujin_pos = BUJIN_MIDDLE;
                data1.water_speed = 0;
                data1.temp_set_now = 80;
                State_reflect(&data1);
            }
            if(flag_time_block==0)
                time_cnt++;
            break;
        
        default:
            time_cnt = 0;
            state_machine_1 = SLEEP;
            break;
        }
        TaskMsleep(MAKE_COFFEE_SLEEP_HANDLE_SLEEP);
    }

}

void make_coffee_handle_SampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "make_coffee_handle_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // ��ջ��СΪ1024*5,stack size 1024*5
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)make_coffee_handle_Task, NULL, &attr) == NULL) {
        printf("[GA12N205Task] Failed to create make_coffee_handle_Task!\n");
    }
}

APP_FEATURE_INIT(make_coffee_handle_SampleEntry);