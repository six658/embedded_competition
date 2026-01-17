#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "R60ABD1.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "../Slave1_Anfang/sle_uart_server_adv.h"
#include "../Slave1_Anfang/sle_uart_server.h"
#include "debug_print.h"
#include "common_def.h"
#include "../common/common.h"
#include "../Host/cjson/cjson_demo.h"


#define MSG_MAX_LEN  10
#define MSG_QUEUE_SIZE 18


#define UART_BUFFER_SIZE 256
osal_semaphore g_sem_id;
osal_semaphore sle_sem_id;
static uint8_t g_app_uart_rx_buff[UART_BUFFER_SIZE] = {0};
ring_buffer_t g_uart_ring_buffer = {0};

frame_parser_t radar_parser = {0}; // 初始化解析器状态

void Usrt_task(void)
{ 

    Usart1_init(); 
    ring_buffer_reset(&g_uart_ring_buffer);
    osal_printk("Usrt_task started.\r\n");
 
    while(1)
    {   
        osal_msleep(20); 
        int read_len = uapi_uart_read(UART_ID, g_app_uart_rx_buff, UART_BUFFER_SIZE, 0);
        if (read_len > 0)
        {
            osal_printk("Received %d bytes from UART.\r\n", read_len);
            if(ring_buffer_write(&g_uart_ring_buffer, g_app_uart_rx_buff, read_len)==0)
            {
             memset(g_app_uart_rx_buff, 0, read_len);
             osal_sem_up(&g_sem_id);
            }
            
           
        }
    }
}
radar_data_t result = {0}; 
Data_Type sle_sen_type;
void R60ABD_task(void)
{    
  uint8_t frame[24];       // 最大帧长度为 24 字节
  uint16_t frame_len;

  while(1)
  {   
      osal_sem_down_timeout(&g_sem_id,OSAL_WAIT_FOREVER); 
  while (parse_frame_from_ring_buffer(&g_uart_ring_buffer, frame, &frame_len, &radar_parser) == 0)
    {
   
                if (ParseRadarFrame(frame, frame_len, &result) == 0 && result.valid)
                 {
                    switch (frame[2]) {
                        case Hr_control: // 心率
                            sle_sen_type=Hr;
                            osal_printk(" Heart Rate: %u BPM\r\n", result.heart_data);                         
                            break;
                        case Br_control: // 呼吸
                            sle_sen_type=Breathe;
                            osal_printk(" Breathing Rate: %u CPM\r\n", result.breathing_data);
                            break;
                        case Sleep_control: // 睡眠
                            sle_sen_type=Bed_Act;
                            osal_printk(" Sleep bed: %u \r\n", result.Real_time_data._Bed);
                            break;
                        case Body_control: // 人体存在
                            sle_sen_type=Body_Act;
                            osal_printk(" Boay: %u \r\n",result.Body_data);
                            break;
                        default:
                            osal_printk(" Unknown frame type: 0x%02X\r\n", frame[2]);
                            break;
                    // osal_sem_up(&sle_sem_id);
                    }
                } else {
                    osal_printk(" Frame parsing failed or invalid data.\r\n");
                }
     }     
  }

}


#define SLE_UART_SERVER_LOG "[sle uart server]"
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
        if(parse_json((char *)(write_cb_para->value))==1)vMode_Function(real_time);
        else vMode_Function(sleep_mode);
       // uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    }
}

void Sle_task(void)
{
  SensorDataItem items[1];  
  sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);
  while(1)
  {
  if (sle_uart_client_is_connected())
    { 
       osal_printk("Waiting to be sent...");
    //   osal_sem_down_timeout(&sle_sem_id,OSAL_WAIT_FOREVER); 
       switch (sle_sen_type)
       {
       case Hr:
       items[0].dataType=Hr;
       items[0].value=result.heart_data;
        break;
       case Breathe:
       items[0].dataType=Breathe;
       items[0].value=result.breathing_data;
        break;
       case Bed_Act:
       items[0].dataType=Bed_Act;
       items[0].value=result.Real_time_data._Bed;
        break;
       case Body_Act:
       items[0].dataType=Body_Act;
       items[0].value=result.Body_data;
        break;
       
       default:
        break;
       }
       SendSensorDataBatch(Slave2_Sleep,items, 1);  
       osal_printk(" sent_success");    
    }
    else
    {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
     osal_msleep(1500); 
   
  }
 
}

static void Sleep_main(void)
{
    osal_task *task_handle = NULL;
    
    osal_sem_binary_sem_init(&g_sem_id,0);
    osal_sem_binary_sem_init(&sle_sem_id,0);
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)R60ABD_task, 0, "R60ABD_task",
                                      0x2000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
        osal_kfree(task_handle);
    }
    task_handle = osal_kthread_create((osal_kthread_handler)Usrt_task, 0, "Usrt_task", 0x2000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
        osal_kfree(task_handle);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)Sle_task, 0, "Sle_task", 0x2000);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 25);
        osal_kfree(task_handle);
    }
   
    osal_kthread_unlock();
}

/* Run the example_sle_led_server_entry. */
 app_run(Sleep_main);