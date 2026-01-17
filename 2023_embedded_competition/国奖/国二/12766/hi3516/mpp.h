#ifndef __MPP_H
#define __MPP_H

#include "sample_comm.h"

typedef struct hiSAMPLE_VPSS_CONFIG_S {
    VPSS_GRP grpId; // VPSS Group ID
    VPSS_GRP_ATTR_S grpAttr; // VPSS Group attributes
    HI_BOOL chnEnable[VPSS_MAX_PHY_CHN_NUM]; // Configure channels enabled
    VPSS_CHN_ATTR_S chnAttrs[VPSS_MAX_PHY_CHN_NUM]; // pssChnAttr array, the first chnNum-1 elements are valid
} SAMPLE_VPSS_CONFIG_S;

int mpp_init();
void mpp_exit();

#endif // __MPP_H
