/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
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


int  parse_json(char *json_string);
char *combine_strings(int str_amount, char *str1, ...);
char *make_int_json(char *id, char *version, const char *param_name, int value);
char *make_float_json(char *id, char *version, const char *param_name, float value);
char *make_bool_json(char *id, char *version, const char *param_name, int bool_value);
char *make_two_ints_json(const char *param_name1, int value1,const char *param_name2, int value2);
#endif