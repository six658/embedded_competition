#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/time.h>

#include "hi_mipi_tx.h"
#include "sdk.h"
#include "sample_comm.h"
#include "base_interface.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "posix_help.h"
#include "rtspservice.h"
#include "rtputils.h"
#include "ringfifo.h"

#include "common.h"
#include "tcp_client.h"
#include "my_ptz.h"
#include "my_http.h"
#include "my_parse.h"
#include "sample_media_ai.h"
#include "parking_detect.h"


using namespace std;
using namespace cv;

HI_BOOL g_bAiProcessStopSignal = HI_FALSE;
HI_BOOL g_bRTSPProcessStopSignal = HI_FALSE;
HI_BOOL g_bPTZProcessStopSignal = HI_FALSE;
HI_BOOL g_bPostProcessStopSignal = HI_FALSE;

static HI_U32 g_num = 0;
AicMediaInfo g_aicMediaInfo = { 0 };

static pthread_t g_ptzProcessThread = 0;
static pthread_t g_rtspProcessThread = 0;
static pthread_t g_aiProcessThread = 0;
static pthread_t g_postProcessThread = 0;

extern AiPlugLib g_workPlug_yolo;
extern AiPlugLib g_workPlug_platenet;


#define AI_SAMPLE_CFG_FILE      "./sample_ai.conf"
#define BUFFER_SIZE           16    // buffer size

HI_CHAR acThreadName[16] = {0};

cv::Mat Parking_Mat;
char PostParkingName[BUFFER_SIZE];
ParkingObject PostParkingInfo;
int Parking_flag = 0;
pthread_mutex_t post_img_lock;

/*
 * 初始化venc配置
 * Init VencCfg
 */
void VencCfgInit(VencCfg* self)
{
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }

    self->enSize = PIC_1080P;

    self->VencChn = 0;

    self->u32Profile = 0;

    self->enPayLoad = PT_H265;

    self->enGopMode = VENC_GOPMODE_NORMALP;
    self->enRcMode = SAMPLE_RC_CBR;
    self->bRcnRefShareBuf = HI_TRUE;
    self-> u32SupplementConfig = HI_FALSE;
}

/*
 * 初始化vi配置
 * Init ViCfg
 */
void ViCfgInit(ViCfg* self)
{
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }

    SAMPLE_COMM_VI_GetSensorInfo(self);
    self->s32WorkingViNum = 1;
    self->as32WorkingViId[0] = 0;

    self->astViInfo[0].stSnsInfo.MipiDev =
        SAMPLE_COMM_VI_GetComboDevBySensor(self->astViInfo[0].stSnsInfo.enSnsType, 0);
    self->astViInfo[0].stSnsInfo.s32BusId = 0;
}

/*
 * 设置VI设备信息
 * Set VI device information
 */
void ViCfgSetDev(ViCfg* self, int devId, WDR_MODE_E wdrMode)
{
    HI_ASSERT(self);
    HI_ASSERT((int)wdrMode < WDR_MODE_BUTT);

    self->astViInfo[0].stDevInfo.ViDev = devId;
    self->astViInfo[0].stDevInfo.enWDRMode = (int)wdrMode < 0 ? WDR_MODE_NONE : wdrMode;
}

/*
 * 设置VI的PIPE信息
 * Set the PIPE information of the VI
 */
void ViCfgSetPipe(ViCfg* self, int pipe0Id, int pipe1Id, int pipe2Id, int pipe3Id)
{
    HI_ASSERT(self);

    self->astViInfo[0].stPipeInfo.aPipe[APIPE0] = pipe0Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE1] = pipe1Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE2] = pipe2Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE3] = pipe3Id;
}

/*
 * 设置VI通道
 * Set up the VI channel
 */
void ViCfgSetChn(ViCfg* self, int chnId, PIXEL_FORMAT_E pixFormat,
    VIDEO_FORMAT_E videoFormat, DYNAMIC_RANGE_E dynamicRange)
{
    HI_ASSERT(self);
    HI_ASSERT((int)pixFormat < PIXEL_FORMAT_BUTT);
    HI_ASSERT((int)videoFormat < VIDEO_FORMAT_BUTT);
    HI_ASSERT((int)dynamicRange < DYNAMIC_RANGE_BUTT);

    self->astViInfo[0].stChnInfo.ViChn = chnId;
    self->astViInfo[0].stChnInfo.enPixFormat =
        (int)pixFormat < 0 ? PIXEL_FORMAT_YVU_SEMIPLANAR_420 : pixFormat;
    self->astViInfo[0].stChnInfo.enVideoFormat =
        (int)videoFormat < 0 ? VIDEO_FORMAT_LINEAR : videoFormat;
    self->astViInfo[0].stChnInfo.enDynamicRange =
        (int)dynamicRange < 0 ? DYNAMIC_RANGE_SDR8 : dynamicRange;
}

