/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef CJSON_DEMO_H
#define CJSON_DEMO_H

// char *make_json(char *service_id, char *temperature, char *humidity,char *CO2,char *light);
char *make_json(char *service_id, char *temperature, char *humidity,char *CO2,char *BEEP,char *SW1,char *SW2,char *light,char *LED,char *fan);
char *parse_json_FAN(char *json_string,cJSON *object,char *value);
char *parse_json_led(char *json_string,cJSON *object,char *value);
char *parse_json_SW1(char *json_string,cJSON *object,char *value);
char *parse_json_beep(char *json_string,cJSON *object,char *value);
char *combine_strings(int str_amount, char *str1, ...);
char *parse_command_params(char *json_string, char *cmd_name,char *value);
#endif