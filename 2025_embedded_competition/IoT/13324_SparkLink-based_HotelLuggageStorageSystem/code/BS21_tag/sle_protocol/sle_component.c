#include "sle_component.h"

#include "los_mux.h"
#include "timer.h"
#include "chip_core_irq.h"

sle_announce_data_queue_t sle_announce_data_queue = {0};
UINT32 sle_announce_data_queue_mux_id;


timer_handle_t timer1_handle[SLE_MESH_MAX_HANDLES] = {0};



sle_handle_manager_t sle_mesh_handle_manager = {0};             // 定义一个全局的句柄管理器
sle_announce_timeManager_t sle_mesh_announce_timeManager = {0}; // 定义一个全局的定时器管理器

/******************************************************************************************************************************
 * 星闪组网相关
 ****************************************************************************************************************************/
void sle_mesh_init(void)
{
    errcode_t ret = enable_sle();
    if (ret != ERRCODE_SUCC)
    {
        sle_print("sle_enable failed\n"); 
    }
    // osal_mdelay(1000);
    // sle_announce_cbk_register();
    // sle_handle_manager_init(&sle_mesh_handle_manager);
    // sle_timer1_init(&timer1_handle);
    // sle_announce_data_queue_init(&sle_announce_data_queue);
    // sle_announce_time_manager_init(&sle_mesh_announce_timeManager, &sle_announce_data_queue);
}

/****************************************广播数据存储器********************************************/
void sle_announce_data_queue_init(sle_announce_data_queue_t *queue)
{
    LOS_MuxCreate(&sle_announce_data_queue_mux_id);
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
}

uint8_t sle_announce_data_queue_is_empty(sle_announce_data_queue_t *queue)
{
    return queue->count == 0;
}

