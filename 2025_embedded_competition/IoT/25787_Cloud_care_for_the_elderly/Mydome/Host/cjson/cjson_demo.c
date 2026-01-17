#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "cJSON.h"

int string_length(char *str)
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

char *combine_strings(int str_amount, char *str1, ...)
{
    int length = string_length(str1) + 1;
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

    char *tem_str;
    while (--str_amount > 0) {
        tem_str = va_arg(args, char *);
        if (tem_str == NULL) {
            continue; // 跳过空字符串
        }
        length += string_length(tem_str);
        result = realloc(result, length);
        if (result == NULL) {
            return NULL; // 内存重新分配失败
        }
        strcat(result, tem_str); // 拼接字符串
    }
    va_end(args);

    return result; // 返回拼接后的字符串
}

char *make_int_json(char *id, char *version, const char *param_name, int value)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("Failed to create cJSON object\n");
        return NULL;
    }

    cJSON_AddStringToObject(root, "id", id);
    cJSON_AddStringToObject(root, "version", version);

    cJSON *params = cJSON_CreateObject();
    cJSON *nested_obj = cJSON_CreateObject();

    cJSON_AddNumberToObject(nested_obj, "value", value); 
    cJSON_AddItemToObject(params, param_name, nested_obj); 
    cJSON_AddItemToObject(root, "params", params);

    // 打印为字符串
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return json_str;
}

char *make_two_ints_json( 
                         const char *param_name1, int value1,
                         const char *param_name2, int value2)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("Failed to create cJSON object\n");
        return NULL;
    }

    cJSON_AddStringToObject(root, "id", "123");
    cJSON_AddStringToObject(root, "version", "1.0");

    cJSON *params = cJSON_CreateObject();

    // 第一个参数
    cJSON *nested_obj1 = cJSON_CreateObject();
    cJSON_AddNumberToObject(nested_obj1, "value", value1);
    cJSON_AddItemToObject(params, param_name1, nested_obj1);

    // 第二个参数
    cJSON *nested_obj2 = cJSON_CreateObject();
    cJSON_AddNumberToObject(nested_obj2, "value", value2);
    cJSON_AddItemToObject(params, param_name2, nested_obj2);

    cJSON_AddItemToObject(root, "params", params);

    // 打印为字符串
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);  // 释放内存

    return json_str;
}

char *make_float_json(char *id, char *version, const char *param_name, float value)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("Failed to create cJSON object\n");
        return NULL;
    }

    cJSON_AddStringToObject(root, "id", id);
    cJSON_AddStringToObject(root, "version", version);

    cJSON *params = cJSON_CreateObject();
    cJSON *nested_obj = cJSON_CreateObject();

    cJSON_AddNumberToObject(nested_obj, "value", value); // 现在支持浮点数
    cJSON_AddItemToObject(params, param_name, nested_obj);
    cJSON_AddItemToObject(root, "params", params);

    // 打印为字符串
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return json_str;
}



char *make_bool_json(char *id, char *version, const char *param_name, int bool_value)
{
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("Failed to create cJSON object\n");
        return NULL;
    }

    cJSON_AddStringToObject(root, "id", id);
    cJSON_AddStringToObject(root, "version", version);

    cJSON *params = cJSON_CreateObject();
    cJSON *nested_obj = cJSON_CreateObject();

    // 添加布尔值："value": true/false
    cJSON_AddBoolToObject(nested_obj, "value", bool_value);  // 1 表示 true，0 表示 false

    cJSON_AddItemToObject(params, param_name, nested_obj);
    cJSON_AddItemToObject(root, "params", params);

    // 打印为字符串
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);  // 注意：使用完后要释放内存

    return json_str;
}


//{"id":"5","version":"1.0","params":{"mode":true}}
int parse_json(char *json_string)
{
   
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return -1;
    }
    // 获取 paras 对象中的 beep 项
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    cJSON *mode =   cJSON_GetObjectItem(paras, "mode");
    // 检查并输出 beep 的值
    if (mode && cJSON_IsBool(mode)) {
        printf("mode: %d\n", mode->valueint);
        return mode->valueint;
    } else {
        printf("mode not found or is not a string\n");
    }
    // 释放内存
    cJSON_Delete(root);
    return -1;
}