#include "Queue.h"

void gt_queue_initQueue(Queue *q)
{
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}
void gt_queue_clearQueue(Queue *q)
{
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}
// 检查队列是否为空
bool gt_queue_isEmpty(Queue *q)
{
    return q->size == 0;
}

// 检查队列是否已满
bool gt_queue_isFull(Queue *q)
{
    return q->size == MAX_QUEUE_SIZE;
}

// 入队
bool gt_queue_enqueue(Queue *q, uint8_t *device_mac, uint8_t *version, uint8_t * reset_time)
{
    if (gt_queue_isFull(q))
    {
        return false;
    }
    
    if  ( gt_queue_isDeviceInQueue(q, device_mac) >= 0)
    {                                                 
        int index= gt_queue_isDeviceInQueue(q, device_mac);
        uint32_t new_version = convert4BToUint32(version);
        uint32_t old_version = convert4BToUint32(&q->data[index][QUEUE_VERSION_IDX]);
        uint16_t new_reset_time = convert2BToUint16(reset_time);
        uint16_t old_reset_time = convert2BToUint16(&q->data[index][QUEUE_RESET_TIME]);
        
        if(new_reset_time > old_reset_time)
        {
            
            sle_print("UPDATE NEW_RESER COVER :%02x %02x %02x %02x %02x %02x is in queue\r\n", device_mac[0],device_mac[1],
                device_mac[2],device_mac[3],
                device_mac[4],device_mac[5]);
            sle_print("new_version: %d old_version: %d new_reset_time:%d old_reset_time:%d\r\n",new_version,old_version,new_reset_time,old_reset_time);
            memcpy(&q->data[index][QUEUE_RESET_TIME],reset_time, 2);
            memcpy(&q->data[index][QUEUE_VERSION_IDX],version, 4);
            return true ;
        }
        else if (new_version > old_version)
        {
            sle_print("UPDATE NEW_VERSION COVER :%02x %02x %02x %02x %02x %02x is in queue\r\n",    device_mac[0],device_mac[1],
                                                                                                    device_mac[2],device_mac[3],
                                                                                                    device_mac[4],device_mac[5]);
            sle_print("new_version: %d old_version: %d new_reset_time:%d old_reset_time:%d\r\n",new_version,old_version,new_reset_time,old_reset_time);
            memcpy(&q->data[index][QUEUE_VERSION_IDX],version,4);
            return true ;
        }
        else
        {
            return false;
        }
    
    }
    else
    {
         
        sle_print("device_mac :%02x %02x %02x %02x %02x %02x is not in queue\r\n",  device_mac[0],device_mac[1],
                                                                                    device_mac[2],device_mac[3],
                                                                                    device_mac[4],device_mac[5]);
            q->rear = (q->rear + 1) % MAX_QUEUE_SIZE;

            memcpy(q->data[q->rear], device_mac, SLE_ADDR_LEN);

            if(version != NULL&& reset_time != NULL)
            {
            memcpy(&q->data[q->rear][QUEUE_VERSION_IDX] , version, 4);
            memcpy(&q->data[q->rear][QUEUE_RESET_TIME] , reset_time, 2);
            
            }else
            {
            memset(&q->data[q->rear][QUEUE_VERSION_IDX] , 0, 4);
            memset(&q->data[q->rear][QUEUE_RESET_TIME], 0, 2);
            }   
            

            q->size++;
            return true;
    }

}

// 出队
bool gt_queue_dequeue(Queue *q, uint8_t *data)
{
    if (gt_queue_isEmpty(q))
    {
        return false;
    }
    memcpy(data, q->data[q->front], QUEUE_ITEM_SIZE);
    q->front = (q->front + 1) % MAX_QUEUE_SIZE;
    q->size--;
    return true;
}

// 判断元素是否存在于队列中
int8_t gt_queue_isDeviceInQueue(Queue *q, uint8_t *device_mac)
{
    if (gt_queue_isEmpty(q))
    {
        
        return -1;
        /* code */
    }

    for (int i = 0; i < q->size; i++)
    {
        int index = (q->front + i) % MAX_QUEUE_SIZE;
        if (memcmp(q->data[index], device_mac, SLE_ADDR_LEN) == 0)
        {
            return index;
        }
    }
     
    
    return -1;
}

bool gt_queue_isItemInQueue(Queue *q, uint8_t *device_mac, uint8_t *version, uint8_t * reset_time)
{
    if (gt_queue_isEmpty(q))
    {
        // printf("gt_queue is empty\r\n");
        return false;
        /* code */
    }

    for (int i = 0; i < q->size; i++)
    {
        int index = (q->front + i) % MAX_QUEUE_SIZE;
        if (memcmp(q->data[index], device_mac, SLE_ADDR_LEN) == 0 )
        {
            
            return true;
        }
    }
    return false;
}

// 返回队列中的元素数量
int gt_queue_getQueueSize(Queue *q)
{
    return q->size;
}

// 打印队列
void gt_queue_printQueue(Queue *q)
{

    if (gt_queue_isEmpty(q))
    {
        sle_print("gt_queue is empty\r\n");
        return;
    }
    sle_print("gt_queue_printQueue:\r\n");
    for (int i = 0; i < q->size; i++)
    {
        int index = (q->front + i) % MAX_QUEUE_SIZE;
        sle_print("i:%d |", i + 1);

        sle_print("%02x %02x %02x %02x %02x %02x : ", q->data[index][0], q->data[index][1], q->data[index][2], q->data[index][3], q->data[index][4], q->data[index][5]);
        sle_print("%02x %02x %02x %02x : %02x %02x ", q->data[index][QUEUE_VERSION_IDX], q->data[index][QUEUE_VERSION_IDX + 1], q->data[index][QUEUE_VERSION_IDX + 2], q->data[index][QUEUE_VERSION_IDX + 3], q->data[index][QUEUE_RESET_TIME], q->data[index][QUEUE_RESET_TIME + 1]);
        sle_print("\r\n");
    }
}