/*
 * 初始化VPSS配置
 * Init VpssCfg
 */
void VpssCfgInit(VpssCfg* self)
{
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }
    self->grpId = -1;
    self->chnNum = 0;
}

/*
 * 设置VPSS组
 * Set up VPSS Group
 */
void VpssCfgSetGrp(VpssCfg* self,
    int grpId, const VPSS_GRP_ATTR_S* grpAttr, int maxWidth, int maxHeight)
{
    HI_ASSERT(self);
    HI_ASSERT(grpId >= 0);

    self->grpId = grpId;

    if (grpAttr) {
        self->grpAttr = *grpAttr;
    } else { // Set as default
        self->grpAttr.u32MaxW = maxWidth < 0 ? 0 : maxWidth;
        self->grpAttr.u32MaxH = maxHeight < 0 ? 0 : maxHeight;
        self->grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        self->grpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
        self->grpAttr.stFrameRate.s32SrcFrameRate = -1;
        self->grpAttr.stFrameRate.s32DstFrameRate = -1;
        self->grpAttr.bNrEn = HI_TRUE;
    }
}

/*
 * 增加一个VPSS通道
 * Add a VPSS channel
 */
VPSS_CHN_ATTR_S* VpssCfgAddChn(VpssCfg* self,
    int chnId, const VPSS_CHN_ATTR_S* chnAttr, int width, int height)
{
    HI_ASSERT(self);
    HI_ASSERT(self->chnNum < (sizeof(self->chnCfgs) / sizeof((self->chnCfgs)[0])));
    static const uint32_t depthDef = 2;
    VpssChnCfg *chnCfg = &self->chnCfgs[self->chnNum];

    if (chnAttr) {
        chnCfg->attr = *chnAttr;
    } else { // Set as default
        chnCfg->attr.u32Width = width < 0 ? 0 : width;
        chnCfg->attr.u32Height = height < 0 ? 0 : height;
        chnCfg->attr.enChnMode = VPSS_CHN_MODE_USER;
        chnCfg->attr.enVideoFormat = VIDEO_FORMAT_LINEAR;
        chnCfg->attr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        chnCfg->attr.enDynamicRange = DYNAMIC_RANGE_SDR8;
        chnCfg->attr.enCompressMode = COMPRESS_MODE_NONE;
        chnCfg->attr.stFrameRate.s32SrcFrameRate = -1;
        chnCfg->attr.stFrameRate.s32DstFrameRate = -1;
        chnCfg->attr.u32Depth = depthDef;
        chnCfg->attr.bMirror = HI_FALSE;
        chnCfg->attr.bFlip = HI_FALSE;
        chnCfg->attr.stAspectRatio.enMode = ASPECT_RATIO_NONE;
    }
    chnCfg->id = chnId;

    self->chnNum++;
    return &chnCfg->attr;
}

/*
 * 根据VPSS配置来启动VPSS
 * Start VPSS according to VPSS config
 */
int VpssStart(const VpssCfg* cfg)
{
    HI_ASSERT(cfg);
    VPSS_GRP grpId = cfg->grpId;
    HI_S32 ret;

    /*
     * 创建一个VPSS GROUP
     * Create a VPSS GROUP
     */
    ret = HI_MPI_VPSS_CreateGrp(grpId, &cfg->grpAttr);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_CreateGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }

    for (int i = 0; i < cfg->chnNum; i++) {
        /*
         * 设置VPSS通道属性
         * Set VPSS channel properties
         */
        ret = HI_MPI_VPSS_SetChnAttr(grpId, cfg->chnCfgs[i].id, &cfg->chnCfgs[i].attr);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_SetChnAttr(%d) FAIL, ret=%#x\n", cfg->chnCfgs[i].id, ret);
            return ret;
        }

        /*
         * 启用VPSS通道
         * Enable VPSS channel
         */
        ret = HI_MPI_VPSS_EnableChn(grpId, cfg->chnCfgs[i].id);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_EnableChn(%d) FAIL, ret=%#x\n", cfg->chnCfgs[i].id, ret);
            return ret;
        }
    }

    /*
     * 启用VPSS GROUP
     * Enable VPSS GROUP
     */
    ret = HI_MPI_VPSS_StartGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_StartGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }
    return HI_SUCCESS;
}