uint8_t sle_announce_data_queue_is_full(sle_announce_data_queue_t *queue)
{
    return queue->count == SLE_ANNOUNCE_DATA_QUEUE_SIZE;
}
uint8_t sle_announce_data_queue_is_same(sle_announce_data_queue_t *queue, uint8_t *announce_payload, sle_mesh_comm_value_t *sle_mesh_comm_value,uint8_t *announce_peer_addr)
{
    if (sle_announce_data_queue_is_empty(queue))
    {
        return QUEUE_ERROR_EMPTY;
    }
    LOS_MuxPend(sle_announce_data_queue_mux_id, LOS_WAIT_FOREVER);
    uint8_t new_head = queue->head;
    uint8_t new_tail = queue->tail;
    for (size_t i = 0; i < queue->count; i++)
    {
        sle_announce_data_queueitem_t item = queue->items[new_head];
        uint8_t payload_length = get_string_length(item.payload, SLE_MESH_PAYLOAD_MAX_LEN);
        uint8_t announce_payload_length = get_string_length(announce_payload, SLE_MESH_PAYLOAD_MAX_LEN);
        if (payload_length == announce_payload_length &&
            memcmp(item.payload, announce_payload, payload_length) == 0 &&
            memcmp(&item.sle_mesh_comm_value, sle_mesh_comm_value, sizeof(sle_mesh_comm_value_t)) == 0&&memcmp(item.peer_addr, announce_peer_addr, SLE_ADDR_LEN)==0)
        {
            LOS_MuxPost(sle_announce_data_queue_mux_id);
            return QUEUE_ERROR_repeat;
        }
        new_head = (new_head + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE; 
    }
    LOS_MuxPost(sle_announce_data_queue_mux_id);
    return QUEUE_SUCCESS;
}
uint8_t sle_announce_data_queue_enqueue(sle_announce_data_queue_t *queue, uint8_t *announce_peer_addr, uint32_t announce_time_us, uint8_t announce_count, uint8_t *announce_payload,uint8_t announce_payload_len, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t announce_priority)
{
    if (sle_announce_data_queue_is_full(queue))
    {
        if(announce_priority == 1)
        {
            sle_announce_data_queueitem_t item;
            sle_announce_data_queue_dequeue(queue, &item);
            sle_announce_data_queue_enqueue(queue, announce_peer_addr, announce_time_us, announce_count, announce_payload,announce_payload_len, sle_mesh_comm_value, announce_priority);
        }
        return QUEUE_ERROR_FULL;
    }
    if (sle_announce_data_queue_is_same(queue,announce_payload,sle_mesh_comm_value,announce_peer_addr) == QUEUE_ERROR_repeat)
    {
        return QUEUE_ERROR_repeat;
    }
    LOS_MuxPend(sle_announce_data_queue_mux_id, LOS_WAIT_FOREVER);
    sle_announce_data_queueitem_t item = {
        .frequency = announce_count,
        .time_us = announce_time_us,
        .priority = announce_priority,
        .payload_len = announce_payload_len,
    };
    memcpy_s(item.peer_addr, SLE_ADDR_LEN, announce_peer_addr, SLE_ADDR_LEN);
    
    sle_memset(item.payload, 0, SLE_ADV_DATA_LEN_MAX);
 
 
    memcpy_s(item.payload, announce_payload_len, announce_payload, announce_payload_len);
 

    memcpy_s(&item.sle_mesh_comm_value, sizeof(sle_mesh_comm_value_t), sle_mesh_comm_value, sizeof(sle_mesh_comm_value_t));
    // 找到插入位置
    uint8_t insert_pos = queue->head;
    while (insert_pos != queue->tail && (queue->items[insert_pos].priority < item.priority || (queue->items[insert_pos].priority == item.priority && insert_pos != queue->tail)))
    {
        insert_pos = (insert_pos + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
    }
    // 插入新元素
    for (int i = queue->tail; i > insert_pos; i--)
    {
        queue->items[i] = queue->items[(i - 1 + SLE_ANNOUNCE_DATA_QUEUE_SIZE) % SLE_ANNOUNCE_DATA_QUEUE_SIZE];
    }
    queue->items[insert_pos] = item;
    // 更新尾指针
    queue->tail = (queue->tail + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
    queue->count++;
    LOS_MuxPost(sle_announce_data_queue_mux_id);

    return QUEUE_SUCCESS;
    
}

uint8_t sle_announce_data_queue_dequeue(sle_announce_data_queue_t *queue, sle_announce_data_queueitem_t *item)
{
    if (sle_announce_data_queue_is_empty(queue))
    {
        return QUEUE_ERROR_EMPTY;
    }
    LOS_MuxPend(sle_announce_data_queue_mux_id, LOS_WAIT_FOREVER);
    *item = queue->items[queue->head];
    queue->head = (queue->head + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
    queue->count--;
    LOS_MuxPost(sle_announce_data_queue_mux_id);
    return QUEUE_SUCCESS;
}

uint8_t sle_announce_data_queue_remove_data(sle_announce_data_queue_t *queue, uint8_t *peer_addr, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t target_msg_flag)
{
    if (sle_announce_data_queue_is_empty(queue))
    {
        return QUEUE_ERROR_EMPTY;
    }
    LOS_MuxPend(sle_announce_data_queue_mux_id, LOS_WAIT_FOREVER);
    uint8_t new_head = queue->head;
    uint8_t new_tail = queue->tail;
    uint8_t new_count = 0;
    
    for (size_t i = 0; i < queue->count; i++)
    {
        sle_announce_data_queueitem_t item = queue->items[new_head];
        // uint8_t length = get_string_length(announce_payload, SLE_MESH_PAYLOAD_MAX_LEN);

        if (memcmp(item.peer_addr, peer_addr, SLE_ADDR_LEN) != 0 || item.sle_mesh_comm_value.Message_Flag[0] != target_msg_flag)
        {
            queue->items[new_tail] = item;
            new_tail = (new_tail + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
            new_count++;
        }
        new_head = (new_head + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
    }
    queue->head = new_head;
    queue->tail = new_tail;
    queue->count = new_count;
 
    LOS_MuxPost(sle_announce_data_queue_mux_id);
    return QUEUE_SUCCESS;
}

void sle_announce_data_queue_print(sle_announce_data_queue_t *queue) {
    if (queue == NULL) {
        sle_print("Queue is NULL\r\n");
        return;
    }

    if (sle_announce_data_queue_is_empty(queue)) {
        sle_print("Queue is empty\r\n");
        return;
    }

    sle_print("Queue contents:\r\n");
    sle_print("Head: %d, Tail: %d, Count: %d\r\n", queue->head, queue->tail, queue->count);

    uint8_t index = queue->head;
    for (uint8_t i = 0; i < queue->count; i++) {
        sle_announce_data_queueitem_t *item = &queue->items[index];

        // 调试输出，确保 item 和 item->sle_mesh_comm_value 是有效的
        sle_print("Item %d:\r\n", i);
        sle_print("  Peer Address: ");
        for (uint8_t j = 0; j < SLE_ADDR_LEN; j++) {
            sle_print("%02X ", item->peer_addr[j]);
        }
        sle_print("\r\n");

        sle_print("  Time (us): %lu\r\n", item->time_us);
        sle_print("  Frequency: %d\r\n", item->frequency);

        sle_print("  Mesh Comm Value:\r\n");
        sle_print("    Company ID: ");
        for (uint8_t j = 0; j < sizeof(item->sle_mesh_comm_value.Company_ID); j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Company_ID[j]);
        }
        sle_print("\r\n");

        sle_print("    Device Type: ");
        for (uint8_t j = 0; j < sizeof(item->sle_mesh_comm_value.Device_type); j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Device_type[j]);
        }
        sle_print("\r\n");

        sle_print("    Source Address: ");
        for (uint8_t j = 0; j < SLE_ADDR_LEN; j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Source_address[j]);
        }
        sle_print("\r\n");

        sle_print("    Destination Address: ");
        for (uint8_t j = 0; j < SLE_ADDR_LEN; j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Destination_address[j]);
        }
        sle_print("\r\n");

        sle_print("    TTL: " );
        for (uint8_t j = 0; j < sizeof(item->sle_mesh_comm_value.TTL); j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.TTL[j]);
        }
        sle_print("\r\n");
        sle_print("    Message Flag:  "  ); // 确保这里正确访问
        for (uint8_t j = 0; j < sizeof(item->sle_mesh_comm_value.Message_Flag); j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Message_Flag[j]);
        }
        sle_print("\r\n");
        sle_print("    Version: ");
        for (uint8_t j = 0; j < sizeof(item->sle_mesh_comm_value.Version); j++) {
            sle_print("%02X ", item->sle_mesh_comm_value.Version[j]);
        }
        sle_print("\r\n");



        uint8_t sle_payload_len =  get_string_length(item->payload, SLE_ADV_DATA_LEN_MAX);
        sle_print("  Payload: ");
        for (uint8_t j = 0; j < sle_payload_len; j++) {
            sle_print("%02X ", item->payload[j]);
        }
        sle_print("\r\n");

        sle_print("  Priority: %d\r\n", item->priority);

        index = (index + 1) % SLE_ANNOUNCE_DATA_QUEUE_SIZE;
    }
}




