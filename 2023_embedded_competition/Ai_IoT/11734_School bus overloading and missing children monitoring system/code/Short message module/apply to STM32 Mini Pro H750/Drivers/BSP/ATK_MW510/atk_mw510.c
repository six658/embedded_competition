/**
 ****************************************************************************************************
 * @file        atk_mw510.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2022-06-21
 * @brief       ATK-MW510模块驱动代码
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

#include "./BSP/ATK_MW510/atk_mw510.h"
#include "./SYSTEM/delay/delay.h"
#include <string.h>
#include <stdio.h>

/**
 * @brief       ATK-MW510模块初始化
 * @note        ATK-MW510模块上电后需等待约10秒才能响应AT指令
 * @param       baudrate: ATK-MW510模块UART通讯波特率
 *              timeout : 等待ATK-MW510模块启动的超时时间，单位：秒
 * @retval      ATK_MW510_EOK  : ATK-MW510模块初始化成功
 *              ATK_MW510_ERROR: ATK-MW510模块初始化失败
 */
uint8_t atk_mw510_init(uint32_t baudrate, uint32_t timeout)
{
    uint8_t ret;
    
    atk_mw510_uart_init(baudrate);
    
    while (timeout-- != 0)
    {
        ret = atk_mw510_at_test(1000);
        if (ret == ATK_MW510_EOK)
        {
            return ATK_MW510_EOK;
        }
    }
    
    return ATK_MW510_ERROR;
}

/**
 * @brief       ATK-MW510模块发送AT指令
 * @param       cmd    : 待发送的AT指令
 *              ack    : 等待的响应
 *              timeout: 等待超时时间
 * @retval      ATK_MW510_EOK     : 函数执行成功
 *              ATK_MW510_ETIMEOUT: 等待期望应答超时，函数执行失败
 */
uint8_t atk_mw510_send_at_cmd(char *cmd, char *ack, uint32_t timeout)
{
    uint8_t *ret = NULL;
    
    atk_mw510_uart_rx_restart();
    
    if (cmd != NULL)
    {
        atk_mw510_uart_printf("%s\r\n", cmd);
    }
    
    if ((ack == NULL) || (timeout == 0))
    {
        return ATK_MW510_EOK;
    }
    else
    {
        while (timeout > 0)
        {
            ret = atk_mw510_uart_rx_get_frame();
            if (ret != NULL)
            {
                if (strstr((const char *)ret, ack) != NULL)
                {
                    return ATK_MW510_EOK;
                }
                else
                {
                    atk_mw510_uart_rx_restart();
                }
            }
            timeout--;
            delay_ms(1);
        }
        
        return ATK_MW510_ETIMEOUT;
    }
}

/**
 * @brief       ATK-MW510模块AT指令测试
 * @param       timeout: 等待响应超时时间，单位：毫秒
 * @retval      ATK_MW510_EOK  : AT指令测试成功
 *              ATK_MW510_ERROR: AT指令测试失败
 */