/*
 * 终止使用ViCfg启动的VI
 * Terminate VI started with ViCfg
 */
int ViStop(const ViCfg* viCfg)
{
    return SAMPLE_COMM_VI_StopVi((ViCfg*)viCfg);
}

/*
 * 停止使用VpssCfg启动的VPSS
 * Terminate VPSS started with VpssCfg
 */
int VpssStop(const VpssCfg* cfg)
{
    HI_ASSERT(cfg);
    VPSS_GRP grpId = cfg->grpId;
    HI_S32 ret;

    for (int i = 0; i < cfg->chnNum; i++) {
        /*
         * 禁用VPSS通道
         * Disable VPSS channel
         */
        ret = HI_MPI_VPSS_DisableChn(grpId, cfg->chnCfgs[i].id);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_DisableChn(%d, %d) FAIL, ret=%#x\n", grpId, cfg->chnCfgs[i].id, ret);
            return ret;
        }
    }

    /*
     * 禁用VPSS GROUP
     * Stop VPSS GROUP
     */
    ret = HI_MPI_VPSS_StopGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_StopGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }

    /*
     * 销毁一个VPSS GROUP
     * Destroy a VPSS GROUP
     */
    ret = HI_MPI_VPSS_DestroyGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_DestroyGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }
    return HI_SUCCESS;
}

/*
 * 根据VI配置来启动VI
 * Start VI according to ViCfg
 */
int ViStart(const ViCfg* viCfg)
{
    static const uint32_t frmRateDef = 30;
    SAMPLE_SNS_TYPE_E snsType = viCfg->astViInfo[0].stSnsInfo.enSnsType;
    ISP_CTRL_PARAM_S ispCtrlParam;
    HI_U32 frmRate;
    HI_S32 ret;

    ret = SAMPLE_COMM_VI_SetParam((ViCfg*)viCfg);
    if (ret != 0) {
        SAMPLE_PRT("SAMPLE_COMM_VI_SetParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    /*
     * 通过Sensor型号来获取帧率
     * Get the frame rate through the Sensor model
     */
    SAMPLE_COMM_VI_GetFrameRateBySensor(snsType, &frmRate);
    ret = HI_MPI_ISP_GetCtrlParam(viCfg->astViInfo[0].stPipeInfo.aPipe[0], &ispCtrlParam);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_ISP_GetCtrlParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    ispCtrlParam.u32StatIntvl = frmRate / frmRateDef;
    ret = HI_MPI_ISP_SetCtrlParam(viCfg->astViInfo[0].stPipeInfo.aPipe[0], &ispCtrlParam);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_ISP_SetCtrlParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    ret = SAMPLE_COMM_VI_StartVi((ViCfg*)viCfg);
    if (ret != 0) {
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi FAIL, ret=%#x\n", ret);
        return ret;
    }

    return HI_SUCCESS;
}

/*
 * 将VI绑定到VPSS
 * Bind VI to VPSS
 */
int ViBindVpss(VI_PIPE viPipe, VI_CHN viChn, VPSS_GRP vpssGrp)
{
    MPP_CHN_S srcChn;
    MPP_CHN_S dstChn;

    srcChn.enModId = HI_ID_VI;
    srcChn.s32DevId = viPipe;
    srcChn.s32ChnId = viChn;

    dstChn.enModId = HI_ID_VPSS;
    dstChn.s32DevId = vpssGrp;
    dstChn.s32ChnId = 0;

    int ret = HI_MPI_SYS_Bind(&srcChn, &dstChn);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_SYS_Bind(VI:%d, VPSS:%d) FAIL, ret=%#x\n", viChn, vpssGrp, ret);
        return ret;
    }

    return ret;
}

/*
 * 新的MppSess
 * New MppSess
 */
static MppSess* MppSessNew(void)
{
    MppSess *sess = (MppSess*)malloc(sizeof(*sess));
    if (sess == NULL) {
        SAMPLE_PRT("%s: malloc failed!\n", __FUNCTION__);
        HI_ASSERT(sess);
    }

    if (memset_s(sess, sizeof(*sess), 0, sizeof(*sess)) != EOK) {
        HI_ASSERT(0);
    }

    sess->vpssGrp = -1;
    sess->vpssChn0 = -1;
    sess->vpssChn1 = -1;

    return sess;
}

/*
 * 创建并启动{VI->VPSS}MppSess
 * Create and start {VI->VPSS}MppSess
 */
int ViVpssCreate(MppSess** sess, ViCfg* viCfg, VpssCfg* vpssCfg)
{
    HI_ASSERT(sess && viCfg && vpssCfg);
    *sess = NULL;
    int res;
    int ret;

    ret = ViStart(viCfg);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),ViStart failed!\n",ret);
        return ret;
    }

    ret = VpssStart(vpssCfg);
    if (ret != HI_SUCCESS) {
        ViStop(viCfg);
        SAMPLE_PRT("Error(%#x),VpssStart failed!\n",ret);
    }

    VI_PIPE pipeId = viCfg->astViInfo[0].stPipeInfo.aPipe[0];
    VI_CHN chnId = viCfg->astViInfo[0].stChnInfo.ViChn;
    ret = ViBindVpss(pipeId, chnId, vpssCfg->grpId);
    if (ret != HI_SUCCESS) {
        res = VpssStop(vpssCfg);
        SAMPLE_PRT("ViVpssCreate\n");
        if (res != 0) {
            SAMPLE_PRT("VpssStop FAIL, ret=%#x\n", res);
        }
        SAMPLE_PRT("Error(%#x),ViBindVpss failed!\n",ret);
    }

    MppSess *self = MppSessNew(); // todo:realease malloc
    *sess = self;
    self->viCfg = *viCfg;
    self->vpssCfg = *vpssCfg;
    self->used |= MPP_VI;
    self->used |= MPP_VPSS;
    self->vpssGrp = vpssCfg->grpId;
    self->vpssChn0 = vpssCfg->chnCfgs[0].id;
    self->vpssChn1 = vpssCfg->chnNum > 1 ? vpssCfg->chnCfgs[1].id : -1;
    return 0;
}