/******************************************************************************************************************************
 * 自定义函数
 ****************************************************************************************************************************/

/**
 * 获取字符串的有效长度
 * 本函数旨在找出给定数据中最后一个非零字符的位置，从而确定字符串的有效长度
 * 这在处理可能含有额外空字符的字符串时特别有用
 *
 * @param data 指向字符串数据的指针，字符串由非零字符组成，以零字符结束
 * @param max_length 指定字符串的最大长度，以确定循环的结束条件
 * @return 返回字符串的有效长度
 */
uint8_t get_string_length(const uint8_t *data, uint8_t max_length)
{
    uint8_t length = 0;
    const uint8_t *last_non_null = NULL;
    // 遍历字符串，寻找每个非零字符
    for (uint8_t i = 0; i < max_length; i++)
    {
        if (data[i] != '\0')
        {
            last_non_null = &data[i];
            length = i + 1; // 更新有效长度
        }
    }
    // 返回有效长度
    return length;
}

/**
 * @brief  将内存区域设置为给定的值
 * @param  dest: 目标内存地址
 * @param  value: 要设置的值
 * @param  len: 要设置的字节数
 */
uint8_t sle_memset(uint8_t *dest, uint8_t value, int32_t len)
{
    for (int32_t i = 0; i < len; i++)
    {
        dest[i] = value;
    }
}
uint8_t mac_is_empty(uint8_t *addr)
{
    uint8_t empty_mac[SLE_ADDR_LEN] = {0};
    if (memcpy(empty_mac, addr, SLE_ADDR_LEN) == 0)
    {
        return true;
    }
    return false;
}


