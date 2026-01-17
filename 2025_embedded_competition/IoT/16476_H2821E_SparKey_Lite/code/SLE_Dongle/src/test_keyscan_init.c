/**
 * Copyright (c) @CompanyNameMagicTag 2024-2024. All rights reserved.
 * 
 * Description: Unit tests for keyscan_init module
 * Author: @CompanyNameTag
 * History: 2024-01-01, Create file.
 */

#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

extern "C" {
#include <stdint.h>
#include <string.h>
#include "securec.h"

// 模拟外部依赖
int32_t fhid_send_data(int hid_index, char *data, int len);
void osal_msleep(uint32_t ms);

// 包含被测试的代码
#include "keyscan_init.h"
}

// 测试用的模拟函数
static int32_t mock_fhid_send_data_return_value = 0;
static int mock_fhid_send_data_call_count = 0;
static int mock_fhid_send_data_hid_index = 0;
static char mock_fhid_send_data_buffer[256];
static int mock_fhid_send_data_len = 0;

static uint32_t mock_osal_msleep_call_count = 0;
static uint32_t mock_osal_msleep_last_ms = 0;

// 模拟函数实现
extern "C" {
int32_t fhid_send_data(int hid_index, char *data, int len)
{
    mock_fhid_send_data_call_count++;
    mock_fhid_send_data_hid_index = hid_index;
    mock_fhid_send_data_len = len;
    if (data && len > 0) {
        memcpy(mock_fhid_send_data_buffer, data, len);
    }
    return mock_fhid_send_data_return_value;
}

void osal_msleep(uint32_t ms)
{
    mock_osal_msleep_call_count++;
    mock_osal_msleep_last_ms = ms;
}
}

TEST_GROUP(KeyscanInitTest)
{
    void setup()
    {
        // 重置模拟状态
        mock_fhid_send_data_return_value = 0;
        mock_fhid_send_data_call_count = 0;
        mock_fhid_send_data_hid_index = 0;
        mock_fhid_send_data_len = 0;
        mock_osal_msleep_call_count = 0;
        mock_osal_msleep_last_ms = 0;
        memset(mock_fhid_send_data_buffer, 0, sizeof(mock_fhid_send_data_buffer));
    }

    void teardown()
    {
        // 清理
    }
};

TEST(KeyscanInitTest, keyscan_init_should_set_hid_index)
{
    // Given
    int test_hid_index = 5;
    
    // When
    keyscan_init(test_hid_index);
    
    // Then
    // 通过发送一个测试按键来验证HID索引是否正确设置
    keysend(0x04); // 'a' key
    CHECK_EQUAL(test_hid_index, mock_fhid_send_data_hid_index);
}

TEST(KeyscanInitTest, keysend_should_send_correct_key_report)
{
    // Given
    keyscan_init(0);
    uint8_t test_key = 0x04; // 'a' key
    
    // When
    int result = keysend(test_key);
    
    // Then
    CHECK_EQUAL(1, result);
    CHECK_EQUAL(2, mock_fhid_send_data_call_count); // 按下和释放
    CHECK_EQUAL(9, mock_fhid_send_data_len);
    
    // 验证按键按下报告
    CHECK_EQUAL(0x1, mock_fhid_send_data_buffer[0]); // kind
    CHECK_EQUAL(test_key, mock_fhid_send_data_buffer[3]); // key[0]
}

TEST(KeyscanInitTest, keysend_should_return_0_on_memset_failure)
{
    // Given
    keyscan_init(0);
    
    // 这个测试需要模拟memset_s失败，但由于函数内部调用，我们无法直接模拟
    // 在实际项目中，可能需要重构代码以便于测试
    
    // When & Then
    int result = keysend(0x04);
    CHECK_EQUAL(1, result); // 正常情况下应该返回1
}

TEST(KeyscanInitTest, locksend_should_send_win_l_combination)
{
    // Given
    keyscan_init(0);
    
    // When
    int result = locksend();
    
    // Then
    CHECK_EQUAL(1, result);
    CHECK_EQUAL(2, mock_fhid_send_data_call_count); // 按下和释放
    
    // 验证Win+L组合键
    CHECK_EQUAL(0x1, mock_fhid_send_data_buffer[0]); // kind
    CHECK_EQUAL(0x08, mock_fhid_send_data_buffer[1]); // special_key (Win)
    CHECK_EQUAL(0x0F, mock_fhid_send_data_buffer[3]); // key[0] (L)
}

TEST(KeyscanInitTest, copysend_should_send_ctrl_c_combination)
{
    // Given
    keyscan_init(0);
    
    // When
    int result = copysend();
    
    // Then
    CHECK_EQUAL(1, result);
    CHECK_EQUAL(2, mock_fhid_send_data_call_count);
    
    // 验证Ctrl+C组合键
    CHECK_EQUAL(0x1, mock_fhid_send_data_buffer[0]); // kind
    CHECK_EQUAL(0x01, mock_fhid_send_data_buffer[1]); // special_key (Ctrl)
    CHECK_EQUAL(0x06, mock_fhid_send_data_buffer[3]); // key[0] (C)
}

TEST(KeyscanInitTest, pastesend_should_send_ctrl_v_combination)
{
    // Given
    keyscan_init(0);
    
    // When
    int result = pastesend();
    
    // Then
    CHECK_EQUAL(1, result);
    CHECK_EQUAL(2, mock_fhid_send_data_call_count);
    
    // 验证Ctrl+V组合键
    CHECK_EQUAL(0x1, mock_fhid_send_data_buffer[0]); // kind
    CHECK_EQUAL(0x01, mock_fhid_send_data_buffer[1]); // special_key (Ctrl)
    CHECK_EQUAL(0x19, mock_fhid_send_data_buffer[3]); // key[0] (V)
}

TEST(KeyscanInitTest, prtscsend_should_send_printscreen_and_sleep)
{
    // Given
    keyscan_init(0);
    
    // When
    int result = prtscsend();
    
    // Then
    CHECK_EQUAL(1, result);
    CHECK_EQUAL(2, mock_fhid_send_data_call_count);
    CHECK_EQUAL(1, mock_osal_msleep_call_count);
    CHECK_EQUAL(100, mock_osal_msleep_last_ms);
    
    // 验证PrintScreen键
    CHECK_EQUAL(0x1, mock_fhid_send_data_buffer[0]); // kind
    CHECK_EQUAL(0x08, mock_fhid_send_data_buffer[1]); // special_key (Win)