HI_VOID* SAMPLE_VENC_H265_H264(HI_VOID* arg)
{
    HI_S32 s32Ret;
    struct timespec ts = {1, 0};
   /******************************************
    start stream venc
    ******************************************/

    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(g_aicMediaInfo.vencCfg.enGopMode,&g_aicMediaInfo.vencCfg.stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Get GopAttr for %#x!\n", s32Ret);
        goto EXIT_VENC_H265_UnBind;
    }

    /***encode h.265 **/
    s32Ret = SAMPLE_COMM_VENC_Start(g_aicMediaInfo.vencCfg.VencChn,
                                    g_aicMediaInfo.vencCfg.enPayLoad,
                                    g_aicMediaInfo.vencCfg.enSize,
                                    g_aicMediaInfo.vencCfg.enRcMode,
                                    g_aicMediaInfo.vencCfg.u32Profile,
                                    g_aicMediaInfo.vencCfg.bRcnRefShareBuf,
                                    &g_aicMediaInfo.vencCfg.stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
        goto EXIT_VENC_H265_UnBind;
    }

    s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(g_aicMediaInfo.vpssGrp,g_aicMediaInfo.vpssChn,g_aicMediaInfo.vencChn);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Get GopAttr failed for %#x!\n", s32Ret);
        goto EXIT_VENC_H265_STOP;
    }

    /******************************************
     stream save process
    ******************************************/
    s32Ret = SAMPLE_COMM_VENC_StartGetStream(&g_aicMediaInfo.vencChn,AIC_VENC_CHN_NUM);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Start Venc failed!\n");
        goto EXIT_VENC_H265_UnBind;
    }

    while (HI_FALSE == g_bRTSPProcessStopSignal)
        nanosleep(&ts, NULL);

    SAMPLE_COMM_VENC_StopGetStream();

EXIT_VENC_H265_UnBind:
    SAMPLE_COMM_VPSS_UnBind_VENC(g_aicMediaInfo.vpssGrp,g_aicMediaInfo.vpssChn,g_aicMediaInfo.vencChn);
EXIT_VENC_H265_STOP:
    SAMPLE_COMM_VENC_Stop(g_aicMediaInfo.vencChn);

    return HI_NULL;
}

