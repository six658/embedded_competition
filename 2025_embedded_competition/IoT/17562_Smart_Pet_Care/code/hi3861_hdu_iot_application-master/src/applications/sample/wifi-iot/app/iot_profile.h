#ifndef IOT_PROFILE_H_
#define IOT_PROFILE_H_
#include "iot_profile.h"
#include <stdint.h>

#define OC_BEEP_STATUS_ON       ((hi_u8) 0x01)
#define OC_BEEP_STATUS_OFF      ((hi_u8) 0x00)

#define WEIGHT_SERVICE           "Weight"
#define WEIGHT_KEY               "weight"

// 数据模型
typedef enum {
    EN_IOT_DATATYPE_INT = 0,
    EN_IOT_DATATYPE_LONG,
    EN_IOT_DATATYPE_FLOAT,
    EN_IOT_DATATYPE_DOUBLE,
    EN_IOT_DATATYPE_STRING,
    EN_IOT_DATATYPE_LAST,
} IoTDataType;




typedef struct _IoTProfileKV {
    char *key;
    IoTDataType type;
    union {
        int iValue;
        float fValue;
        double dValue;
        char *strValue;
        void *value;  // 兼容指针操作，但建议不使用
    };
    struct _IoTProfileKV *nxt;
} IoTProfileKV;



typedef struct {
    void *nxt;
    char *serviceID;
    char *eventTime;
    IoTProfileKV *serviceProperty;
} IoTProfileService;

typedef struct {
    int  retCode;
    const char   *respName;
    const char   *requestID;
    IoTProfileKV  *paras;
} IoTCmdResp;

int IoTProfileCmdResp(char *deviceID, IoTCmdResp *payload);
int IoTProfilePropertyReport(char *deviceID, IoTProfileService *payload);
void ReportCurrentWeight(int32_t weight);
void ReportAppetite(int32_t appetite);

#endif