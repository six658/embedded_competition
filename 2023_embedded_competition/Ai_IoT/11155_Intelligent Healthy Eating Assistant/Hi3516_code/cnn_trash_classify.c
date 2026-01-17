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

/*
 * 本文件将垃圾分类wk模型部署到板端，通过NNIE硬件加速进行推理。该文件提供了垃圾分类场景的API接口，
 * 包括模型的加载、模型的卸载、模型的推理、AI flag业务处理接口。支持语音实时播放功能。
 *
 * This file deploys the trash classification wk model to the board,
 * and performs inference through NNIE hardware acceleration.
 * This file provides API interfaces for trash classification scenarios,
 * including model loading, model unloading, model reasoning,
 * and AI flag business processing interfaces. Support audio real-time playback function.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/prctl.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "posix_help.h"
#include "audio_aac_adp.h"
#include "base_interface.h"
#include "osd_img.h"
#include "cnn_trash_classify.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define MODEL_FILE_TRASH    "/userdata/models/foodai_classify2_inst.wk" // Open source model conversion，垃圾分类的wk模型
#define SCORE_MAX           4096    // The score corresponding to the maximum probability
#define DETECT_OBJ_MAX      32
#define RET_NUM_MAX         4
#define THRESH_MIN          60      // 概率阈值，Acceptable probability threshold (over this value will be returned to the app)

#define FRM_WIDTH           256
#define FRM_HEIGHT          256
#define TXT_BEGX            20
#define TXT_BEGY            20

static int g_num = 108;         //垃圾类别号码
static int g_count = 0;
#define AUDIO_CASE_TWO     2
#define AUDIO_SCORE        60       // Confidence can be configured by yourself，置信度
#define AUDIO_FRAME        14       // Recognize once every 15 frames, can be configured by yourself
                                    //每隔多少帧识别一次
#define MULTIPLE_OF_EXPANSION 100   // Multiple of expansion
#define UNKOWN_TYPE           102   // Unkown Type
#define BUFFER_SIZE           16    // buffer size
#define MIN_OF_BOX            16    // min of box
#define MAX_OF_BOX            240   // max of box

static HI_BOOL g_bAudioProcessStopSignal = HI_FALSE;
static pthread_t g_audioProcessThread = 0;
static OsdSet* g_osdsTrash = NULL;
static HI_S32 g_osd0Trash = -1;

static SkPair g_stmChn = {
    .in = -1,
    .out = -1
};

/*
 * 将识别的结果进行音频播放!!
 * Audio playback of the recognition results
 */
static HI_VOID PlayAudio(const RecogNumInfo items)
{
    if  (g_count < AUDIO_FRAME) {
        g_count++;
        return;
    }

    const RecogNumInfo *item = &items;
    uint32_t score = item->score * MULTIPLE_OF_EXPANSION / SCORE_MAX;
    if ((score > AUDIO_SCORE) && (g_num != item->num)) {
        g_num = item->num;
        if (g_num != UNKOWN_TYPE) {    //UNKOWN_TYPE为102
            AudioTest(g_num, -1);
        }
    }
    g_count = 0;
}

static HI_VOID* GetAudioFileName(HI_VOID* arg)
{
    RecogNumInfo resBuf = {0};
    int ret;

    while (g_bAudioProcessStopSignal == false) {
        ret = FdReadMsg(g_stmChn.in, &resBuf, sizeof(RecogNumInfo));
        if (ret == sizeof(RecogNumInfo)) {
            PlayAudio(resBuf);
        }
    }

    return NULL;
}

/*
 * 加载垃圾分类wk模型
 * Load the trash classification wk model
 */