// RTSP主线程
static HI_VOID* SAMPLE_RTSP_MAIN(HI_VOID* arg)
{
    int s32MainFd,temp;
    struct timespec ts = {1, 0};
    pthread_t id;
    //rtsp
    ringmalloc(256*1024);
    printf("RTSP server START\n");
    PrefsInit();
    printf("listen for RTSP client connecting...\n");
    signal(SIGINT, IntHandl);
    s32MainFd = tcp_listen(SERVER_RTSP_PORT_DEFAULT);
    if (ScheduleInit() == ERR_FATAL) {
        fprintf(stderr,"Fatal: Can't start scheduler %s, %i \nServer is aborting.\n", __FILE__, __LINE__);
        return HI_NULL;
    }
    RTP_port_pool_init(RTP_DEFAULT_PORT);
    pthread_create(&id, NULL, SAMPLE_VENC_H265_H264, NULL);
    pthread_detach(id);

    while (HI_FALSE == g_bRTSPProcessStopSignal) {
        nanosleep(&ts, NULL);
        EventLoop(s32MainFd);
    }

    return HI_NULL;
}

// PTZ控制主线程
static HI_VOID* SAMPLE_PTZ_MAIN(HI_VOID *arg)
{
    HI_S32 s32Ret = 0;

    HI_S32 ClientSocket = create_client_socket();
    if(ClientSocket == -1){
        SAMPLE_PRT("[error]:create_client_socket error =%d \n",ClientSocket);
        return HI_SUCCESS;
    }

    s32Ret = create_client_connect(ClientSocket,PTZ_Host,PTZ_Port,-1);
    if (s32Ret < 0)
    {
        SAMPLE_PRT("create_client_connect error: %d\n",s32Ret);
        close(ClientSocket);
        return HI_NULL;
    }
    else
        SAMPLE_PRT("Create connect from %s\n", PTZ_Host);

    // 连接初始化
    s32Ret = Device_Init(ClientSocket);
    if(s32Ret < 0)
    {
        SAMPLE_PRT("Device_Init faild: %d\n", s32Ret);
        return HI_NULL;
    }

    while (HI_FALSE == g_bPTZProcessStopSignal)
    {
        s32Ret = PTZ_Control(ClientSocket);
        if(s32Ret < 0)
        {
            SAMPLE_PRT("PTZ_Control faild: %d\n", s32Ret);
            break;
        }
        else if(s32Ret >= 0)
        {
            if(s32Ret == 0)
                SAMPLE_PRT("PTZ_Control faild: %d\n", s32Ret);
            else
                SAMPLE_PRT("PTZ_Control success\n");           
            continue; 
        }
    }

    Device_Uninit(ClientSocket);
    return HI_NULL;
}

static HI_S32 Create_POST_Message(std::vector<uchar> &img_encode, char *name, ParkingObject *obj)
{
    int s32Ret = 0;
    IMGFile *post_image_buff = NULL;
    JSONFile *post_json_buff = NULL;
    
    post_json_buff = (JSONFile *)malloc(sizeof(JSONFile));
    memset_s(post_json_buff, sizeof(JSONFile), 0, sizeof(JSONFile));
    Info_Create(post_json_buff, name, obj);

    post_image_buff = (IMGFile *)malloc(sizeof(IMGFile));
    memset_s(post_image_buff, sizeof(IMGFile), 0, sizeof(IMGFile));
    post_image_buff->size = img_encode.size();
    post_image_buff->content = (unsigned char*)malloc(post_image_buff->size * sizeof(unsigned char));
    memset_s(post_image_buff->content, post_image_buff->size, 0, post_image_buff->size);
    for (int i = 0; i < post_image_buff->size; i++){
        post_image_buff->content[i] = img_encode[i];
    }

    s32Ret = http_post(POST_URL, post_image_buff, post_json_buff);

    free(post_json_buff->content);
    post_json_buff->content = NULL;
    free(post_json_buff);
    post_json_buff = NULL;

    free(post_image_buff->content);
    post_image_buff->content = NULL;
    free(post_image_buff);
    post_image_buff = NULL;

    return s32Ret;
}