/*****************************************广播时间管理器***********************************************/
/**
 * @brief 定时器回调函数
 * @param data
 */
void sle_announce_timer_callback(uintptr_t data)
{
    uint8_t sle_adv_handle = data;
    sle_print("sle_announce_timer_callback,handle %d\r\n", sle_adv_handle);
    sle_mesh_stop_announce(sle_adv_handle);
    sle_handle_manager_free(&sle_mesh_handle_manager, sle_adv_handle);
    sle_mesh_announce_timeManager.active_count--;
}
errcode_t sle_timer1_init(timer_handle_t *timer1_handle)
{
    errcode_t ret;
    // 初始化定时器
    uapi_timer_deinit();
    uapi_timer_init();
    // 配置定时器1
    ret = uapi_timer_adapter(TIMER_INDEX_1, TIMER_1_IRQN, SLE_MESH_ANNOUNCE_TIMER_IRQ_RPIO);
    if (ret != ERRCODE_SUCC)
    {
        sle_print("uapi_timer_adapter failed\r\n");
        return ret;
    }
    // 创建定时器1，并获取定时器1的句柄
    for (size_t i = 0; i < SLE_MESH_MAX_HANDLES; i++)
    {
        ret = uapi_timer_create(TIMER_INDEX_1, &timer1_handle[i]);
        if (ret != ERRCODE_SUCC)
        {
            sle_print("uapi_timer_create failed %02x\r\n", ret);
            return ret;
        }
    }
    return ret;
}
/**
 * @brief 启动定时器
 * @param handle
 * @param timer_us
 */
errcode_t sle_announce_timer_start(uint8_t handle, uint32_t timer_us)
{
    errcode_t ret;
    sle_print("timer_handle %d\r\n", timer1_handle[handle - 1]);
    ret = uapi_timer_start(timer1_handle[handle - 1], timer_us, sle_announce_timer_callback, handle);
    if (ret != ERRCODE_SUCC)
    {
        sle_print("uapi_timer_start failed\r\n");
        return ret;
    }
    return ret;
}
/**
 * @brief 停止定时器
 * @param timer1_handle
 */
errcode_t sle_announce_timer_stop(uint8_t timer1_handle)
{
    errcode_t ret;
    ret = uapi_timer_stop(timer1_handle);
    if (ret != ERRCODE_SUCC)
    {
        sle_print("uapi_timer_stop failed\r\n");
        return ret;
    }
    return ret;
}
/**
 * @brief 初始化定时器管理器
 * @param manager
 * @param announce_queue
 */
void sle_announce_time_manager_init(sle_announce_timeManager_t *manager, sle_announce_data_queue_t *announce_queue)

{
    manager->active_count = 0;
    manager->is_broadcasting = false;
    manager->queue = announce_queue;
}
/**
 * @brief 启动广播定时器管理器
 * @param manager
 */
