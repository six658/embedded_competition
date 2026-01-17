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
char *make_json(char *service_id, char *temperature, char *humidity,char *CO2,char *BEEP,char *SW1,char *SW2,char *light,char *LED,char *fan)
// char *make_json(char *service_id, char *temperature, char *humidity,char *CO2,char *light)
{
    // 创建 JSON 对象
    cJSON *root = cJSON_CreateObject();
    // 创建 services 数组
    cJSON *services = cJSON_CreateArray();
    // 创建 service 对象
    cJSON *service = cJSON_CreateObject();
    cJSON_AddStringToObject(service, "service_id", service_id);

    // 创建 properties 对象
    cJSON *properties = cJSON_CreateObject();
    cJSON_AddStringToObject(properties, "temperature", temperature);
    cJSON_AddStringToObject(properties, "humidity", humidity);
    cJSON_AddStringToObject(properties, "CO2", CO2);
    cJSON_AddStringToObject(properties, "BEEP", BEEP);
    cJSON_AddStringToObject(properties, "SW1", SW1);
    cJSON_AddStringToObject(properties, "SW2", SW2);
    cJSON_AddStringToObject(properties, "light", light);
    cJSON_AddStringToObject(properties, "LED", LED);
    cJSON_AddStringToObject(properties, "fan", fan);
    // 将 properties 添加到 service
    cJSON_AddItemToObject(service, "properties", properties);

    // 将 service 添加到 services 数组
    cJSON_AddItemToArray(services, service);

    // 将 services 添加到 root
    cJSON_AddItemToObject(root, "services", services);

    // 打印 JSON 字符串
    char *json_string = cJSON_Print(root);
    // 释放内存
    cJSON_Delete(root);
    return json_string;
}
char *parse_json_beep(char *json_string,cJSON *object,char *value)//参数是cjson主题
{
    char *string = NULL;
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    // 获取 paras 对象中的 beep 项
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if(cJSON_GetObjectItem(paras, "beep")!=NULL)
    {
    object = cJSON_GetObjectItem(paras, "beep");
    printf("%s\r\n",object);
    // 检查并输出 beep 的值
    if (object && cJSON_IsString(object)) {
        printf("beep: %s\n", object->valuestring);
        string = object->valuestring;
    } else {
        printf("beep not found or is not a string\n");
    }
    // 释放内存
    cJSON_Delete(root);
    return string;
    }
    else{
        cJSON_Delete(root);
        return value;
    }
    
}
char *parse_json_led(char *json_string,cJSON *object,char *value)//参数是cjson主题
{
    char *string = NULL;
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    // 获取 paras 对象中的 beep 项
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if(cJSON_GetObjectItem(paras, "LED")!=NULL)
    {
        object = cJSON_GetObjectItem(paras, "LED");
    printf("%s\r\n",object);
    // 检查并输出 beep 的值
    if (object && cJSON_IsString(object)) {
        printf("LED: %s\n", object->valuestring);
        string = object->valuestring;
    } else {
        printf("LED not found or is not a string\n");
    }
    // 释放内存
    cJSON_Delete(root);
    return string;
    }
    else{
        cJSON_Delete(root);
        return value;
    }
    
}
char *parse_json_SW1(char *json_string,cJSON *object,char *value)//参数是cjson主题
{
    char *string = NULL;
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    // 获取 paras 对象中的 beep 项
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if(cJSON_GetObjectItem(paras, "SW1")!=NULL){
        object = cJSON_GetObjectItem(paras, "SW1");
    printf("%s\r\n",object);
    // 检查并输出 beep 的值
    if (object && cJSON_IsString(object)) {
        printf("LED: %s\n", object->valuestring);
        string = object->valuestring;
    } else {
        printf("fan not found or is not a string\n");
    }
    // 释放内存
    cJSON_Delete(root);
    return string;
    }
    else{
    cJSON_Delete(root);
    return value;
    }
    
}
char *parse_json_FAN(char *json_string,cJSON *object,char *value)//参数是cjson主题
{
    char *string = NULL;
    // 解析 JSON 字符串
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    // 获取 paras 对象中的 beep 项
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if(cJSON_GetObjectItem(paras, "fan")!=NULL)
    {
        object = cJSON_GetObjectItem(paras, "fan");
    printf("%s\r\n",object);
    // 检查并输出 beep 的值
    if (object && cJSON_IsString(object)) {
        printf("fan: %s\n", object->valuestring);
        string = object->valuestring;
    } else {
        printf("fan not found or is not a string\n");
    }
    // 释放内存
    cJSON_Delete(root);
    return string;
    }
    else
    {
        cJSON_Delete(root);
    return value;
    }
    
}
// 新增：根据命令名称动态解析参数的函数
char *parse_command_params(char *json_string, char *cmd_name,char *value) {
    char *param_value = NULL;
    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL) {
        printf("Error parsing JSON\n");
        return NULL;
    }
    cJSON *ab=cJSON_GetObjectItem(root,"command_name");
    if(strcmp(ab->valuestring,cmd_name)==0){
        // 获取 paras 对象
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if (paras == NULL) {
        printf("paras not found in JSON\n");
        cJSON_Delete(root);
        return NULL;
    }
    // 根据命令名称动态提取参数（支持 LED、fan、Beep 等）
    cJSON *param = cJSON_GetObjectItem(paras, "value"); 
    printf("%s\r\n",param);
    if (param && cJSON_IsString(param)) {
        param_value = param->valuestring; // 复制字符串，避免内存释放问题
        printf("%s value: %s\n", cmd_name, param_value);
    }else{
        cJSON_Delete(root);
        return value;
    } 
    }else {
        cJSON_Delete(root);
        return value;
    }
    cJSON_Delete(root);
    return param_value;
}