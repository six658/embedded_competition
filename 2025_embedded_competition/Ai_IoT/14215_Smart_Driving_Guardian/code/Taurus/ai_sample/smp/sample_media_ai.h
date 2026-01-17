/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef SAMPLE_MEDIA_AI_H
#define SAMPLE_MEDIA_AI_H

#include "sample_comm.h"
#include "list.h"
#include "osd_img.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#ifndef SAMPLE_PRT
#define SAMPLE_PRT(fmt...) \
    do { \
        printf("[%s]-%d: ", __FUNCTION__, __LINE__); \
        printf(fmt); \
    } while (0)
#endif

#define APIPE0    0
#define APIPE1    1
#define APIPE2    2
#define APIPE3    3

#define AIC_VENC_CHN_NUM       1

#define AIC_VPSS_GRP            0 // default use VPSS group
#define AIC_VPSS_ZIN_CHN        0 // default use VPSS amplification channel
#define AIC_VPSS_ZOUT_CHN       1 // default use VPSS narrowing channel

#define AICSTART_VI_OUTWIDTH    1920
#define AICSTART_VI_OUTHEIGHT   1080

/*
 * 比特常量
 * Bit constant
 */
#define HI_BIT0             0x01U
#define HI_BIT1             0x02U
#define HI_BIT2             0x04U
#define HI_BIT3             0x08U
#define HI_BIT4             0x10U
#define HI_BIT5             0x20U
#define HI_BIT6             0x40U
#define HI_BIT7             0x80U
#define HI_BIT8             0x0100U
#define HI_BIT9             0x0200U
#define HI_BIT10            0x0400U
#define HI_BIT11            0x0800U
#define HI_BIT12            0x1000U
#define HI_BIT13            0x2000U
#define HI_BIT14            0x4000U
#define HI_BIT15            0x8000U

/*
 * 标记组件，该组件是否启用
 * Flags to mark whether the component is enabled
 */
#define MPP_VI      HI_BIT0
#define MPP_VDEC    HI_BIT1
#define MPP_VPSS    HI_BIT2
#define MPP_VENC    HI_BIT3
#define MPP_VO      HI_BIT5

typedef SAMPLE_VI_CONFIG_S ViCfg;
typedef SAMPLE_VO_CONFIG_S VoCfg;
typedef VB_CONFIG_S VbCfg;

typedef struct SampleVoModeMux {
    HI_U32 u32WndNum;
    HI_U32 u32Square;
    HI_U32 u32Row;
    HI_U32 u32Col;
} SampleVoModeMux;

/*
 * VPSS通道配置
 * 用以设置一个通道的属性
 *
 * VPSS channel config.
 * Used to set the attributes of a channel.
 */
typedef struct VpssChnCfg {
    int id; // VpssChn ID
    VPSS_CHN_ATTR_S attr; // VpssChn attributes
} VpssChnCfg;

/*
 * VPSS参数配置
 * 每个VpssCfg对应1个VPSS组，及1个或多个VPSS通道
 *
 * VPSS param config.
 * Each VpssCfg corresponds to 1 VPSS group and 1 or more VPSS channels.
 */
typedef struct VpssCfg {
    VPSS_GRP grpId; // VpssGrp ID
    VPSS_GRP_ATTR_S grpAttr; // VpssGrp attributes

    int chnNum; // Configure the number of chnnels used
    VpssChnCfg chnCfgs[VPSS_MAX_PHY_CHN_NUM]; // pssChnCfg array, the first chnNum-1 elements are valid
} VpssCfg;

//venc结构体
typedef struct VencCfg {
    PIC_SIZE_E enSize;
    VENC_CHN VencChn;
    HI_U32  u32Profile;
    PAYLOAD_TYPE_E  enPayLoad;
    VENC_GOP_MODE_E enGopMode;
    VENC_GOP_ATTR_S stGopAttr;
    SAMPLE_RC_E enRcMode;
    HI_BOOL bRcnRefShareBuf;
    HI_U32 u32SupplementConfig;
} VencCfg;

typedef struct MppSess {
    uint32_t used; // The set of enabled components, set by the create() function

    ViCfg viCfg; // Optional ViCfg
    VpssCfg vpssCfg; // Optional VpssCfg

    VPSS_GRP vpssGrp; // VPSS group ID, -1 means that the corresponding MPP component is not started.
    VPSS_CHN vpssChn0; // VPSS channel[0] ID, -1 means that the corresponding MPP component is not started.
    VPSS_CHN vpssChn1; // VPSS channel[1] ID, -1 means that the corresponding MPP component is not started.
} MppSess;

