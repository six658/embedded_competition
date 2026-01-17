/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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

#ifndef HISTREAMING_CLIENT_SERVER_H
#define HISTREAMING_CLIENT_SERVER_H

#include "hisignalling.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define NUM2 2
#define SBuf_LEN 33
#define PBUF_LEN 32
    void append_send_buff(const char *fmt, ...);
    /* Function Declarations */

    /**
     * @brief Send data using hisignalling protocol
     * @param buf Pointer to the data buffer to send
     * @param dataLen Length of the data to send
     * @return 0 on success, -1 on failure
     */
    unsigned int HisignallingMsgSend(char *buf, unsigned int dataLen);

    /**
     * @brief Signal handler for interrupt signals
     * @param sig Signal number
     */
    void interrupt_handler();
    static void SigIntHandler(int sig);
    void init(void);
    /**
     * @brief Handle GET requests from client
     * @param ar Link service structure
     * @param property Property name requested
     * @param value Buffer to store the value
     * @param len Length of the value buffer
     * @return Status code (StatusOk on success)
     */
    static int DoGET(struct LinkService *ar, const char *property, char *value, int len);

    /**
     * @brief Handle PUT requests from client
     * @param ar Link service structure
     * @param property Property name to modify
     * @param value New value to set
     * @param len Length of the value
     * @return Status code (StatusOk on success)
     */
    static int DoPUT(struct LinkService *ar, const char *property, char *value, int len);

    /**
     * @brief Get device type
     * @param ar Link service structure
     * @return Device type string
     */
    static const char *DoType(struct LinkService *ar);

    /**
     * @brief Send message using histreaming protocol
     * @param write_buffer Data buffer to send
     * @return 0 on success
     */
    static unsigned int HistreamingMsgSendSwitch(unsigned char *write_buffer);

    /**
     * @brief Start histreaming server
     * @return 0 on success
     */
    int HiSteramingServer(void);

    /**
     * @brief Prepare streaming data
     * @param send_buff Buffer to store the data
     * @return 0 on success
     */
    char HiStreamingData(char *send_buff);

    /**
     * @brief Main entry point for histreaming client-server application
     * @param argc Argument count
     * @param argv Argument vector
     * @return 0 on success
     */
    int hiStreamServerEntry(void);

    /* Global Variables */
    extern const char *g_device_type;
    extern unsigned int hisignallingPackageLen;
    extern unsigned char hisignallingSendBuf[HISIGNALLING_MSG_BUFF_LEN];
    extern char send_buff[SEND_BUFF_LEN];
    extern unsigned char light_on_off_buff[4];
    extern unsigned int led_flag;

#ifdef __cplusplus
}
#endif

#endif /* HISTREAMING_CLIENT_SERVER_H */