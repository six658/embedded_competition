#ifndef SLE_MY_SERVER_H
#define SLE_MY_SERVER_H
#include <stdint.h>
#include "sle_ssap_server.h"
#include "errcode.h"
//以后如果有新的属性添加，新的uuid应该就可以添加在这边
/* Service UUID */
#define SLE_UUID_SERVER_SERVICE        0x2222

/* Property UUID */
#define SLE_UUID_SERVER_NTF_REPORT     0x2323
/* Property Property */
#define SLE_UUID_TEST_PROPERTIES  (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)

/* Operation indication */
#define SLE_UUID_TEST_OPERATION_INDICATION  (SSAP_OPERATE_INDICATION_BIT_READ | \
                                             SSAP_OPERATE_INDICATION_BIT_WRITE | \
                                             SSAP_OPERATE_INDICATION_BIT_NOTIFY)
// '|'
/* Descriptor Property */
#define SLE_UUID_TEST_DESCRIPTOR   (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)


typedef struct sle_link_state_info {
    uint16_t conn_id;               /* 链路Id */
    uint8_t link_state;             /* 链路状态 */
} sle_link_state_info_t;

errcode_t sle_my_enable_server_cbk(void);

#endif