HI_S32 CnnTrashClassifyLoadModel(uintptr_t* model, OsdSet* osds)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    HI_CHAR audioThreadName[BUFFER_SIZE] = {0};

    ret = OsdLibInit();
    HI_ASSERT(ret == HI_SUCCESS);

    g_osdsTrash = osds;
    HI_ASSERT(g_osdsTrash);
    g_osd0Trash = OsdsCreateRgn(g_osdsTrash);
    HI_ASSERT(g_osd0Trash >= 0);

    ret = CnnCreate(&self, MODEL_FILE_TRASH);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("load food_ai classify model, ret:%d\n", ret);

    if (GetCfgBool("audio_player:support_audio", true)) {
        ret = SkPairCreate(&g_stmChn);
        HI_ASSERT(ret == 0);
        if (snprintf_s(audioThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "AudioProcess") < 0) {
            HI_ASSERT(0);
        }
        prctl(PR_SET_NAME, (unsigned long)audioThreadName, 0, 0, 0);
        ret = pthread_create(&g_audioProcessThread, NULL, GetAudioFileName, NULL);
        if (ret != 0) {
            SAMPLE_PRT("audio proccess thread creat fail:%s\n", strerror(ret));
            return ret;
        }
    }

    return ret;
}

/*
 * 卸载垃圾分类wk模型
 * Unload the trash classification wk model
 */
HI_S32 CnnTrashClassifyUnloadModel(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    SAMPLE_PRT("unload food_ai classify model success\n");
    OsdsClear(g_osdsTrash);

    if (GetCfgBool("audio_player:support_audio", true)) {
        SkPairDestroy(&g_stmChn);
        SAMPLE_PRT("SkPairDestroy success\n");
        g_bAudioProcessStopSignal = HI_TRUE;
        pthread_join(g_audioProcessThread, NULL);
        g_audioProcessThread = 0;
    }

    return HI_SUCCESS;
}

/*
 * 根据推理结果进行业务处理，OSD显示内容
 * Perform business processing based on inference results
 */