static HI_VOID* SAMPLE_POST_MAIN(HI_VOID* arg)
{
    HI_S32 s32Ret = 0;

    int post_flag = 0;
    std::vector<uchar> img_encode;
    char PostName[BUFFER_SIZE];
    ParkingObject PostObject;

    while (HI_FALSE == g_bPostProcessStopSignal)
    {
        if (Parking_flag == 1 && post_flag == 0)
        {
            pthread_mutex_lock(&post_img_lock);
            
            memset(PostName, 0, sizeof(PostName));
            memcpy(PostName, PostParkingName, strlen(PostParkingName));
            PostObject.ParkingID = PostParkingInfo.ParkingID;
            PostObject.ParkingStatus = PostParkingInfo.ParkingStatus;
            memset(PostObject.carobject.number_plate, 0, BUFFER_SIZE);
            memcpy(PostObject.carobject.number_plate, PostParkingInfo.carobject.number_plate,strlen(PostParkingInfo.carobject.number_plate));
            memset(PostObject.ParkingTime, 0, BUFFER_SIZE);
            memcpy(PostObject.ParkingTime, PostParkingInfo.ParkingTime,strlen(PostParkingInfo.ParkingTime));
            PostObject.carobject.CarCoordinates.xmin = PostParkingInfo.carobject.CarCoordinates.xmin;
            PostObject.carobject.CarCoordinates.xmax = PostParkingInfo.carobject.CarCoordinates.xmax;
            PostObject.carobject.CarCoordinates.ymin = PostParkingInfo.carobject.CarCoordinates.ymin;
            PostObject.carobject.CarCoordinates.ymax = PostParkingInfo.carobject.CarCoordinates.ymax;

            cv::imencode(".jpg", Parking_Mat, img_encode);
                       
            Parking_flag = 0;
            post_flag = 1;

            pthread_mutex_unlock(&post_img_lock);
        }

        if (post_flag == 1)
        {
            // SAMPLE_PRT("status:%d\n", PostObject.ParkingStatus);

            s32Ret = Create_POST_Message(img_encode, PostParkingName, &PostObject);
            if (s32Ret < 0)
            {
                SAMPLE_PRT("Create_POST_Message error: %d\n",s32Ret);
                continue;
            }
            
            img_encode.clear();
            post_flag = 0;
        }
        
    }

    return HI_NULL;
}

static HI_VOID ParkingDetectAiProcess(VIDEO_FRAME_INFO_S frm)
{
    int ret;
    parking_detect detect;
    if (GetCfgBool("parking_detect_switch:support_parking_detect", true)) {
        if (g_workPlug_yolo.load_flag == 0 || g_workPlug_platenet.load_flag == 0) {
            ret = detect.ParkingDetectLoad();
            if (ret < 0) {
                g_workPlug_yolo.load_flag = 0;
                g_workPlug_platenet.load_flag = 0;
                SAMPLE_CHECK_EXPR_GOTO(ret < 0, PARKING_RELEASE,
                    "load parking detect model err, ret=%#x\n", ret);
            }
        }

        ret = detect.ParkingDetectCal(&frm);
        SAMPLE_CHECK_EXPR_GOTO(ret < 0, PARKING_RELEASE,
            "parking detect plug cal FAIL, ret=%#x\n", ret);

        // ret = HI_MPI_VENC_SendFrame(0, &frm, 0);
        // SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, PARKING_RELEASE,
        //     "HI_MPI_VO_SendFrame fail, Error(%#x)\n", ret);
    }

PARKING_RELEASE:
    ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn, &frm);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
            ret, g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn);
    }
}

static HI_VOID* GetVpssChnFrameParkingDetect(HI_VOID* arg)
{
    int ret;
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32MilliSec = 2000;

    SAMPLE_PRT("vpssGrp:%d, vpssChn:%d\n", g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn);

    while (HI_FALSE == g_bAiProcessStopSignal) {
        ret = HI_MPI_VPSS_GetChnFrame(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn, &frm, s32MilliSec);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",
                ret, g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn);
            ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn, &frm);
            if (ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
                    ret, g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn);
            }
            continue;
        }

        if (g_num == 0) {
            ConfBaseInit(AI_SAMPLE_CFG_FILE);
            SAMPLE_PRT("get vpss frame success, weight:%d, height:%d\n", frm.stVFrame.u32Width, frm.stVFrame.u32Height);
            g_num++;
        }

        ParkingDetectAiProcess(frm);
    }

    return HI_NULL;
}

static HI_VOID Pause(HI_VOID)
{
    printf("---------------press Enter key to exit!---------------\n");
    (void)getchar();
}

HI_VOID VencPramCfg(HI_VOID)
{
    VencCfgInit(&g_aicMediaInfo.vencCfg);
}

