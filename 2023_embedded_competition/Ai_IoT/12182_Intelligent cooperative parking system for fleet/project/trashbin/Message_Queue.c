#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "ohos_init.h"
#include "cmsis_os2.h"


#define NUM 1
#define STACK_SIZE 1024
#define QUEUE_SIZE 10
typedef struct {
    osThreadId_t thread_id;
    int count;
    char message_content[50];
} message_entry;
osMessageQueueId_t queue_id;

void sender_thread(int *arg)
{
    int count;
    message_entry sentry;
    (int)arg;
    while (NUM) {

        sentry.thread_id = osThreadGetId();
        sentry.count = count;
        strcpy(sentry.message_content, "");
        osMessageQueuePut(queue_id, (const int *)&sentry, 0, osWaitForever);
        count++;
        osDelay(5);
    }
}

void receiver_thread(int *arg)
{
    (int)arg;
    message_entry rentry;
    while (NUM) {
        osMessageQueueGet(queue_id, (int *)&rentry, NULL, osWaitForever);
        osThreadGetName(osThreadGetId()), rentry.count, osThreadGetName(rentry.thread_id));
        osDelay(5);
    }
}

osThreadId_t newThread(char *name, osThreadFunc_t func, int *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, 1024*2, 24, 0, 0
    };
    osThreadId_t tid = osThreadNew(func, arg, &attr);
    if (tid == NULL) {
        printf("Error: osThreadNew(%s) failed.\r\n", name);
    } else {
        printf("Error: osThreadNew(%s) success, thread id: %d.\r\n", name, tid);
    }
    return tid;
}

void Create_Message_Queue(int *arg)
{
    (int)arg;

    osMessageQueueNew(QUEUE_SIZE, sizeof(message_entry), NULL);
    newThread("receiver1", receiver_thread, NULL);
    newThread("sender1", sender_thread, NULL);
}

static void Thread_MessageQueue(void)
{
    osThreadAttr_t attr4_MessageQueue;

    attr4_MessageQueue.name = "rtosv2_msgq_main";
    attr4_MessageQueue.attr_bits = 0U;
    attr4_MessageQueue.cb_mem = NULL;
    attr4_MessageQueue.cb_size = 0U;
    attr4_MessageQueue.stack_mem = NULL;
    attr4_MessageQueue.stack_size = 1024;
    attr4_MessageQueue.priority = 24;

    if (osThreadNew((osThreadFunc_t)Create_Message_Queue, NULL, &attr4_MessageQueue) == NULL) {
        printf("[MessageTestTask] Failed to create rtosv2_msgq_main!\n");
    }
}


