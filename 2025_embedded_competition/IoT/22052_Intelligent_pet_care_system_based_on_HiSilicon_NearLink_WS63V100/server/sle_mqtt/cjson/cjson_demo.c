#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "cJSON.h"

#include "pinctrl.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "tcxo.h"
#include "gpio.h"

#include "../sle/inc/server.h"
#include "../../pwm_demo/pwm_contral.h"

int StringLength(char *str)
{
    if (str == NULL)
    {
        return 0;
    }
    int len = 0;
    char *temp_str = str;
    while (*temp_str++ != '\0')
    {
        len++;
    }
    return len;
}

char *combine_strings(int strAmount, char *str1, ...)
{
    int length = StringLength(str1) + 1;
    if (length == 1)
    {
        return NULL;
    }

    char *result = malloc(length);
    if (result == NULL)
    {
        return NULL;
    }

    strcpy(result, str1);

    va_list args;
    va_start(args, str1);

    char *temStr;
    while (--strAmount > 0)
    {
        temStr = va_arg(args, char *);
        if (temStr == NULL)
        {
            continue;
        }
        length += StringLength(temStr);
        result = realloc(result, length);
        if (result == NULL)
        {
            return NULL;
        }
        strcat(result, temStr);
    }
    va_end(args);

    return result;
}

char *makeJson(char *service_id, char *temperature, char *humidity)
{

    cJSON *root = cJSON_CreateObject();

    cJSON *services = cJSON_CreateArray();

    cJSON *service = cJSON_CreateObject();
    cJSON_AddStringToObject(service, "motorcon", service_id);

    cJSON *properties = cJSON_CreateObject();
    cJSON_AddStringToObject(properties, "temperature", temperature);
    cJSON_AddStringToObject(properties, "humidity", humidity);

    cJSON_AddItemToObject(service, "properties", properties);

    cJSON_AddItemToArray(services, service);

    cJSON_AddItemToObject(root, "services", services);

    char *json_string = cJSON_Print(root);

    cJSON_Delete(root);
    return json_string;
}

char *parseJson(char *json_string)
{
    char *string = NULL;

    cJSON *root = cJSON_Parse(json_string);
    if (root == NULL)
    {
        printf("Error parsing JSON\r\n");
        return NULL;
    }

    cJSON *cmdname = cJSON_GetObjectItem(root, "command_name");
    if (cmdname == NULL || !cJSON_IsString(cmdname))
    {
        printf("command_name not found or is not a string\r\n");
        cJSON_Delete(root);
        return NULL;
    }

    if (strcmp(cJSON_GetStringValue(cmdname), "command") == 0)
    {

        cJSON *paras = cJSON_GetObjectItem(root, "paras");
        if (paras == NULL)
        {
            printf("paras not found\r\n");
            cJSON_Delete(root);
            return NULL;
        }

        cJSON *obj_speed = cJSON_GetObjectItem(paras, "speed");
        int speed = 60;
        if (obj_speed != NULL && cJSON_IsNumber(obj_speed))
        {
            speed = obj_speed->valueint;
        }
        printf("Speed value: %d\r\n", speed);

        cJSON *beep = cJSON_GetObjectItem(paras, "motor");
        if (beep && cJSON_IsString(beep))
        {
            printf("command motor: %s\r\n", beep->valuestring);
            string = strdup(beep->valuestring);

            if (strcmp(string, "ON") == 0)
            {
                uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);
                uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
                uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
            }
            else if (strcmp(string, "OFF") == 0)
            {
                uapi_pin_set_mode(2, HAL_PIO_FUNC_GPIO);
                uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
                uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
            }
            else
            {
                printf("Invalid beep value: %s\r\n", string);
            }
        }
        else
        {
            printf("Beep not found or is not a string\r\n");
        }
    }
    else
    {
        printf("Unsupported command: %s\r\n", cJSON_GetStringValue(cmdname));
    }

    cJSON_Delete(root);
    return string;
}