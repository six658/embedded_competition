/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
 */

/**
 * @defgroup
 * @ingroup
 * @{
 */

#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H

extern sle_announce_seek_callbacks_t g_seek_cbk;
extern sle_connection_callbacks_t g_connect_cbk;
extern ssapc_callbacks_t g_ssapc_cbk;
extern float dataA[3];
extern int dataB[4];

void example_sle_seek_cbk_register(void);
void example_sle_connect_cbk_register(void);
void example_sle_ssapc_cbk_register(void);
errcode_t example_sle_client_send_string(const char *str);
#endif