// RTSP线程结构体
typedef struct RtspInfo
{
    VENC_CHN        VencChn;                    //venc通道
    PAYLOAD_TYPE_E  enPayLoad;                  //视频格式
    PIC_SIZE_E      enSize;                     //图片尺寸
    SAMPLE_RC_E     enRcMode;                   //视频模式
    HI_U32          u32Profile;                 //视频文件
    HI_BOOL         bRcnRefShareBuf ;           //是否共享存储空间
    VENC_GOP_ATTR_S stGopAttr;                  //venc组的地址
    VENC_GOP_MODE_E enGopMode;                  //venc模式
    int             tcpFd;                      //tcp连接
    int             rtpOutChnNum;               //通道数量
    VPSS_GRP        VpssGrp; // VPSS group ID, -1 means that the corresponding MPP component is not started.
    VPSS_CHN        VpssChn;
} RtspInfo;


typedef struct AicMediaInfo {
    VPSS_GRP vpssGrp;
    VPSS_CHN vpssChn0;
    VDEC_CHN vdecChn;
    VENC_CHN vencChn;
    VPSS_LOW_DELAY_INFO_S  stLowDelayInfo;

    ViCfg viCfg;
    VpssCfg vpssCfg;
    VoCfg voCfg;
    VbCfg vbCfg;
    VencCfg vencCfg;

    // MppSess
    MppSess *viSess; // VI(sensor)+VPSS
    int vpssFd;
    SIZE_S stSize;
    PIC_SIZE_E enPicSize;
    HI_U32  u32BlkSize;
	
    OsdSet *osds; // OSD set for Plug to output OSD in resFrm
} AicMediaInfo;

HI_S32 SampleCommVoStartDevMipi(VO_DEV VoDev, VO_PUB_ATTR_S* pstPubAttr);
HI_S32 SAMPLE_MEDIA_HAND_CLASSIFY(HI_VOID);

/*
 * 初始化vi配置
 * Init ViCfg
 */
void ViCfgInit(ViCfg* self);

/*
 * 初始化VPSS配置
 * Init VpssCfg
 */
void VpssCfgInit(VpssCfg* self);

/*
 * 设置VPSS组
 * Set up VPSS Group
 */
void VpssCfgSetGrp(VpssCfg* self,
    int grpId, const VPSS_GRP_ATTR_S* grpAttr, int maxWidth, int maxHeight);

/*
 * 增加一个VPSS通道
 * Add a VPSS channel
 */
VPSS_CHN_ATTR_S* VpssCfgAddChn(VpssCfg* self,
    int chnId, const VPSS_CHN_ATTR_S* chnAttr, int width, int height);

/*
 * 设置VI设备信息
 * Set VI DEV information
 */
void ViCfgSetDev(ViCfg* self, int devId, WDR_MODE_E wdrMode);

/*
 * 设置VI的PIPE信息
 * Set the PIPE information of the VI
 */
void ViCfgSetPipe(ViCfg* self, int pipe0Id, int pipe1Id, int pipe2Id, int pipe3Id);

/*
 * 设置VI通道
 * Set up the VI channel
 */
void ViCfgSetChn(ViCfg* self, int chnId, PIXEL_FORMAT_E pixFormat,
    VIDEO_FORMAT_E videoFormat, DYNAMIC_RANGE_E dynamicRange);

/*
 * 创建并启动{VI->VPSS}MppSess
 * Create and start {VI->VPSS}MppSess
 */
int ViVpssCreate(MppSess** sess, const ViCfg* viCfg, const VpssCfg* vpssCfg);

/*
 * 停止使用VpssCfg启动的VPSS
 * Terminate VPSS started with VpssCfg
 */
int VpssStop(const VpssCfg* cfg);

/*
 * 终止使用ViCfg启动的VI
 * Terminate VI started with ViCfg
 */
int ViStop(const ViCfg* viCfg);

/*
 * 启动VO到MIPI lcd通路
 * Start VO to MIPI lcd
 */
HI_S32 SampleCommVoStartMipi(SAMPLE_VO_CONFIG_S *pstVoConfig);

/*
 * 设置VO至MIPI通路，获取MIPI设备
 * Set VO config to MIPI, get MIPI device
 */
HI_S32 SAMPLE_VO_CONFIG_MIPI(HI_S32* mipiFD);

/*
 * 禁用MIPI Tx设备
 * Disable MIPI Tx device
 */
HI_S32 SAMPLE_VO_DISABLE_MIPITx(HI_S32 fd);

/*
 * 关闭MIPI Tx设备
 * Close MIPI Tx device
 */
HI_VOID SampleCloseMipiTxFd(HI_S32 fd);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* End of #ifndef __SAMPLE_MEDIA_AI_H__ */