uint8_t atk_mw510_at_test(uint32_t timeout)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("AT", "OK", timeout);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块设置回显模式
 * @param       enable: ATK_MW510_ENABLE : 禁止回显
 *                      ATK_MW510_DISABLE: 使能回显
 * @retval      ATK_MW510_EOK   : 设置回显模式成功
 *              ATK_MW510_ERROR : 设置回显模式失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_echo_config(atk_mw510_enable_t enable)
{
    uint8_t ret;
    char cmd[5] = {0}; 
    
    switch (enable)
    {
        case ATK_MW510_ENABLE:
        {
            sprintf(cmd, "ATE1");
            break;
        }
        case ATK_MW510_DISABLE:
        {
            sprintf(cmd, "ATE0");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块检查SIM卡是否就绪
 * @param       无
 * @retval      ATK_MW510_EOK  : SIM卡已就绪
 *              ATK_MW510_ERROR: SIM卡未就绪
 */
uint8_t atk_mw510_check_sim_ready(void)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("AT+CPIN?", "READY", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块检查SIM卡是否注册网络
 * @param       无
 * @retval      ATK_MW510_EOK  : SIM卡已注册网络
 *              ATK_MW510_ERROR: SIM卡未注册网络
 */
uint8_t atk_mw510_check_sim_register(void)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("AT+CREG?", "+CREG: 0,1", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510输出音量配置
 * @param       volume: ATK_MW510_VOL_LEVEL0: 音量0（最小）
 *                      ATK_MW510_VOL_LEVEL1: 音量1
 *                      ATK_MW510_VOL_LEVEL2: 音量2
 *                      ATK_MW510_VOL_LEVEL3: 音量3
 *                      ATK_MW510_VOL_LEVEL4: 音量4
 *                      ATK_MW510_VOL_LEVEL5: 音量5
 *                      ATK_MW510_VOL_LEVEL6: 音量6
 *                      ATK_MW510_VOL_LEVEL7: 音量7（最大）
 * @retval      ATK_MW510_EOK   : 输出音量配置成功
 *              ATK_MW510_ERROR : 输出音量配置失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_output_volume_config(atk_mw510_volume_t volume)
{
    char cmd[11] = {0};
    uint8_t ret;
    
    switch (volume)
    {
        case ATK_MW510_VOL_LEVEL0:
        {
            sprintf(cmd, "AT+CLVLC=0");
            break;
        }
        case ATK_MW510_VOL_LEVEL1:
        {
            sprintf(cmd, "AT+CLVLC=1");
            break;
        }
        case ATK_MW510_VOL_LEVEL2:
        {
            sprintf(cmd, "AT+CLVLC=2");
            break;
        }
        case ATK_MW510_VOL_LEVEL3:
        {
            sprintf(cmd, "AT+CLVLC=3");
            break;
        }
        case ATK_MW510_VOL_LEVEL4:
        {
            sprintf(cmd, "AT+CLVLC=4");
            break;
        }
        case ATK_MW510_VOL_LEVEL5:
        {
            sprintf(cmd, "AT+CLVLC=5");
            break;
        }
        case ATK_MW510_VOL_LEVEL6:
        {
            sprintf(cmd, "AT+CLVLC=6");
            break;
        }
        case ATK_MW510_VOL_LEVEL7:
        {
            sprintf(cmd, "AT+CLVLC=7");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510输入音量配置
 * @param       volume: ATK_MW510_VOL_LEVEL0: 音量0（最小）
 *                      ATK_MW510_VOL_LEVEL1: 音量1
 *                      ATK_MW510_VOL_LEVEL2: 音量2
 *                      ATK_MW510_VOL_LEVEL3: 音量3
 *                      ATK_MW510_VOL_LEVEL4: 音量4
 *                      ATK_MW510_VOL_LEVEL5: 音量5
 *                      ATK_MW510_VOL_LEVEL6: 音量6
 *                      ATK_MW510_VOL_LEVEL7: 音量7（最大）
 * @retval      ATK_MW510_EOK   : 输入音量配置成功
 *              ATK_MW510_ERROR : 输入音量配置失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_input_volume_config(atk_mw510_volume_t volume)
{
    char cmd[11] = {0};
    uint8_t ret;
    
    switch (volume)
    {
        case ATK_MW510_VOL_LEVEL0:
        {
            sprintf(cmd, "AT+CMVLC=0");
            break;
        }
        case ATK_MW510_VOL_LEVEL1:
        {
            sprintf(cmd, "AT+CMVLC=1");
            break;
        }
        case ATK_MW510_VOL_LEVEL2:
        {
            sprintf(cmd, "AT+CMVLC=2");
            break;
        }
        case ATK_MW510_VOL_LEVEL3:
        {
            sprintf(cmd, "AT+CMVLC=3");
            break;
        }
        case ATK_MW510_VOL_LEVEL4:
        {
            sprintf(cmd, "AT+CMVLC=4");
            break;
        }
        case ATK_MW510_VOL_LEVEL5:
        {
            sprintf(cmd, "AT+CMVLC=5");
            break;
        }
        case ATK_MW510_VOL_LEVEL6:
        {
            sprintf(cmd, "AT+CMVLC=6");
            break;
        }
        case ATK_MW510_VOL_LEVEL7:
        {
            sprintf(cmd, "AT+CMVLC=7");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510输出静音配置
 * @param       enable: ATK_MW510_ENABLE : 静音
 *                      ATK_MW510_DISABLE: 取消静音
 * @retval      ATK_MW510_EOK   : 输出静音配置成功
 *              ATK_MW510_ERROR : 输出静音配置失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_output_volume_mute_config(atk_mw510_enable_t enable)
{
    char cmd[10] = {0};
    uint8_t ret;
    
    switch (enable)
    {
        case ATK_MW510_ENABLE:
        {
            sprintf(cmd, "AT+CMUT=1");
            break;
        }
        case ATK_MW510_DISABLE:
        {
            sprintf(cmd, "AT+CMUT=0");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510输入静音配置
 * @param       enable: ATK_MW510_ENABLE : 静音
 *                      ATK_MW510_DISABLE: 取消静音
 * @retval      ATK_MW510_EOK   : 输入静音配置成功
 *              ATK_MW510_ERROR : 输入静音配置失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_input_volume_mute_config(atk_mw510_enable_t enable)
{
    char cmd[11] = {0};
    uint8_t ret;
    
    switch (enable)
    {
        case ATK_MW510_ENABLE:
        {
            sprintf(cmd, "AT+CMUTC=1");
            break;
        }
        case ATK_MW510_DISABLE:
        {
            sprintf(cmd, "AT+CMUTC=0");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块拨打电话
 * @param       number: 电话号码字符串
 * @retval      ATK_MW510_EOK  : 电话拨打成功
 *              ATK_MW510_ERROR: 电话拨打失败
 */
uint8_t atk_mw510_call_up(char *number)
{
    uint8_t ret;
    char cmd[ATK_MW510_MAX_NUMBER_LEN + 1] = {0};
    
    sprintf(cmd, "ATD%s;", number);
    ret = atk_mw510_send_at_cmd(cmd, "ERROR", 500);
    if (ret == ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块挂断电话
 * @param       无
 * @retval      ATK_MW510_EOK  : 挂断电话成功
 *              ATK_MW510_ERROR: 挂断电话失败
 */
uint8_t atk_mw510_hang_up(void)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("AT+CHUP", "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块来电显示设置
 * @param       enable: ATK_MW510_ENABLE : 使能来电显示
 *                      ATK_MW510_DISABLE: 禁用来电显示
 * @retval      ATK_MW510_EOK  : 来电显示设置成功
 *              ATK_MW510_ERROR: 来电显示设置失败
 */
uint8_t atk_mw510_call_show_config(atk_mw510_enable_t enable)
{
    uint8_t ret;
    char cmd[10] = {0};
    
    switch (enable)
    {
        case ATK_MW510_ENABLE:
        {
            sprintf(cmd, "AT+CLIP=1");
            break;
        }
        case ATK_MW510_DISABLE:
        {
            sprintf(cmd, "AT+CLIP=0");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块等待来电
 * @param       number : 来电电话号码
 *              timeout: 等待来电的超时时间，单位：毫秒
 * @retval      ATK_MW510_EOK     : 有来电
 *              ATK_MW510_ETIMEOUT: 等待来电超时
 */
uint8_t atk_mw510_wait_call(char *number, uint32_t timeout)
{
    uint8_t *buf;
    uint8_t *p_number;
    uint8_t number_index;
    
    while (timeout-- != 0)
    {
        buf = atk_mw510_uart_rx_get_frame();
        if (buf != NULL)
        {
            p_number = (uint8_t *)strstr((const char *)buf, "+CLIP: \"");
            if (p_number != NULL)
            {
                if (number != NULL)
                {
                    p_number += strlen("+CLIP: \"");
                    for (number_index=0; number_index<ATK_MW510_MAX_NUMBER_LEN; number_index++)
                    {
                        if (p_number[number_index] == '"')
                        {
                            break;
                        }
                        number[number_index] = (char)p_number[number_index];
                    }
                    if (number_index >= ATK_MW510_MAX_NUMBER_LEN)
                    {
                        number[ATK_MW510_MAX_NUMBER_LEN - 1] = '\0';
                    }
                    else
                    {
                        number[number_index] = '\0';
                    }
                }
                
                atk_mw510_uart_rx_restart();
                return ATK_MW510_EOK;
            }
            else
            {
                atk_mw510_uart_rx_restart();
            }
        }
        delay_ms(1);
    }
    
    return ATK_MW510_ETIMEOUT;
}

/**
 * @brief       ATK-MW510模块接听来电
 * @param       无
 * @retval      ATK_MW510_EOK  : 接听来电成功
 *              ATK_MW510_ERROR: 接听来电失败
 */
uint8_t atk_mw510_answer(void)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("ATA", "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块发送短信
 * @param       type  : ATK_MW510_MSG_TYPE_ASCII  : Ascii，适合仅发送英文短信
 *                      ATK_MW510_MSG_TYPE_UNICODE: Unicode，适合发送包含中文的短信
 *              number: 目标号码
 *              msg   : 短信内容，type为ATK_MW510_MSG_TYPE_ASCII时，msg为Ascii字符串
 *                      type为ATK_MW510_MSG_TYPE_UNICODE时，msg为Unicode字符串
 * @retval      ATK_MW510_EOK   : 发送短信成功
 *              ATK_MW510_ERROR : 发送短信失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_send_msg(atk_mw510_msg_type_t type, char *number, char *msg)
{
    uint8_t ret;
    char csmp_cmd[19] = {0};
    char cmgs_cmd[8 + ATK_MW510_MAX_NUMBER_LEN + 1] = {0};
    
    if ((number == NULL) || (msg == NULL))
    {
        return ATK_MW510_EINVAL;
    }
    
    switch (type)
    {
        case ATK_MW510_MSG_TYPE_ASCII:
        {
            sprintf(csmp_cmd, "AT+CSMP=33,167,0,0");
            break;
        }
        case ATK_MW510_MSG_TYPE_UNICODE:
        {
            sprintf(csmp_cmd, "AT+CSMP=17,167,0,8");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    sprintf(cmgs_cmd, "AT+CMGS=%s", number);
    
    ret  = atk_mw510_send_at_cmd("ATE1", "OK", 500);
    ret += atk_mw510_send_at_cmd("AT+CMGF=1", "OK", 500);
    ret += atk_mw510_send_at_cmd("AT+CSCS=GSM", "OK", 500);
    ret += atk_mw510_send_at_cmd(csmp_cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    ret = atk_mw510_send_at_cmd(cmgs_cmd, ">", 500);
    atk_mw510_uart_printf("%s%c", msg, 0x1A);
    ret += atk_mw510_send_at_cmd(NULL, "+CMGS:", 10000);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块开启新短信指示
 * @param       无
 * @retval      ATK_MW510_EOK  : 开启新短信指示成功
 *              ATK_MW510_ERROR: 开启新短信指示失败
 */
uint8_t atk_mw510_enable_new_msg_instruct(void)
{
    uint8_t ret;
    
    ret = atk_mw510_send_at_cmd("AT+CNMI=3,1,0,2,0", "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块等待新短信
 * @param       index  : 新短信的接收位置
 *              timeout: 等待新短信的最大超时时间，单位：毫秒
 * @retval      ATK_MW510_EOK     : 有新短信
 *              ATK_MW510_ETIMEOUT: 等待新短信超时
 */
uint8_t atk_mw510_wait_msg(uint16_t *index, uint32_t timeout)
{
    uint8_t *buf;
    uint8_t *p_index;
    
    while (timeout-- != 0)
    {
        buf = atk_mw510_uart_rx_get_frame();
        if (buf != NULL)
        {
            p_index = (uint8_t *)strstr((const char *)buf, "+CMTI: \"SM\",");
            if (p_index != NULL)
            {
                if (index != NULL)
                {
                    *index = 0;
                    p_index += strlen("+CMTI: \"SM\",");
                    while ((*p_index >= '0') && (*p_index <= '9'))
                    {
                        *index *= 10;
                        *index += (*p_index - '0');
                        p_index++;
                    }
                }
                
                atk_mw510_uart_rx_restart();
                return ATK_MW510_EOK;
            }
            else
            {
                atk_mw510_uart_rx_restart();
            }
        }
        delay_ms(1);
    }
    
    return ATK_MW510_ETIMEOUT;
}

/**
 * @brief       ATK-MW510模块获取短信
 * @param       index   : 短信的存储位置
 *              number  : 短信号码
 *              msg     : 短信内容
 *              msg_size: 用于接收短信内容的缓冲空间大小
 * @retval      ATK_MW510_EOK   : 获取短信成功
 *              ATK_MW510_ERROR : 获取短信失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_get_msg(uint16_t index, char *number, char *msg, uint16_t msg_size)
{
    uint8_t ret;
    char cmd[14] = {0};
    uint8_t *buf;
    uint8_t *p_cmgr;
    uint8_t *p_number;
    uint8_t number_loop;
    uint8_t number_index;
    uint8_t *p_msg;
    uint16_t msg_index;
    
    if ((index == 0) || ((number == NULL) && (msg == NULL)) || ((msg != NULL) && (msg_size == 0)))
    {
        return ATK_MW510_EINVAL;
    }
    
    sprintf(cmd, "AT+CMGR=%d", index);
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    buf = atk_mw510_uart_rx_get_frame();
    if (buf == NULL)
    {
        return ATK_MW510_ERROR;
    }
    
    p_cmgr = (uint8_t *)strstr((const char *)buf, "+CMGR");
    if (p_cmgr == NULL)
    {
        return ATK_MW510_ERROR;
    }
    
    if (number != NULL)
    {
        p_number = p_cmgr;
        for (number_loop=0; number_loop<3; number_loop++)
        {
            p_number++;
            p_number = (uint8_t *)strstr((const char *)p_number, "\"");
            if (p_number == NULL)
            {
                return ATK_MW510_ERROR;
            }
        }
        p_number += strlen("\"");
        for (number_index=0; number_index<ATK_MW510_MAX_NUMBER_LEN; number_index++)
        {
            if (p_number[number_index] == '"')
            {
                break;
            }
            number[number_index] = (char)p_number[number_index];
        }
        if (number_index >= ATK_MW510_MAX_NUMBER_LEN)
        {
            number[ATK_MW510_MAX_NUMBER_LEN - 1] = '\0';
        }
        else
        {
            number[number_index] = '\0';
        }
    }
    
    if (msg != NULL)
    {
        p_msg = (uint8_t *)strstr((const char *)p_cmgr, "\r\n");
        if (p_msg == NULL)
        {
            return ATK_MW510_ERROR;
        }
        p_msg += strlen("\r\n");
        for (msg_index=0; msg_index<msg_size; msg_index++)
        {
            if ((p_msg[msg_index] == 0x0D) && (p_msg[msg_index + 1] == 0x0A))
            {
                break;
            }
            msg[msg_index] = p_msg[msg_index];
        }
        if (msg_index >= msg_size)
        {
            msg[msg_size - 1] = '\0';
        }
        else
        {
            msg[msg_index] = '\0';
        }
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块IP CALL使能配置
 * @param       enable: ATK_MW510_ENABLE : 打开IP CALL
 *                      ATK_ME510_DISABLE: 关闭IP CALL
 *              ip    : IP地址
 * @retval      ATK_MW510_EOK   : IP CALL使能配置成功
 *              ATK_MW510_ERROR : IP CALL使能配置失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_ip_call_config(atk_mw510_enable_t enable, char *ip)
{
    uint8_t ret;
    char cmd[13];
    uint8_t *buf;
    uint8_t *p_ip;
    uint8_t ip_index = 0;
    
    switch (enable)
    {
        case ATK_MW510_ENABLE:
        {
            sprintf(cmd, "AT+ZIPCALL=1");
            break;
        }
        case ATK_MW510_DISABLE:
        {
            sprintf(cmd, "AT+ZIPCALL=0");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    delay_ms(2000);
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    if ((enable == ATK_MW510_ENABLE) && (ip != NULL))
    {
        ret = atk_mw510_send_at_cmd(NULL, "+ZIPCALL", 5000);
        if (ret != ATK_MW510_EOK)
        {
            return ATK_MW510_ERROR;
        }
        
        buf = atk_mw510_uart_rx_get_frame();
        if (buf == NULL)
        {
            return ATK_MW510_ERROR;
        }
        
        p_ip = (uint8_t *)strstr((const char *)buf, "+ZIPCALL");
        if (p_ip == NULL)
        {
            return ATK_MW510_ERROR;
        }
        
        p_ip += strlen("+ZIPCALL: 0,");
        while ((p_ip[ip_index] != 0x0D) && (p_ip[ip_index + 1] != 0x0A))
        {
            ip[ip_index] = p_ip[ip_index];
            ip_index++;
        }
        ip[ip_index] = '\0';
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块连接Socket连接
 * @param       socket     : Socket标识号
 *              type       : ATK_MW510_SOCKET_TYPE_TCP: TCP
 *                           ATK_MW510_SOCKET_TYPE_UDP: UDP
 *              remote_ip  : 远程IP地址
 *              remote_port: 远程端口，范围：1~65535
 * @retval      ATK_MW510_EOK   : 关闭Socket连接成功
 *              ATK_MW510_ERROR : 关闭Socket连接失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_socket_open(atk_mw510_socket_t socket, atk_mw510_socket_type_t type, char *remote_ip, uint16_t remote_port)
{
    uint8_t ret;
    char cmd[37] = {0};
    uint8_t _socket;
    uint8_t _type;
    
    if (remote_port == 0)
    {
        return ATK_MW510_EINVAL;
    }
    
    switch (socket)
    {
        case ATK_MW510_SOCKET_1:
        {
            _socket = 1;
            break;
        }
        case ATK_MW510_SOCKET_2:
        {
            _socket = 2;
            break;
        }
        case ATK_MW510_SOCKET_3:
        {
            _socket = 3;
            break;
        }
        case ATK_MW510_SOCKET_4:
        {
            _socket = 4;
            break;
        }
        case ATK_MW510_SOCKET_5:
        {
            _socket = 5;
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    switch (type)
    {
        case ATK_MW510_SOCKET_TYPE_TCP:
        {
            _type = 0;
            break;
        }
        case ATK_MW510_SOCKET_TYPE_UDP:
        {
            _type = 1;
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    sprintf(cmd, "AT+ZIPOPEN=%d,%d,%s,%d", _socket, _type, remote_ip, remote_port);
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块关闭Socket连接
 * @param       socket: Socket标识号
 * @retval      ATK_MW510_EOK   : 关闭Socket连接成功
 *              ATK_MW510_ERROR : 关闭Socket连接失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_socket_close(atk_mw510_socket_t socket)
{
    uint8_t ret;
    char cmd[14] = {0};
    
    switch (socket)
    {
        case ATK_MW510_SOCKET_1:
        {
            sprintf(cmd, "AT+ZIPCLOSE=1");
            break;
        }
        case ATK_MW510_SOCKET_2:
        {
            sprintf(cmd, "AT+ZIPCLOSE=2");
            break;
        }
        case ATK_MW510_SOCKET_3:
        {
            sprintf(cmd, "AT+ZIPCLOSE=3");
            break;
        }
        case ATK_MW510_SOCKET_4:
        {
            sprintf(cmd, "AT+ZIPCLOSE=4");
            break;
        }
        case ATK_MW510_SOCKET_5:
        {
            sprintf(cmd, "AT+ZIPCLOSE=5");
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    ret = atk_mw510_send_at_cmd(cmd, "OK", 2000);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块Socket发送数据
 * @param       socket: Socket标识号
 *              msg   : 待发送数据
 *              len   : 待发送数据长度，最大为1460字节
 * @retval      ATK_MW510_EOK   : Socket发送数据成功
 *              ATK_MW510_ERROR : Socket发送数据失败
 *              ATK_MW510_EINVAL: 函数参数错误
 */
uint8_t atk_mw510_socket_send_msg(atk_mw510_socket_t socket, uint8_t *msg, uint16_t len)
{
    uint8_t ret;
    uint8_t _socket;
    char cmd[14] = {0};
    uint16_t msg_index;
    
    if (len > 1460)
    {
        return ATK_MW510_EINVAL;
    }
    
    switch (socket)
    {
        case ATK_MW510_SOCKET_1:
        {
            _socket = 1;
            break;
        }
        case ATK_MW510_SOCKET_2:
        {
            _socket = 2;
            break;
        }
        case ATK_MW510_SOCKET_3:
        {
            _socket = 3;
            break;
        }
        case ATK_MW510_SOCKET_4:
        {
            _socket = 4;
            break;
        }
        case ATK_MW510_SOCKET_5:
        {
            _socket = 5;
            break;
        }
        default:
        {
            return ATK_MW510_EINVAL;
        }
    }
    
    sprintf(cmd, "AT+ZIPSEND=%d,", _socket);
    atk_mw510_uart_printf("%s", cmd);
    
    for (msg_index=0; msg_index<len-1; msg_index++)
    {
        atk_mw510_uart_printf("%02X", msg[msg_index]);
    }
    sprintf(cmd, "%02X", msg[len - 1]);
    ret = atk_mw510_send_at_cmd(cmd, "OK", 500);
    if (ret != ATK_MW510_EOK)
    {
        return ATK_MW510_ERROR;
    }
    
    return ATK_MW510_EOK;
}

/**
 * @brief       ATK-MW510模块Socket等待接收数据
 * @param       socket : Socket标识号
 *              ip     : 远程IP地址
 *              port   : 远程端口号
 *              len    : 接收到的数据长度（最大为1024）
 *              msg    : 用于接收数据的缓冲区
 *              size   : 数据缓冲区msg的大小
 *              timeout: 等待数据的超时时间，单位：毫秒
 * @retval      ATK_MW510_EOK     : 接收Socket数据成功
 *              ATK_MW510_ERROR   : 接收Socket数据失败
 *              ATK_MW510_ETIMEOUT: 等待Socket数据超时
 *              ATK_MW510_EINVAL  : 函数参数错误
 */
uint8_t atk_mw510_socket_wait_msg(atk_mw510_socket_t *socket, char *ip, uint16_t *port, uint16_t *len, uint8_t *msg, uint16_t size, uint32_t timeout)
{
    uint8_t *buf;
    uint8_t *p_ziprecv;
    uint8_t _socket;
    uint8_t *p_ip;
    uint8_t ip_index = 0;
    uint8_t *p_port;
    uint8_t port_index = 0;
    uint8_t *p_len;
    uint8_t len_index = 0;
    uint16_t _len = 0;
    uint8_t *p_msg;
    uint16_t msg_index = 0;
    
    if (((socket == NULL) && (ip == NULL) && (port == NULL) && (len == NULL) && (msg == NULL)) || ((msg != NULL) && (size == 0)))
    {
        return ATK_MW510_EINVAL;
    }
    
    while (timeout-- != 0)
    {
        buf = atk_mw510_uart_rx_get_frame();
        if (buf != NULL)
        {
            p_ziprecv = (uint8_t *)strstr((const char *)buf, "+ZIPRECV: ");
            if (p_ziprecv != NULL)
            {
                if (socket != NULL)
                {
                    _socket = *(p_ziprecv + strlen("+ZIPRECV: ")) - '0';
                    switch (_socket)
                    {
                        case 1:
                        {
                            *socket = ATK_MW510_SOCKET_1;
                            break;
                        }
                        case 2:
                        {
                            *socket = ATK_MW510_SOCKET_2;
                            break;
                        }
                        case 3:
                        {
                            *socket = ATK_MW510_SOCKET_3;
                            break;
                        }
                        case 4:
                        {
                            *socket = ATK_MW510_SOCKET_4;
                            break;
                        }
                        case 5:
                        {
                            *socket = ATK_MW510_SOCKET_5;
                            break;
                        }
                        default:
                        {
                            return ATK_MW510_ERROR;
                        }
                    }
                }
                
                if (ip != NULL)
                {
                    p_ip = p_ziprecv;
                    while (*p_ip != ',')
                    {
                        p_ip++;
                    }
                    p_ip++;
                    while (p_ip[ip_index] != ',')
                    {
                        ip[ip_index] = p_ip[ip_index];
                        ip_index++;
                    }
                    ip[ip_index] = '\0';
                }
                
                if (port != NULL)
                {
                    p_port = p_ziprecv;
                    while (*p_port != ',')
                    {
                        p_port++;
                    }
                    p_port++;
                    while (*p_port != ',')
                    {
                        p_port++;
                    }
                    p_port++;
                    *port = 0;
                    while (p_port[port_index] != ',')
                    {
                        *port *= 10;
                        *port += p_port[port_index] - '0';
                        port_index++;
                    }
                }
                
                if ((len != NULL) || (msg != NULL))
                {
                    p_len = p_ziprecv;
                    while (*p_len != ',')
                    {
                        p_len++;
                    }
                    p_len++;
                    while (*p_len != ',')
                    {
                        p_len++;
                    }
                    p_len++;
                    while (*p_len != ',')
                    {
                        p_len++;
                    }
                    p_len++;
                    while (p_len[len_index] != ',')
                    {
                        _len *= 10;
                        _len += p_len[len_index] - '0';
                        len_index++;
                    }
                }
                
                if (len != NULL)
                {
                    *len = _len;
                }
                
                if (msg != NULL)
                {
                    p_msg = p_ziprecv;
                    while (*p_msg != ',')
                    {
                        p_msg++;
                    }
                    p_msg++;
                    while (*p_msg != ',')
                    {
                        p_msg++;
                    }
                    p_msg++;
                    while (*p_msg != ',')
                    {
                        p_msg++;
                    }
                    p_msg++;
                    while (*p_msg != ',')
                    {
                        p_msg++;
                    }
                    p_msg++;
                    if (size < _len)
                    {
                        _len = size;
                    }
                    for (msg_index=0; msg_index<_len; msg_index++)
                    {
                        msg[msg_index] = p_msg[msg_index];
                    }
                }
                
                atk_mw510_uart_rx_restart();
                return ATK_MW510_EOK;
            }
            else
            {
                atk_mw510_uart_rx_restart();
            }
        }
        delay_ms(1);
    }
    
    return ATK_MW510_ETIMEOUT;
}
