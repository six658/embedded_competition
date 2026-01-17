/**
 ****************************************************************************************************
 * @file        demo.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2022-06-21
 * @brief       ATK-MW510模块发送短信实验
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 Mini Pro H750开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#include "demo.h"
#include "./BSP/ATK_MW510/atk_mw510.h"
#include "./BSP/LED/led.h"
#include "./BSP/KEY/key.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"

#define DEMO_NUMBER1 "13308484341"//司机号码
#define DEMO_NUMBER2 "15573179068"//管理员
//超载司机
#define DEMO_MSG1    "5c0a656c768453f8673a5e08508560a8597dff0c7ecf68c06d4b60a89a7e9a7676848f66724c53f74e3a002a002a002a002a002a002a76848f668f86ff0c5b9e96454eba65708d8551fa68388f7d4eba6570ff0c8bf797608fb9505c8f66ff0c8fdb884c683867e53002"
//超载管理员
#define DEMO_MSG2    "5c0a656c76847ba174065458ff0c60a8597dff0c7ecf68c06d4b8f66724c53f74e3a002a002a002a002a002a002aff0c9a7e9a7654584e3a002a002a002a76848f668f86201c8d858f7d201dff0c8bf780547cfb53f8673a5e0850858fdb4e006b6568385b9e3002"
//遗留孩童司机
#define DEMO_MSG3 "5c0a656c768453f8673a5e08508560a8597dff0c7ecf68c06d4b60a89a7e9a7676848f66724c53f74e3a002a002a002a002a002a002a76848f668f866709905775595b697ae5ff0c8bf7683867e53002"
//遗留孩童管理员
#define DEMO_MSG4  "5c0a656c76847ba174065458ff0c60a8597dff0c7ecf68c06d4b8f66724c53f74e3a002a002a002a002a002a002aff0c9a7e9a7654584e3a002a002a002a76848f668f86201c6709905775595b697ae5201dff0c8bf780547cfb53f8673a5e0850858fdb4e006b6568385b9e3002"
/**
 * @brief       例程演示入口函数
 * @param       无
 * @retval      无
 */
void demo_run(void)//超载
{
    uint8_t ret;
  
    
    /* 初始化ATK-MW510模块 */
    ret = atk_mw510_init(115200, 10);
    if (ret != 0)
    {
        printf("ATK-MW510 init failed!\r\n");
        while (1)
        {
            LED0_TOGGLE();
            delay_ms(200);
        }
    }
    
    /* 配置ATK-MW510模块 */
    atk_mw510_ip_call_config(ATK_MW510_DISABLE, NULL);
    ret  = atk_mw510_echo_config(ATK_MW510_DISABLE);
    ret += atk_mw510_check_sim_ready();
    ret += atk_mw510_check_sim_register();
    if (ret != 0)
    {
        printf("ATK-MW510 config failed!\r\n");
        while (1)
        {
            LED0_TOGGLE();
            delay_ms(200);
        }
    }
    
                 /* 发送短信 *//*超载发送*/
                ret = atk_mw510_send_msg(ATK_MW510_MSG_TYPE_UNICODE, DEMO_NUMBER1, DEMO_MSG1);
                ret = atk_mw510_send_msg(ATK_MW510_MSG_TYPE_UNICODE, DEMO_NUMBER2, DEMO_MSG2);
                if (ret == ATK_MW510_EOK)
                {
                    printf("Message send succedded!\r\n");
                }
                else
                {
                    printf("Message send failed!\r\n");
                }
        delay_ms(10);
    
}
void demo_run_yl(void)//遗留孩童
{
    uint8_t ret;
  
    
    /* 初始化ATK-MW510模块 */
    ret = atk_mw510_init(115200, 10);
    if (ret != 0)
    {
        printf("ATK-MW510 init failed!\r\n");
        while (1)
        {
            LED0_TOGGLE();
            delay_ms(200);
        }
    }
    
    /* 配置ATK-MW510模块 */
    atk_mw510_ip_call_config(ATK_MW510_DISABLE, NULL);
    ret  = atk_mw510_echo_config(ATK_MW510_DISABLE);
    ret += atk_mw510_check_sim_ready();
    ret += atk_mw510_check_sim_register();
    if (ret != 0)
    {
        printf("ATK-MW510 config failed!\r\n");
        while (1)
        {
            LED0_TOGGLE();
            delay_ms(200);
        }
    }
    
                 /* 发送短信 *//*超载发送*/
                ret = atk_mw510_send_msg(ATK_MW510_MSG_TYPE_UNICODE, DEMO_NUMBER1, DEMO_MSG3);
                ret = atk_mw510_send_msg(ATK_MW510_MSG_TYPE_UNICODE, DEMO_NUMBER2, DEMO_MSG4);
                if (ret == ATK_MW510_EOK)
                {
                    printf("Message send succedded!\r\n");
                }
                else
                {
                    printf("Message send failed!\r\n");
                }
        delay_ms(10);
    
}