static HI_S32 CnnTrashClassifyFlag(const RecogNumInfo items[], HI_S32 itemNum, HI_CHAR* buf, HI_S32 size)
{
    HI_S32 offset = 0;
    HI_CHAR *trashName = NULL;
    HI_CHAR *trashName11 = NULL;   //单独名称

    offset += snprintf_s(buf + offset, size - offset, size - offset - 1, "trash classify: {");
    for (HI_U32 i = 0; i < itemNum; i++) {
        const RecogNumInfo *item = &items[i];
        uint32_t score = item->score * HI_PER_BASE / SCORE_MAX;
        if (score < THRESH_MIN) {
            break;
        }
        SAMPLE_PRT("----item----num:%d, score:%d, %s\n", item->num, score, trashName);  //输出到串口打印编号和得分
        switch (item->num) {
    case 0u:
        trashName = "Apple pie , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Apple pie";break;
    case 1u:
        trashName = "Baby back ribs , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Baby back ribs";break;
    case 2u:
        trashName = "Baklava , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Baklava";
        break;
    case 3u:
        trashName = "Beef carpaccio , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Beef carpaccio";
        break;
    case 4u:
        trashName = "Beef tartare , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Beef tartare";
        break;
    case 5u:
        trashName = "Beet salad , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Beet salad";
        break;
    case 6u:
        trashName = "Beignets , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Beignets";
        break;
    case 7u:
        trashName = "Bibimbap , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Bibimbap";
        break;
    case 8u:
        trashName = "Bread pudding , food standard calories:284.9kcal/100g , carbohydrate:48g/100g , fat:7.7g/100g , protein:5.9g/100g , cellulose:0g/100g ";
        trashName11 = "Bread pudding";
        break;
    case 9u:
        trashName = "Breakfast burrito , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Breakfast burrito";
        break;
    case 10u:
        trashName = "Bruschetta , food standard calories:174.05kcal/100g , carbohydrate:22.85g/100g , fat:7.61g/100g , protein:4.29g/100g , cellulose:1.5g/100g ";
        trashName11 = "Bruschetta";
        break;
    case 11u:
        trashName = "Caesar salad , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Caesar salad";
        break;
    case 12u:
        trashName = "Cannoli , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Cannoli";
        break;
    case 13u:
        trashName = "Caprese salad , food standard calories:226.12kcal/100g , carbohydrate:6.35g/100g , fat:19.38g/100g , protein:6.21g/100g , cellulose:0.76g/100g ";
        trashName11 = "Caprese salad";
        break;
    case 14u:
        trashName = "Carrot cake , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Carrot cake";
    break;
    case 15u:
        trashName = "Ceviche , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Ceviche";
        break;
    case 16u:
        trashName = "Cheesecake , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Cheesecake";
     break;
    case 17u:
        trashName = "Cheese plate , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Cheese plate";
        break;
    case 18u:
        trashName = "Chicken curry , food standard calories:104.25kcal/100g , carbohydrate:0g/100g , fat:3.98g/100g , protein:17.01g/100g , cellulose:0.22g/100g ";
        trashName11 = "Chicken curry";
        break;
    case 19u:
        trashName = "Chicken quesadilla , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Chicken quesadilla";
        break;
    case 20u:
        trashName = "Chicken wings , food standard calories:179.2kcal/100g , carbohydrate:2.7g/100g , fat:10.8g/100g , protein:17.8g/100g , cellulose:0g/100g ";
        trashName11 = "Chicken wings";
        break;
    case 21u:
        trashName = "Chocolate cake , food standard calories:468.25kcal/100g , carbohydrate:21.37g/100g , fat:38.49g/100g , protein:6.51g/100g , cellulose:5.18g/100g ";
        trashName11 = "Chocolate cake";
        break;
    case 22u:
        trashName = "Chocolate mousse , food standard calories:253.76kcal/100g , carbohydrate:0g/100g , fat:25.53g/100g , protein:5.45g/100g , cellulose:1.11g/100g ";
        trashName11 = "Chocolate mousse";
        break;
    case 23u:
        trashName = "Churros , food standard calories:424.77kcal/100g , carbohydrate:48.87g/100g , fat:22.21g/100g , protein:6.05g/100g , cellulose:2.6g/100g ";
        trashName11 = "Churros";
        break;
    case 24u:
        trashName = "Clam chowder , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Clam chowder";
        break;
    case 25u:
        trashName = "Club sandwich , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Club sandwich";
        break;
    case 26u:
        trashName = "Crab cakes , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Crab cakes";
        break;
    case 27u:
        trashName = "Creme brulee , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Creme brulee";
        break;
    case 28u:
        trashName = "Croque madame , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Croque madame";
        break;
    case 29u:
        trashName = "Cup cakes , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Cup cakes";
        break;
    case 30u:
        trashName = "Deviled eggs , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Deviled eggs";
        break;
    case 31u:
        trashName = "Donuts , food standard calories:364.9kcal/100g , carbohydrate:29.3g/100g , fat:24.5g/100g , protein:6.4g/100g , cellulose:0g/100g ";
        trashName11 = "Donuts";
        break;
     case 32u:
        trashName = "Dumplings , food standard calories:147kcal/100g , carbohydrate:19.25g/100g , fat:5g/100g , protein:6.96g/100g , cellulose:0.76g/100g ";
        trashName11 = "Dumplings";
        break;
    case 33u:
        trashName = "Edamame , food standard calories:131kcal/100g , carbohydrate:10.5g/100g , fat:5g/100g , protein:13.1g/100g , cellulose:4g/100g ";
        trashName11 = "Edamame";
        break;
    case 34u:
        trashName = "Eggs benedict , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Eggs benedict";
        break;
    case 35u:
        trashName = "Escargots , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Escargots";
        break;
    case 36u:
        trashName = "Falafel , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Falafel";
        break;
    case 37u:
        trashName = "Filet mignon , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Filet mignon";
        break;
    case 38u:
        trashName = "Fish and chips , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Fish and chips";
        break;
    case 39u:
        trashName = "Foie gras , food standard calories:488.3kcal/100g , carbohydrate:1.5g/100g , fat:8.3g/100g , protein:49.9g/100g , cellulose:0g/100g ";
        trashName11 = "Foie gras";
        break;
    case 40u:
        trashName = "French fries , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "French fries";
        break;
    case 41u:
        trashName = "French onion soup , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "French onion soup";
        break;
    case 42u:
        trashName = "French toast , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "French toast";
        break;
    case 43u:
        trashName = "Fried calamari , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Fried calamari";
        break;
    case 44u:
        trashName = "Fried rice , food standard calories:171.76kcal/100g , carbohydrate:31.68g/100g , fat:2.96g/100g , protein:4.05g/100g , cellulose:1.1g/100g ";
        trashName11 = "Fried rice";
        break;
    case 45u:
        trashName = "Frozen yogurt , food standard calories:163.2kcal/100g , carbohydrate:24.2g/100g , fat:5.6g/100g , protein:4g/100g , cellulose:0g/100g ";
        trashName11 = "Frozen yogurt";
        break;
    case 46u:
        trashName = "Garlic bread , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Garlic bread";
        break;
    case 47u:
        trashName = "Gnocchi , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Gnocchi";
        break;
    case 48u:
        trashName = "Greek salad , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Greek salad";
        break;
    case 49u:
        trashName = "Grilled cheese sandwich , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Grilled cheese sandwich";
        break;
    case 50u:
        trashName = "Grilled salmon , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Grilled salmon";
        break;
    case 51u:
        trashName = "Guacamole , food standard calories:161.1kcal/100g , carbohydrate:4g/100g , fat:15.3g/100g , protein:0.1g/100g , cellulose:3.5g/100g ";
        trashName11 = "Guacamole";
        break;
    case 52u:
        trashName = "Gyoza , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Gyoza";
        break;
    case 53u:
        trashName = "Hamburger , food standard calories:261kcal/100g , carbohydrate:30.5g/100g , fat:8.4g/100g , protein:14.7g/100g , cellulose:0g/100g ";
        trashName11 = "Hamburger";
        break;
    case 54u:
        trashName = "Hot and sour soup , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Hot and sour soup";
        break;
    case 55u:
        trashName = "Hot dog , food standard calories:250kcal/100g , carbohydrate:18.4g/100g , fat:14.8g/100g , protein:10.6g/100g , cellulose:0g/100g ";
        trashName11 = "Hot dog";
        break;
    case 56u:
        trashName = "Huevos rancheros , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Huevos rancheros";
        break;
    case 57u:
        trashName = "Hummus , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Hummus";
        break;
    case 58u:
        trashName = "Ice cream , food standard calories:127kcal/100g , carbohydrate:17.3g/100g , fat:5.3g/100g , protein:2.4g/100g , cellulose:0g/100g ";
        trashName11 = "Ice cream";
        break;
    case 59u:
        trashName = "Lasagna , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Lasagna";
        break;
    case 60u:
        trashName = "Lobster bisque , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Lobster bisque";
        break;
    case 61u:
        trashName = "Lobster roll sandwich , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Lobster roll sandwich";
        break;
    case 62u:
        trashName = "Macaroni and cheese , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Macaroni and cheese";
        break;
    case 63u:
        trashName = "Macarons, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Macarons";
        break;
    case 64u:
        trashName = "Miso soup, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Miso soup";
        break;
    case 65u:
        trashName = "Mussels, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Mussels";
        break;
    case 66u:
        trashName = "Nachos, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Nachos";
        break;
    case 67u:
        trashName = "Omelette, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Omelette";
        break;
    case 68u:
        trashName = "Onion rings, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Onion rings";
        break;
    case 69u:
        trashName = "Oysters, food standard calories:62kcal/100g, carbohydrate:1.8g/100g, fat:0g/100g, protein:13.6g/100g, cellulose:0g/100g";
        trashName11 = "Oysters";
        break;
    case 70u:
        trashName = "Pad thai, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Pad thai";
        break;
    case 71u:
        trashName = "Paella, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Paella";
        break;
    case 72u:
        trashName = "Pancakes, food standard calories:270kcal/100g, carbohydrate:53.3g/100g, fat:0.42g/100g, protein:13.3g/100g, cellulose:0g/100g";
        trashName11 = "Pancakes";
        break;
    case 73u:
        trashName = "Panna cotta, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Panna cotta";
        break;
    case 74u:
        trashName = "Peking duck, food standard calories:436kcal/100g, carbohydrate:6g/100g, fat:38.4g/100g, protein:16.6g/100g, cellulose:0g/100g";
        trashName11 = "Peking duck";
        break;
    case 75u:
        trashName = "Pho, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Pho";
        break;
    case 76u:
        trashName = "Pizza, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Pizza";
        break;
    case 77u:
        trashName = "Pork chop, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Pork chop";
        break;
    case 78u:
        trashName = "Poutine, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Poutine";
        break;
    case 79u:
        trashName = "Prime rib, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Prime rib";
        break;
    case 80u:
        trashName = "Pulled pork sandwich, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Pulled pork sandwich";
        break;
    case 81u:
        trashName = "Ramen, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Ramen";
        break;
    case 82u:
        trashName = "Ravioli, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Ravioli";
        break;
    case 83u:
        trashName = "Red velvet cake, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Red velvet cake";
         break;
    case 84u:
        trashName = "Risotto, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Risotto";
        break;
    case 85u:
        trashName = "Samosa, food standard calories:375kcal/100g, carbohydrate:26.59g/100g, fat:27.38g/100g, protein:6.69g/100g, cellulose:0g/100g";
        trashName11 = "Samosa";
        break
    case 86u:
        trashName = "Sashimi , food standard calories:48kcal/100g , carbohydrate:1.4g/100g , fat:0g/100g , protein:10.5g/100g , cellulose:0g/100g ";
        trashName11 = "Sashimi";
        break;
    case 87u:
        trashName = "Scallops , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Scallops";
        break;
    case 88u:
        trashName = "Seaweed salad , food standard calories:97kcal/100g , carbohydrate:14.7g/100g , fat:3.4g/100g , protein:1.9g/100g , cellulose:0g/100g ";
        trashName11 = "Seaweed salad";
        break;
    case 89u:
        trashName = "Shrimp and grits , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Shrimp and grits";
        break;
    case 90u:
        trashName = "Spaghetti bolognese , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Spaghetti bolognese";
        break;
    case 91u:
        trashName = "Spaghetti carbonara , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Spaghetti carbonara";
        break;
    case 92u:
        trashName = "Spring rolls , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Spring rolls";
        break;
    case 93u:
        trashName = "Steak , food standard calories:104kcal/100g , carbohydrate:0g/100g , fat:3.3g/100g , protein:18.4g/100g , cellulose:0g/100g ";
        trashName11 = "Steak";
        break; 
    case 94u:
        trashName = "Strawberry shortcake , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Strawberry shortcake";
        break; 
    case 95u:
        trashName = "Sushi , food standard calories:140kcal/100g , carbohydrate:17.8g/100g , fat:4.97g/100g , protein:6.36g/100g , cellulose:0.84g/100g ";
        trashName11 = "Sushi";
        break; 
    case 96u:
        trashName = "Tacos , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Tacos";
        break; 
    case 97u:
        trashName = "Takoyaki , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Takoyaki";
        break; 
    case 98u:
        trashName = "Tiramisu , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Tiramisu";
        break; 
    case 99u:
        trashName = "Tuna tartare , food standard calories:375kcal/100g , carbohydrate:26.59g/100g , fat:27.38g/100g , protein:6.69g/100g , cellulose:0g/100g ";
        trashName11 = "Tuna tartare";
        break; 
    case 100u:
        trashName = "Waffles , food standard calories:257kcal/100g , carbohydrate:38.57g/100g , fat:8.57g/100g , protein:5.71g/100g , cellulose:1.43g/100g ";
        trashName11 = "Waffles";
        break;
    default:
        trashName = "Unknown";
        trashName11 = "Unknown";
        break;
    /*
            case 0u:
            case 1u:
            case 2u:
            case 3u:
            case 4u:
            case 5u:
                trashName = "atype Kitchen Waste";
                break;
            case 6u:
            case 7u:
            case 8u:
            case 9u:
                trashName = "btype Harmful Waste";
                break;
            case 10u:
            case 11u:
            case 12u:
            case 13u:
            case 14u:
            case 15u:
                trashName = "ctype Recyle Waste";
                break;
            case 16u:
            case 17u:
            case 18u:
            case 19u:
                trashName = "dtype Other Waste";
                break;
            default:
                trashName = "edype Unkown Waste";
                break;

    */
        }
        offset += snprintf_s(buf + offset, size - offset, size - offset - 1,
            "%s%s %u:%u%%", (i == 0 ? " " : ", "), trashName, (int)item->num, (int)score);   //输出到屏幕
        HI_ASSERT(offset < size);
    }
    offset += snprintf_s(buf + offset, size - offset, size - offset - 1, " }");
    HI_ASSERT(offset < size);
    return HI_SUCCESS;
}

