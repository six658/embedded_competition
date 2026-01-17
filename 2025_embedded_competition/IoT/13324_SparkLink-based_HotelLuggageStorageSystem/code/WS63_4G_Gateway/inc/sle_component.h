#ifndef _SLE_COMPONENT_H_
#define _SLE_COMPONENT_H_
#include "soc_osal.h"
#include "sle_common.h"
#include <stdlib.h>
#include "los_typedef.h"
#include "timer.h"
#include "sle_announce.h"      
#include "gt_common.h"
#include "main.h"



#define SLE_ADV_DATA_LEN_MAX 251
#define SLE_MESH_PAYLOAD_MAX_LEN 220
#define SLE_ADV_INTERVAL_MIN_DEFAULT 0xc8
#define SLE_ADV_INTERVAL_MAX_DEFAULT 0xc8
#define SLE_ADV_TX_POWER_DEFAULT 0x06
#define SLE_ADV_HANDLE_DEFAULT 0x01
#define SLE_ANNOUNCE_DATA_QUEUE_SIZE 20
#define SLE_ANNOUNCE_TIME_US_DEFAULT 2000000
#define SLE_ANNOUMCE_FREQUENCY_DEFAULT 100
#define SLE_ANNOUNCE_MIN_PRIORITY 4
#define SLE_TIMER2_HANDLE_MAX_NUM 4
#define SLE_SEEK_DATA_QUEUE_SIZE 20
#define SLE_SEEK_RESULT_DATA_LEN 18
#define SLE_INIT_WAIT_TIME 15000000

/*队列错误声明*/
typedef enum
{
    QUEUE_FAIL = 0x0,          // 操作队列错误
    QUEUE_SUCCESS = 0x01,      // 操作队列成功
    QUEUE_ERROR_FULL = 0x02,   // 队列已满
    QUEUE_ERROR_EMPTY = 0x03,  // 队列为空
    QUEUE_ERROR_beyond = 0x04, // 超出队列长度
    QUEUE_ERROR_repeat = 0x05, // 重复入队
} sle_queue_error_t;

/****************************************星闪自组网状态机********************************************/
typedef enum
{
    SLE_MESH_STATE_INIT = 0x00,               /*入网状态为初始化状态*/
    SLE_MESH_STATE_IDLE = 0x01,               /*入网状态为空闲状态*/
    SLE_MESH_STATE_WAITING_JOIN = 0x02,       /*入网状态为待入网状态，该状态下为等待网关的ACK，拒绝其他的入网邀请*/
    SLE_MESH_STATE_INMESH_GROUPED = 0x03,     /*入网状态为已入网已分组状态*/
    SLE_MESH_STATE_INMESH_NOT_GROUPED = 0x04, /*入网状态为已入网未分组状态*/
    /*状态最大值*/
    SLE_MESH_STATE_MAX,
} sle_mesh_state_t;

typedef enum
{
    SLE_MESH_EVENT_SEEK_FINISH = 0x00,         /*扫描周围设备完成*/
    SLE_MESH_EVENT_RECEIVE_INVITE_JOIN = 0x01, /*收到邀请入网数据*/
    SLE_MESH_EVENT_RECEIVE_ACK_DATA = 0x02,    /*收到ACK数据*/
    SLE_MESH_EVENT_DELETE_GROUP = 0x03,        /*删除分组*/
    SLE_MESH_EVENT_ADD_GROUP = 0x04,           /*添加分组*/
} sle_mesh_event_t;

/*状态处理函数，包括两个参数；上下文指针和事件*/
typedef void (*sle_mesh_statehandler)(void *context, sle_mesh_event_t event);
/*动作函数，包括两个参数；上下文指针和事件*/
typedef void (*sle_mesh_action)(void *context, sle_mesh_event_t event);
/*条件函数，包括两个参数；上下文指针和事件，有返回值，为uint8_t类型*/
typedef uint8_t (*sle_mesh_condition)(void *context, sle_mesh_event_t event);

/* 状态转换规则结构体, 用于定义状态之间的转换规则 */
typedef struct
{
    sle_mesh_state_t current_state; /* 当前状态 */
    sle_mesh_event_t event;         /* 表示触发状态转换的事件 */
    sle_mesh_condition condition;   /* 条件函数，用于判断是否满足执行该转换规则的条件 */
    sle_mesh_action action;         /* 动作函数，用于执行状态转换时需要执行的动作 */
    sle_mesh_state_t next_state;    /* 表示转换后的状态 */
    sle_mesh_statehandler handler;  /* 状态处理函数，用于处理进入新状态后的操作  */
} sle_mesh_transition_rule_t;

typedef struct
{
    sle_mesh_state_t current_state; /* 当前状态 */
} sle_mesh_state_machine_t;

// typedef struct
// {
//     sle_seek_result_data_t *seek_result_data;
//     sle_mesh_mac_queue_t *mesh_commnunicable_mac;
//     bool is_receive_invite;
//     bool is_receive_ack;
// } sle_mesh_state_context_t;
void sle_state_machine_init(sle_mesh_state_machine_t *machine);
uint8_t get_sle_mesh_current_state(sle_mesh_state_machine_t *machine);
void set_sle_mesh_current_state(sle_mesh_state_machine_t *machine, uint8_t state);

extern sle_mesh_state_machine_t sle_mesh_state_machine;

uint8_t get_string_length(const uint8_t *data, uint8_t max_length);

