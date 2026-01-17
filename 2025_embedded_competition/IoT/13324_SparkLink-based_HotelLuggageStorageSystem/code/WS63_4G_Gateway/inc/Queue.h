#ifndef QUEUE_H
#define QUEUE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "sle_common.h"
#include "component.h"


#define MAX_QUEUE_SIZE 1000
#define QUEUE_ITEM_SIZE 12
typedef enum {
    QUEUE_MAC_START_IDX = 0,
    QUEUE_VERSION_IDX = 6,
    QUEUE_RESET_TIME =  10 
}QUEUE_IDX_t;

typedef struct {
    uint8_t data[MAX_QUEUE_SIZE][QUEUE_ITEM_SIZE];
    int front;
    int rear;
    int size;
} Queue;

// 初始化队列
void gt_queue_initQueue(Queue* q);

void gt_queue_clearQueue(Queue *q);
// 检查队列是否为空
bool gt_queue_isEmpty(Queue* q);

// 检查队列是否已满
bool gt_queue_isFull(Queue* q);

// 入队
bool gt_queue_enqueue(Queue *q, uint8_t *device_mac, uint8_t *version, uint8_t * reset_time);


// 出队
bool gt_queue_dequeue(Queue* q, uint8_t * data);

// 判断子设备是否存在于队列中
int8_t gt_queue_isDeviceInQueue(Queue *q, uint8_t *device_mac);

bool gt_queue_isItemInQueue(Queue *q, uint8_t *device_mac, uint8_t *version, uint8_t * reset_time);


// 返回队列中的元素数量
int gt_queue_getQueueSize(Queue* q);

// 打印队列
void gt_queue_printQueue(Queue* q);


extern Queue  gt_queue_device_mac ; 
#endif // QUEUE_H