uint8_t sle_announce_time_manager_start_announce(sle_announce_timeManager_t *manager)
{
    errcode_t ret;
    // 判断队列是否为空
    if (sle_announce_data_queue_is_empty(manager->queue))
    {
        // sle_print("announce queue is empty\r\n");
        return QUEUE_ERROR_EMPTY;
    }
    // 判断是否还有可用的句柄
    if (manager->active_count < SLE_MESH_MAX_HANDLES)
    {
        uint8_t handle = sle_handle_manager_allocate(&sle_mesh_handle_manager);
        if (handle == 0)
        {
            // sle_print("No available handles\r\n");
            return QUEUE_FAIL;
        }
        // 从队列中取出一个数据
        sle_announce_data_queueitem_t item = {0};
        // sle_announce_data_queue_print(manager->queue);
        sle_announce_data_queue_dequeue(manager->queue, &item);
        // 计算广播间隔时间
        uint8_t adv_interval_time = sle_mesh_get_adv_interval_time(item.time_us, item.frequency);
        // 启动广播
         
        sle_mesh_boardcast_announce_start(handle, adv_interval_time,  &item.sle_mesh_comm_value, item.payload , item.payload_len);
        ret = sle_announce_timer_start(handle, item.time_us);
        if (ret == ERRCODE_SUCC)
        {
            manager->active_timers[manager->active_count++] = item.time_us;
            sle_print("Started announce with peer_addr: ");
            for (size_t i = 0; i < SLE_ADDR_LEN; i++)
            {
                sle_print("%02X ", item.peer_addr[i]);
            }
            sle_print(",time_us %d, priority %d\r\n", item.time_us, item.priority);


//          if (item.priority != 1 && item.sle_mesh_comm_value.Message_Flag != SLE_UART_MESH_MESSAGE_FLAG_INMESH_ACK)
            // if (item.priority != 1  )
            // {
            //     sle_announce_data_queue_enqueue(manager->queue, item.peer_addr, item.time_us, item.frequency, item.payload, get_string_length(item.payload, SLE_MESH_PAYLOAD_MAX_LEN),&item.sle_mesh_comm_value, SLE_ANNOUNCE_MIN_PRIORITY);
            // }

        }
        else
        {
            sle_print("sle_announce_timer_start failed\r\n");
        }
    }
    else
    {
        manager->is_broadcasting = true;
    }
    return QUEUE_SUCCESS;
}

 

/*****************************************句柄管理器***********************************************/

// 初始化句柄管理器
void sle_handle_manager_init(sle_handle_manager_t *manager)
{
    // 将所有句柄标记为未分配
    for (uint8_t i = 0; i < SLE_MESH_MAX_HANDLES; i++)
    {
        manager->entries[i].is_allocated = 0;
    }
    LOS_MuxCreate(&manager->mutex);
}
// 删除句柄管理器
void sle_handle_manager_delete(sle_handle_manager_t *manager)
{
    LOS_MuxDelete(&manager->mutex); // 删除互斥锁
}
// 分配一个新的句柄
uint8_t sle_handle_manager_allocate(sle_handle_manager_t *manager)
{
    LOS_MuxPend(manager->entries, LOS_WAIT_FOREVER); // 开启互斥锁
    // 遍历所有句柄，找到第一个未分配的句柄，将其标记为已分配并返回该句柄
    for (size_t i = 0; i < SLE_MESH_MAX_HANDLES; i++)
    {
        if (!manager->entries[i].is_allocated)
        {
            manager->entries[i].is_allocated = 1;
            LOS_MuxPost(manager->entries); // 释放互斥锁
            return i + 1;
        }
    }
    LOS_MuxPost(manager->entries);
    return 0;
}
// 释放一个句柄
void sle_handle_manager_free(sle_handle_manager_t *manager, uint8_t handle)
{
    handle = handle - 1;
    if (handle >= 0 && handle < SLE_MESH_MAX_HANDLES)
    {
        LOS_MuxPend(manager->entries, LOS_WAIT_FOREVER); // 开启互斥锁
        // 如果句柄已分配，则将其标记为未分配
        if (manager->entries[handle].is_allocated)
        {
            manager->entries[handle].is_allocated = 0;
            sle_print("handle %d freed\r\n", handle + 1);
        }
        LOS_MuxPost(manager->entries); // 释放互斥锁
    }
}


/************************************************************************************ */

uint32_t generate_version(uint8_t * Version) 
{
    static uint32_t ver = 0;
    
    if (ver == 0) ver = gt_uart_receive_state.http_get_version;
    
    Version[0] =  (ver >> 24) & 0xFF;;
    Version[1] =  (ver >> 16) & 0xFF;
    Version[2] =  (ver >> 8) & 0xFF;
    Version[3] =   ver & 0xFF;
    ver++;
    return ver;
}


void generate_time_stamp_version(uint8_t * Version)
{

    static uint32_t time_stamp_ver = 50000;
    
    sle_print("%d\r\n",time_stamp_ver);

    Version[0] =  (time_stamp_ver >> 24) & 0xFF;;
    Version[1] =  (time_stamp_ver >> 16) & 0xFF;
    Version[2] =  (time_stamp_ver >> 8) & 0xFF;
    Version[3] =   time_stamp_ver & 0xFF;
    time_stamp_ver++;
}