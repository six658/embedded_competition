#include "pinctrl.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_uart_server_adv.h"
#include "sle_uart_server.h"
#include "cmsis_os2.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "../common/common.h"
#include "adc.h"
#include "adc_porting.h"
#include "gpio.h"
#include "Mq.h"
#include "osal_wait.h"
#include "app_init.h"
#define SLE_UART_SERVER_LOG "[sle uart server]"
#define buzzer_open uapi_gpio_set_val(5, GPIO_LEVEL_HIGH)
#define buzzer_off uapi_gpio_set_val(5, GPIO_LEVEL_LOW)

#define EVENT_CH0_READY (1 << 0)  // CH0 事件掩码
#define EVENT_CH1_READY (1 << 1)  // CH1 事件掩码
static osal_event g_event_id;

static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para,
                                          errcode_t status)
{
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
                SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
                                           errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
                SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);
    if ((write_cb_para->length > 0) && write_cb_para->value)
    {
        osal_printk("\n sle uart recived data : %s\r\n", write_cb_para->value);
       // uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    }
}
Mq_data Mq={0,0,600,100};
void Sle_task(void)
{
  SensorDataItem items[2];
  sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);
  while(1)
  { 
    if (sle_uart_client_is_connected())
    {
       osal_event_read(&g_event_id, EVENT_CH0_READY | EVENT_CH1_READY,
                                      OSAL_WAIT_FOREVER, 0); 
       items[0].dataType = Mq2;
       items[0].value = Mq.Mq2_value;

       items[1].dataType = Mq7;
       items[1].value = Mq.Mq7_value;
       SendSensorDataBatch(Slave1_Anfang,items, 2);   
       osal_event_clear(&g_event_id, EVENT_CH0_READY | EVENT_CH1_READY);   
    }
    else
    {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
     osal_msleep(3000); 
  }

}



void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next) 
{ 
     UNUSED(next);
     UNUSED(ch);
    for (uint32_t i = 0; i < length; i++) {
        printf("channel: %d, voltage: %dmv\r\n", ch, buffer[i]);
      if(ch==0)
       {
          Mq.Mq7_value=MQ7_GetPPM(buffer[i]);
        printf("Mq2value:%d\r\n",(int)MQ2_GetPPM(buffer[i]));
        osal_event_write(&g_event_id, EVENT_CH0_READY);
        }
        else 
        {
        Mq.Mq2_value=MQ2_GetPPM(buffer[i]);
        printf("Mq7value:%d\r\n",(int)MQ7_GetPPM(buffer[i]));
        osal_event_write(&g_event_id, EVENT_CH1_READY);
        }
    } 
}

void ADC_task(void)
{
    osal_printk("start adc sample test");
    uapi_adc_init(ADC_CLOCK_500KHZ);
    uapi_adc_power_en(AFE_SCAN_MODE_MAX_NUM, true);
    adc_scan_config_t config = {
        .type = 0,
        .freq = 1,
    }; 
    uapi_pin_set_mode(5, PIN_MODE_4);
    uapi_gpio_set_dir(5, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(10, PIN_MODE_0);
    uapi_gpio_set_dir(10, GPIO_DIRECTION_OUTPUT);
    buzzer_open;
    osal_mdelay(1000);
    buzzer_off;
    osal_mdelay(10000);//预热10s
  while(1)
  {
       // uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_0, config, test_adc_callback);
       // uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_0);
        osal_msleep(2000);
        uapi_adc_auto_scan_ch_enable(ADC_CHANNEL_1, config, test_adc_callback);
        uapi_adc_auto_scan_ch_disable(ADC_CHANNEL_1);
        osal_msleep(2000);
        uapi_gpio_toggle(10);
        if((Mq.Mq2_value>Mq.Mq2_value_Th)||(Mq.Mq7_value>Mq.Mq7_value_Th))buzzer_open;
        else buzzer_off;
        printf("Mq2value:%d,Mq7value:%d,Mq2Th:%d,Mq7Th:%d\r\n",(int)Mq.Mq2_value,(int)Mq.Mq7_value,(int)Mq.Mq2_value_Th,(int)Mq.Mq7_value_Th);
  }
}

static void Anfang_main(void)
{
    osal_task *task_handle = NULL;
    osal_task *ADC_handle = NULL;
    // 初始化事件
    osal_event_init(&g_event_id);
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)Sle_task, 0, "SLEServerTask",
                                     0x2000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
        osal_kfree(task_handle);
    }
    
    ADC_handle = osal_kthread_create((osal_kthread_handler)ADC_task, 0, "ADC_task",
                                      0x1000);
    if (ADC_handle != NULL) {
        osal_kthread_set_priority(ADC_handle, 24);
        osal_kfree(ADC_handle);
    }  

    osal_kthread_unlock();
}

/* Run the example_sle_led_server_entry. */
 app_run(Anfang_main);