/*
 * 先进行预处理，再使用NNIE进行硬件加速推理，不支持层通过AI CPU进行计算
 *
 * Perform preprocessing first, and then use NNIE for hardware accelerated inference,
 * and do not support layers to be calculated by AI CPU
 */
HI_S32 CnnTrashClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *resFrm)
{
    SAMPLE_PRT("begin Food_ClassifyCal\n");
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model; // reference to SDK sample_comm_nnie.h Line 99
    IVE_IMAGE_S img; // referece to SDK hi_comm_ive.h Line 143
    RectBox cnnBoxs[DETECT_OBJ_MAX] = {0};
    VIDEO_FRAME_INFO_S resizeFrm;  // Meet the input frame of the plug
    static HI_CHAR prevOsd[NORM_BUF_SIZE] = "";
    HI_CHAR osdBuf[NORM_BUF_SIZE] = "";
    /*
        01-Kitchen_Watermelon_rind    02_Kitchen_Egg_shell
        03_Kitchen_Fishbone           04_Kitchen_Eggplant
        05_Kitchen_Scallion           06_Kitchen_Mushromm
        07_Hazardous_Waste_battery    08_Hazardous_Expired_cosmetrics
        09_Hazardous_Woundplast       10_Hazardous_Medical_gauze
        11_Recyclabel_Old_dolls       12_Recyclabel_Old_clip
        13_Recyclabel_Toothbrush      14_Recyclabel_Milk_box
        15_Recyclabel_Old_handbag     16_Recyclabel_Zip_top_can
        17_other_Ciggrate_end         18_Other_Bad_closestool
        19_other_Brick                20_Other_Dish
        21_unkown_waste_or_background
    */
    RecogNumInfo resBuf[RET_NUM_MAX] = {0};
    HI_S32 resLen = 0;
    HI_S32 ret;
    IVE_IMAGE_S imgIn;

    cnnBoxs[0].xmin = MIN_OF_BOX;
    cnnBoxs[0].xmax = MAX_OF_BOX;
    cnnBoxs[0].ymin = MIN_OF_BOX;
    cnnBoxs[0].ymax = MAX_OF_BOX;

    ret = MppFrmResize(srcFrm, &resizeFrm, FRM_WIDTH, FRM_HEIGHT);  // resize 256*256
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "for resize FAIL, ret=%x\n", ret);

    ret = FrmToOrigImg(&resizeFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "for Frm2Img FAIL, ret=%x\n", ret);

    ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[0]); // Crop the image to classfication network
    SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%x\n", ret);

    ret = CnnCalImg(self, &imgIn, resBuf, sizeof(resBuf) / sizeof((resBuf)[0]), &resLen);
    SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "cnn cal FAIL, ret=%x\n", ret);

    HI_ASSERT(resLen <= sizeof(resBuf) / sizeof(resBuf[0]));
    ret = CnnTrashClassifyFlag(resBuf, resLen, osdBuf, sizeof(osdBuf));
    SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnTrashClassifyFlag cal FAIL, ret=%x\n", ret);

    if (GetCfgBool("audio_player:support_audio", true)) {
        if (FdWriteMsg(g_stmChn.out, &resBuf[0], sizeof(RecogNumInfo)) != sizeof(RecogNumInfo)) {
            SAMPLE_PRT("FdWriteMsg FAIL\n");
        }
    }

    /*
     * 仅当计算结果与之前计算发生变化时，才重新打OSD输出文字
     * Only when the calculation result changes from the previous calculation, re-print the OSD output text
     */
    if (strcmp(osdBuf, prevOsd) != 0) {
        HiStrxfrm(prevOsd, osdBuf, sizeof(prevOsd));
        
        HI_OSD_ATTR_S rgn;
        TxtRgnInit(&rgn, osdBuf, TXT_BEGX, TXT_BEGY, ARGB1555_YELLOW2); // font width and heigt use default 40
        OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);
        /*
         * 用户向VPSS发送数据
         * User sends data to VPSS
         */
        ret = HI_MPI_VPSS_SendFrame(0, 0, srcFrm, 0);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x), HI_MPI_VPSS_SendFrame failed!\n", ret);
        }
    }

    IveImgDestroy(&imgIn);
    MppFrmDestroy(&resizeFrm);

    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