/****************************************广播数据存储器********************************************/
typedef struct
{
    uint8_t peer_addr[SLE_ADDR_LEN];
    uint32_t time_us;//广播的总时长
    uint8_t frequency;//广播的条数 
    sle_mesh_comm_value_t sle_mesh_comm_value;
    uint8_t payload[SLE_ADV_DATA_LEN_MAX];
    uint8_t payload_len;
    uint8_t priority // 优先级字段，1为最高优先级
} sle_announce_data_queueitem_t;

typedef struct
{
    sle_announce_data_queueitem_t items[SLE_ANNOUNCE_DATA_QUEUE_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} sle_announce_data_queue_t;

void sle_announce_data_queue_init(sle_announce_data_queue_t *queue);
uint8_t sle_announce_data_queue_is_empty(sle_announce_data_queue_t *queue);
uint8_t sle_announce_data_queue_is_full(sle_announce_data_queue_t *queue);
uint8_t sle_announce_data_queue_is_same(sle_announce_data_queue_t *queue, uint8_t *announce_payload, sle_mesh_comm_value_t *sle_mesh_comm_value,uint8_t *announce_peer_addr);
uint8_t sle_announce_data_queue_enqueue(sle_announce_data_queue_t *queue, uint8_t *announce_peer_addr, uint32_t announce_time_us, uint8_t announce_count, uint8_t *announce_payload,uint8_t announce_payload_len, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t announce_priority);
uint8_t sle_announce_data_queue_dequeue(sle_announce_data_queue_t *queue, sle_announce_data_queueitem_t *item);
uint8_t sle_announce_data_queue_remove_data(sle_announce_data_queue_t *queue, uint8_t *peer_addr, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t target_msg_flag);
void sle_announce_data_queue_print(sle_announce_data_queue_t *queue);

extern sle_announce_data_queue_t sle_announce_data_queue;

/****************************************句柄管理器********************************************/
#define SLE_MESH_MAX_HANDLES 3
typedef struct
{
    uint8_t is_allocated; // 是否被分配
} sle_handle_entry_t;

typedef struct
{
    sle_handle_entry_t entries[SLE_MESH_MAX_HANDLES]; // 句柄数组
    UINT32 mutex;                                     // 互斥锁
} sle_handle_manager_t;

extern sle_handle_manager_t sle_mesh_handle_manager; // 引用全局句柄管理器

void sle_handle_manager_init(sle_handle_manager_t *manager);
void sle_handle_manager_delete(sle_handle_manager_t *manager);
uint8_t sle_handle_manager_allocate(sle_handle_manager_t *manager);
void sle_handle_manager_free(sle_handle_manager_t *manager, uint8_t handle);

/***********************************广播时间管理器*********************************************/
#define SLE_MESH_ANNOUNCE_TIMER_IRQ_RPIO 1 /*中断优先级范围，从高到低：0-7*/

typedef struct
{
    sle_announce_data_queue_t *queue;
    timer_handle_t active_timers[SLE_MESH_MAX_HANDLES];
    uint8_t active_count;
    bool is_broadcasting;
} sle_announce_timeManager_t;

extern timer_handle_t timer1_handle[SLE_MESH_MAX_HANDLES];


errcode_t sle_timer1_init(timer_handle_t *timer1_handle);
void sle_announce_timer_callback(uintptr_t data);
errcode_t sle_announce_timer_start(uint8_t timer1_handle, uint32_t timer_us);
void sle_announce_time_manager_init(sle_announce_timeManager_t *manager, sle_announce_data_queue_t *announce_queue);
uint8_t sle_announce_time_manager_start_announce(sle_announce_timeManager_t *manager);
void sle_announce_data_generate(uint8_t data_type, uint8_t *seek_data, uint8_t *addr);

typedef enum
{
    ANNOUNCE_DATA_TYPE_ACK = 0x00,
    ANNOUNCE_DATA_TYPE_TO_PARENT = 0x01,
    ANNOUNCE_DATA_TYPE_TO_CHILDREN = 0x02,
    ANNOUCNE_DATA_TYPE_REJECT = 0x03,
    ANNOUNCE_DATA_TYPE_REPORT_MAC_ADDRESS = 0x04,
} announce_data_type_t;

typedef enum
{
    SLE_ANNOUNCE_DATA_PRIORITY_HIGH = 0x01,
    SLE_ANNOUNCE_DATA_PRIORITY_MIDDLE = 0x02,
    SLE_ANNOUNCE_DATA_PRIORITY_LOW = 0x03,
} announce_priority_t;

void sle_process_ack_data(uint8_t *seek_data);

extern sle_announce_timeManager_t sle_mesh_announce_timeManager;

// 邀请状态
typedef struct 
{
    uint8_t is_invite;
}sle_invite_state_t;

void sle_invite_state_init(void);
uint8_t get_sle_invite_state(sle_invite_state_t *is_invite);
void set_sle_invite_state(sle_invite_state_t *is_invite, uint8_t is_invite_value);

extern sle_invite_state_t sle_invite_state;

/****************************************************版本号管理器****************************************************************/

uint32_t generate_version(uint8_t * Version) ;

void generate_time_stamp_version(uint8_t * Version);

void sle_mesh_init(void);
uint8_t sle_memset(uint8_t *dest, uint8_t value, int32_t len);
uint8_t mac_is_empty(uint8_t *addr);
#endif