HI_VOID ViPramCfg(HI_VOID)
{
    ViCfgInit(&g_aicMediaInfo.viCfg);
    ViCfgSetDev(&g_aicMediaInfo.viCfg, 0, WDR_MODE_NONE);
    ViCfgSetPipe(&g_aicMediaInfo.viCfg, 0, -1, -1, -1);
    g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.enMastPipeMode = VI_OFFLINE_VPSS_OFFLINE;
    ViCfgSetChn(&g_aicMediaInfo.viCfg, 0, PIXEL_FORMAT_YVU_SEMIPLANAR_420,
             VIDEO_FORMAT_LINEAR, DYNAMIC_RANGE_SDR8);
    g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.enCompressMode = COMPRESS_MODE_SEG;
}

static HI_VOID StVbParamCfg(VbCfg *self)
{
    memset_s(&g_aicMediaInfo.vbCfg, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // 2: The number of buffer pools that can be accommodated in the entire system
    self->u32MaxPoolCnt              = 2;

    /*
     * 获取一帧图片的buffer大小
     * Get picture buffer size
     */
    g_aicMediaInfo.u32BlkSize = COMMON_GetPicBufferSize(g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height,
        SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    self->astCommPool[0].u64BlkSize  = g_aicMediaInfo.u32BlkSize;
    // 10: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[0].u32BlkCnt   = 10;

    /*
     * 获取raw buffer的大小
     * Get raw buffer size
     */
    g_aicMediaInfo.u32BlkSize = VI_GetRawBufferSize(g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height,
        PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    self->astCommPool[1].u64BlkSize  = g_aicMediaInfo.u32BlkSize;
    // 4: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[1].u32BlkCnt   = 4;
}

static HI_VOID VpssParamCfg(HI_VOID)
{
    VpssCfgInit(&g_aicMediaInfo.vpssCfg);
    VpssCfgSetGrp(&g_aicMediaInfo.vpssCfg, AIC_VPSS_GRP, NULL,
        g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Width);
    g_aicMediaInfo.vpssCfg.grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    VpssCfgAddChn(&g_aicMediaInfo.vpssCfg, AIC_VPSS_ZOUT_CHN, NULL, AICSTART_VI_OUTWIDTH, AICSTART_VI_OUTHEIGHT);
    HI_ASSERT(!g_aicMediaInfo.viSess);
}

static HI_S32 PTZThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(acThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "PTZProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_ptzProcessThread, NULL, SAMPLE_PTZ_MAIN, NULL);

    return s32Ret;
}

static HI_S32 RTSPThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(acThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "RTSPProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_rtspProcessThread, NULL, SAMPLE_RTSP_MAIN, NULL);

    return s32Ret;
}

static HI_S32 PostThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(acThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "PostProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_postProcessThread, NULL, SAMPLE_POST_MAIN, NULL);
    s32Ret = pthread_mutex_init(&post_img_lock,NULL);

    return s32Ret;
}

static HI_S32 ParkingDetectAiThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(acThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "AIProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_aiProcessThread, NULL, GetVpssChnFrameParkingDetect, NULL);

    return s32Ret;
}

static HI_S32 PauseDoUnloadParkingDetectModel(HI_VOID)
{
    HI_S32 s32Ret = HI_SUCCESS;
    parking_detect detect;
    if (GetCfgBool("parking_detect_switch:support_parking_detect", true)) {
        if (memset_s(&g_workPlug_yolo, sizeof(g_workPlug_yolo), 0x00, sizeof(g_workPlug_yolo)) != EOK) {
            HI_ASSERT(0);
        }
        if (memset_s(&g_workPlug_platenet, sizeof(g_workPlug_platenet), 0x00, sizeof(g_workPlug_platenet)) != EOK) {
            HI_ASSERT(0);
        }
        /*
         * 退出运行时，应卸载模型
         * When exiting the operation, the model should be unloaded
         */
        s32Ret = detect.ParkingDetectUnload();
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "unload prking detect model err:%x\n", s32Ret);
        ConfBaseExt();
        g_num = 0;
    }

    return s32Ret;
}

/*
 * 将sensor采集到数据显示到液晶屏上，同时创建线程运行停车检测推理计算
 * 视频输入->视频处理子系统->视频输出->显示屏
 *
 * Display the data collected by the sensor on the LCD screen,
 * and at the same time create a thread to run parking detect reasoning calculations
 * VI->VPSS->VO->MIPI
 */
HI_S32 sample_media::SAMPLE_MEDIA_PARKING_DETECT(HI_VOID)
{
    HI_S32             s32Ret;
    HI_S32             fd = 0;

    char *get_result = NULL;
    char get_url[BUFFER_SIZE] = {0};

    /*
     * 配置VENC参数
     * Config VENC parameter
     */
    VencPramCfg();

    /*
     * 配置VI参数
     * Config VI parameter
     */
    ViPramCfg();

    /*
     * 通过Sensor型号获取enPicSize
     * Obtain enPicSize through the Sensor type
     */
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(g_aicMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType,
        &g_aicMediaInfo.enPicSize);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get pic size by sensor fail, s32Ret=%#x\n", s32Ret);

    /*
     * 根据enPicSize，得到图片的宽高
     * Get picture size(w*h), according enPicSize
     */
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(g_aicMediaInfo.enPicSize, &g_aicMediaInfo.stSize);
    SAMPLE_PRT("AIC: snsMaxSize=%ux%u\n", g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get picture size failed, s32Ret=%#x\n", s32Ret);

    /*
     * 配置VB参数
     * Config VB parameter
     */
    StVbParamCfg(&g_aicMediaInfo.vbCfg);

    /*
     * 视频缓存池初始化以及MPI系统初始化
     * VB init & MPI system init
     */
    s32Ret = SAMPLE_COMM_SYS_Init(&g_aicMediaInfo.vbCfg);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "system init failed, s32Ret=%#x\n", s32Ret);

    /*
     * 配置VPSS参数
     * Config VPSS parameter
     */
    VpssParamCfg();
    s32Ret = ViVpssCreate(&g_aicMediaInfo.viSess, &g_aicMediaInfo.viCfg, &g_aicMediaInfo.vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "ViVpss Sess create FAIL, ret=%#x\n", s32Ret);

    g_aicMediaInfo.vpssGrp = AIC_VPSS_GRP;
    g_aicMediaInfo.vpssChn = AIC_VPSS_ZOUT_CHN;
    g_aicMediaInfo.vencChn = AIC_VENC_ZOUT_CHN;

    /*
     * 获取停车位信息
     * Create work thread to run rtsp
     */
    SAMPLE_PRT("+++++++++++parking init start++++++++++++++++\n");
    
    sprintf(get_url, GET_URL, Device_ID);
    s32Ret = http_get(get_url,&get_result);
    Info_Parse(get_result);

    SAMPLE_PRT("-----------parking init end----------------\n");

    /*
     * 创建工作线程运行ptz
     * Create work thread to run ptz
     */
    // s32Ret = PTZThreadProcess();
    // SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "ptz proccess thread creat fail:%s\n", strerror(s32Ret));
    
    /*
     * 创建工作线程运行rtsp
     * Create work thread to run rtsp
     */
    s32Ret = RTSPThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "rtsp proccess thread creat fail:%s\n", strerror(s32Ret));

    /*
     * 创建工作线程运行post
     * Create work thread to run post
     */
    s32Ret = PostThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "post proccess thread creat fail:%s\n", strerror(s32Ret));

    /*
     * 创建工作线程运行ai
     * Create work thread to run ai
     */
    s32Ret = ParkingDetectAiThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "ai proccess thread creat fail:%s\n", strerror(s32Ret));

    Pause();
    g_bAiProcessStopSignal = HI_TRUE;
    g_bRTSPProcessStopSignal = HI_TRUE;
    g_bPTZProcessStopSignal = HI_TRUE;
    g_bPostProcessStopSignal = HI_TRUE;
    /*
     * 等待一个线程结束，线程间同步的操作
     * Waiting for the end of a thread, the operation of synchronization between threads
     */
    pthread_join(g_aiProcessThread, NULL);
    pthread_join(g_rtspProcessThread, NULL);
    pthread_join(g_ptzProcessThread, NULL);
    pthread_join(g_postProcessThread, NULL);

    g_aiProcessThread = 0;
    g_rtspProcessThread = 0;
    g_ptzProcessThread = 0;
    g_postProcessThread = 0;

    PauseDoUnloadParkingDetectModel();
    Parking_Mat.release();

EXIT1:
    VpssStop(&g_aicMediaInfo.vpssCfg);
    SAMPLE_COMM_VI_UnBind_VPSS(g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
        g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicMediaInfo.vpssGrp);
    ViStop(&g_aicMediaInfo.viCfg);
    free(g_aicMediaInfo.viSess);
    Parking_Mat.release();
EXIT:
    SAMPLE_COMM_SYS_Exit();
    Parking_Mat.release();
    return s32Ret;
}
