#include "fingerprint_lock.h"
#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "hal_bsp_pcf8574.h"
#include "bsp_init.h"
#include "app_init.h"
#include "osal_task.h"

#define USER_BEEP GPIO_14
uint8_t fingerlock_count=0;//指纹对比失败次数

osMutexId_t Mutex_ID;  // 定义互斥锁 ID

// 录入指纹信息
uint8_t cmd_input[12] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X03, 0X01, 0X00, 0X05};
uint8_t cmd_generate1[13] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X04, 0X02, 0X01, 0X00, 0X08};
uint8_t cmd_generate2[13] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X04, 0X02, 0X02, 0X00, 0X09};
uint8_t cmd_merge[12] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X03, 0X05, 0X00, 0X09};
uint8_t cmd_library[15] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X06, 0X06, 0X01, 0X00, 0X01, 0X00, 0X0F};
uint8_t cmd_compare[] = {0xEF, 0X01, 0XFF, 0XFF, 0xFF, 0xFF, 0X01, 0X00, 0X03, 0X03, 0X00, 0X07}; // 指纹对比

void myfinger_main_task(void)
{
    while (1) {
        osMutexAcquire(Mutex_ID, 0xff); // 请求互斥锁
        osMutexRelease(Mutex_ID); // 释放互斥锁
        osal_msleep(300);
    }
}


// 指纹锁的状态选择
void myfinger_mode_select(void)
{
    while (1) {
        if (uapi_gpio_get_val(FINGER_KEY) == 1) { // 手指按下
            systemdata.key_status = STATUS_ON;
        } else {
            systemdata.key_status = STATUS_OFF;
        }
        osal_msleep(500);
    }
}
// 根据录入或测试模式进行操作1 先录入指纹，再对比指纹
void myfinger_recv_task(void)
{
    while (1) {

        if (systemdata.key_status) // 按下
        {
            if (systemdata.key_pattern == 0 && systemdata.input_flag == 0) // 录入
            {
                systemdata.input_flag = 1;
                systemdata.key_pattern = 1;
                for (uint8_t j = 0; j < 2; j++) {
                    fingerprint_uart_msg_data_t input_msg_data = {0};
                    fingerprint_uart_send_buff(cmd_input, sizeof(cmd_input));
                    osal_msleep(10);

                    recv_finger_hex(&input_msg_data);
                    if (input_msg_data.value != NULL && input_msg_data.value[9] == 0x00) {
                        printf("录入特征到缓冲区1\n");
                        if (j == 0) // 录入特征到缓冲区1
                        {
                            fingerprint_uart_send_buff(cmd_generate1, sizeof(cmd_generate1));
                            osal_msleep(10);
                            recv_finger_hex(&input_msg_data);
                        } else // 录入特征到缓冲区2
                        {
                            printf("录入特征到缓冲区2\n");
                            fingerprint_uart_send_buff(cmd_generate2, sizeof(cmd_generate2));
                            osal_msleep(10);
                            recv_finger_hex(&input_msg_data);

                            printf("开始合并指纹\n");
                            fingerprint_uart_send_buff(cmd_merge, sizeof(cmd_merge));
                            osal_msleep(10);
                            recv_finger_hex(&input_msg_data);
                            if (input_msg_data.value != NULL && input_msg_data.value[9] == 0x00) {
                                fingerprint_uart_send_buff(cmd_library, sizeof(cmd_library));
                                osal_msleep(10);
                                recv_finger_hex(&input_msg_data);
                                if (input_msg_data.value[9] == 0x00) {
                                    printf("采集成功！");
                                    osMutexAcquire(Mutex_ID, 0xff); // 请求互斥锁
                                    //AW2013_Control_RGB(0, 0, 0xff);
                                    osMutexRelease(Mutex_ID); // 释放互斥锁
                                    systemdata.input_flag = 1;
                                    fingerlock_count=0;
                                    open_the_door();
                                    my_peripheral_statues.isDoorOpen=1;
                                    
                                    osal_msleep(100);
                                }
                            }
                        }
                    } else {
                        printf("采集失败！");
                        fingerlock_count++;
                        if(fingerlock_count>=3)
                        {
                            uapi_gpio_toggle(USER_BEEP);
                            osal_msleep(50);
                            uapi_gpio_toggle(USER_BEEP);
                            osal_msleep(50);
                        }
                        fingerlock_count=0;
                        osMutexAcquire(Mutex_ID, 0xff); // 请求互斥锁
                        osMutexRelease(Mutex_ID); // 释放互斥锁
                        uapi_gpio_toggle(USER_BEEP);
                        osal_msleep(50);
                        uapi_gpio_toggle(USER_BEEP);
                        osal_msleep(50);
                        uapi_gpio_toggle(USER_BEEP);
                        osal_msleep(50);
                        uapi_gpio_toggle(USER_BEEP);
                        uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
                    }
                }
            } else {
                if (systemdata.key_pattern == 1 && systemdata.input_flag == 1) {
                    osal_msleep(500);
                    printf("开始测试！");
                    fingerprint_uart_msg_data_t test_data = {0};
                    fingerprint_uart_send_buff(cmd_input, sizeof(cmd_input));
                    osal_msleep(10);
                    recv_finger_hex(&test_data);
                    if (test_data.value != NULL && test_data.value[9] == 0x00) {
                        fingerprint_uart_send_buff(cmd_generate2, sizeof(cmd_generate2));
                        osal_msleep(10);
                        recv_finger_hex(&test_data);
                        if (test_data.value != NULL && test_data.value[9] == 0x00) {
                            fingerprint_uart_send_buff(cmd_compare, sizeof(cmd_compare));
                            osal_msleep(10);
                            recv_finger_hex(&test_data);
                            if (test_data.value != NULL && test_data.value[9] == 0x00) {
                                printf("指纹正确，开锁！");
                                osMutexAcquire(Mutex_ID, 0xff); // 请求互斥锁
                                fingerlock_count=0;

                                open_the_door();
                                my_peripheral_statues.isDoorOpen=1;

                                sys_msg_data.selectedMode=1;
                                come_home=1;

                                my_peripheral_statues.isLamp_livingroomOn=1;
                                uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_HIGH);
                                osMutexRelease(Mutex_ID); // 释放互斥锁
                                osal_msleep(100);
                            } else {
                                printf("指纹错误！");
                                osMutexAcquire(Mutex_ID, 0xff); // 请求互斥锁
                                if(++fingerlock_count>=3)
                                {
                                    fingerlock_count=0;
                                }
                                osMutexRelease(Mutex_ID); // 释放互斥锁
                                uapi_gpio_toggle(USER_BEEP);
                                osal_msleep(50);
                                uapi_gpio_toggle(USER_BEEP);
                                osal_msleep(50);
                                uapi_gpio_toggle(USER_BEEP);
                                osal_msleep(50);
                                uapi_gpio_toggle(USER_BEEP);
                                uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
                                osal_msleep(100);
                            }
                        }
                    }
                } else {
                    if (systemdata.input_flag == 0) {
                        printf("指纹数据为空，请选择录入模式采集指纹！");
                    } else {
                        printf("请选择测试模式！");
                    }
                    osal_msleep(1000);
                }
            }
        }
        // 未按下
        else {
            printf("请根据当前模式进行操作\n");
            osal_msleep(1000);
        }
    }
}
