#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "cJSON.h"
#include "cjson_demo.h"

int StringLength(char *str)
{
	if (str == NULL) {
		return 0;
	}
	int len = 0;
	char *temp_str = str;
	while (*temp_str++ != '\0') {
		len++;
	}
	return len;
}

char* combine_strings(int strAmount, char *str1, ...)
{
    int length = StringLength(str1) + 1;
    if (length == 1) {
        return NULL; // 如果第一个字符串为空
    }

    char *result = malloc(length);
    if (result == NULL) {
        return NULL; // 内存分配失败
    }
    
    strcpy(result, str1); // 复制第一个字符串

    va_list args;
    va_start(args, str1);

    char *temStr;
    while (--strAmount > 0) {
        temStr = va_arg(args, char*);
        if (temStr == NULL) {
            continue; // 跳过空字符串
        }
        length += StringLength(temStr);
        result = realloc(result, length);
        if (result == NULL) {
            return NULL; // 内存重新分配失败
        }
        strcat(result, temStr); // 拼接字符串
    }
    va_end(args);

    return result; // 返回拼接后的字符串
}

char *makeJson(char *service_id, int params_num, char** params_name, char** params_value)
{
    /*
    mqtt_publish(), the payload is {
        "services": [
            {
                "service_id": "AirConditioner",  // 服务ID（对应物模型中的服务）
                "properties": {              // 属性键值对
                    "current_temperature": "25.3"              // 属性值（需与物模型定义的数据类型匹配）
                    "target_temperature": "26.8"
                },
                "event_time": "2025-05-18T14:30:00Z"  // 可选，ISO8601时间戳
            }
        ]
    },
    */
    // 创建根JSON对象
    cJSON *root = cJSON_CreateObject();
    
    // 创建services数组
    cJSON *services = cJSON_CreateArray();
    
    // 创建服务对象
    cJSON *service = cJSON_CreateObject();
    cJSON_AddStringToObject(service, "service_id", service_id);
    
    // 创建properties对象
    cJSON *properties = cJSON_CreateObject();
    for(int i=0;i<params_num;i++)
    {
        cJSON_AddStringToObject(properties, params_name[i], params_value[i]);
    }
    cJSON_AddItemToObject(service, "properties", properties);
    
    // 组装完整结构
    cJSON_AddItemToArray(services, service);
    cJSON_AddItemToObject(root, "services", services);
    
    // 生成JSON字符串
    char *payload = cJSON_PrintUnformatted(root);
    
    // 释放内存
    cJSON_Delete(root);
    
    return payload;
}

char* parseJson(char* json_string, int parse_what) {
    cJSON *root = cJSON_Parse(json_string);
    if (!root) return NULL;

    cJSON* paras = cJSON_GetObjectItem(root, "paras");
    if (!paras) {
        cJSON_Delete(root);
        return NULL;
    }

    char *result = NULL;
    cJSON *target1 = NULL;
    cJSON *target2 = NULL;
    cJSON *target3 = NULL;
    //free(result);
    switch(parse_what) {
        case PARSE_BEEP:
            target1 = cJSON_GetObjectItem(paras, "beep_value");
            target2 = cJSON_GetObjectItem(paras, "motor_value");
            target3 = cJSON_GetObjectItem(paras, "protect_value");
            break;
/*         case PARSE_MOTOR:
            target = cJSON_GetObjectItem(paras, "motor_value");
            break;
        case PARSE_PROTECT:
            target = cJSON_GetObjectItem(paras, "protect_value");
            break; */
        case PARSE_NFC:
            target1 = cJSON_GetObjectItem(paras, "NFC_Set");
            break;
    }

    //if (target && cJSON_IsString(target)) {
        if(target1!=0)
        result = strdup(target1->valuestring); // 复制字符串
        else if(target2!=0)
        result = strdup(target2->valuestring); // 复制字符串        
        else
        result = strdup(target3->valuestring); // 复制字符串

    cJSON_Delete(root);
    return result; // 调用者需 free(result)
}
/* char* parseJson(char* json_string, int parse_what)
{
    char *string = NULL;
    cJSON *p1,*p2;
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    // 获取 items 对象
    cJSON *items = cJSON_GetObjectItem(root, "items");
    switch(parse_what)
    {
        case PARSE_BEEP:
            p1 = cJSON_GetObjectItem(items, "BeepState");
            p2 = cJSON_GetObjectItem(p1, "value");
            string = p2->valuestring;
            break;
        case PARSE_NFC:
            p1 = cJSON_GetObjectItem(items, "NFC_Set");
            p2 = cJSON_GetObjectItem(p1, "value");
            string = p2->valuestring;
            break;
    }
   
    // 释放内存
    cJSON_Delete(root);
    return string;
} */