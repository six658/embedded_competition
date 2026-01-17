#ifndef CJSON_DEMO_H
#define CJSON_DEMO_H

char *makeJson(char *service_id, char *temperature, char *humidity);
char *parseJson(char *json_string);
char *combine_strings(int strAmount, char *str1, ...);

#endif