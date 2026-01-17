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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <math.h>
#include <assert.h>


#include "hi_common.h"
#include "hi_comm_sys.h"
#include "hi_comm_svp.h"
#include "sample_comm_svp.h"
#include "sample_media_ai.h"
#include "hi_comm_ive.h"
#include "ai_infer_process.h"
#include "ai_util.h"
#include "nnie_infer.h"
#include "yolo_post.h"
#include "platenet_post.h"

using namespace cv;
using namespace std;

AiPlugLib g_workPlug_yolo = {0};
AiPlugLib g_workPlug_platenet = {0};

float ConfidenceThreshold=0.5;
char *cls_names[] = {"plate", "car"};

/*
 * 函数：基于模型文件创建Yolov3模型
 * function : Creat Yolov3 model basad mode file
 */
HI_S32 ai_infer_pro::Yolo3Create(const char* modelFile)
{
    HI_S32 s32Ret;

    /*
     * 加载Yolov3模型
     * Load Yolov3 model
     */
    SAMPLE_SVP_TRACE_INFO("Yolov3 Load model!\n");
    s32Ret = NNIE_Load_Model((char*)modelFile, &g_workPlug_yolo.model);
    g_workPlug_yolo.load_flag = 1;
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, NNIE_Load_Model failed!\n");

    /*
     * Yolov3参数初始化
     * Yolov3 parameter initialization
     */
    SAMPLE_SVP_TRACE_INFO("Yolov3 parameter initialization!\n");
    s32Ret = NNIE_Param_Init(&g_workPlug_yolo.cfg, &g_workPlug_yolo.param, &g_workPlug_yolo.model);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,NNIE_Param_Init failed!\n");

    return s32Ret;

    YOLOV3_FAIL_0:
        SAMPLE_PRT("Yolo3Create SampleSvpNnieYolov2Deinit\n");
        NNIE_Param_Deinit(&g_workPlug_yolo.param);
        NNIE_Unload_Model(&g_workPlug_yolo.model);
        free(&g_workPlug_yolo.cfg);
        return HI_FAILURE;
}

/*
 * 销毁Yolov3模型
 * Destroy Yolov3 model
 */
HI_VOID ai_infer_pro::Yolo3Destory(HI_VOID)
{
    NNIE_Param_Deinit(&g_workPlug_yolo.param);
    NNIE_Unload_Model(&g_workPlug_yolo.model);
    g_workPlug_yolo.load_flag = 0;
    SAMPLE_COMM_SVP_CheckSysExit();
    free(&g_workPlug_yolo.cfg);
}

/*
 * 对一帧rgb图片进行推理
 * Calculation rgb image
 */
HI_S32 ai_infer_pro::Yolo3CalImg(cv::Mat& imgRGB)
{
    int img_width = imgRGB.cols;
    int img_height = imgRGB.rows;
    int step = imgRGB.step;
    int c = imgRGB.channels();
    int num_classes = 80;
    int kBoxPerCell = 3;

    unsigned char *data = (unsigned char *)malloc(sizeof(unsigned char) * img_width * img_height * c);
    unsigned char *data1 = (unsigned char *)imgRGB.data;
    int count = 0;

    for (int k = 0; k < c; k++)
    {
        for (int i = 0; i < img_height; i++)
        {
            for (int j = 0; j < img_width; j++)
            {
                data[count++] = data1[i * step + j * c + k];
            }
        }
    }

    Tensor output_tensors[5] = {0};
    SAMPLE_SVP_NNIE_Forward(data, &g_workPlug_yolo.model, &g_workPlug_yolo.param, output_tensors);

    Tensor output0 = output_tensors[0];
    Tensor output1 = output_tensors[1];
    Tensor output2 = output_tensors[2];

    int feature_index0 = 0;
    int feature_index1 = 1;
    int feature_index2 = 2;

    float conf_threshold = 0.1;
    float nms_threshold = 0.4;
    int is_nms = 1;

    std::vector<int> ids;
    std::vector<cv::Rect> boxes;
    std::vector<float> confidences;

    const std::vector<std::vector<cv::Size2f>> anchors = {
        {{116, 90}, {156, 198}, {373, 326}},
        {{30, 61}, {62, 45}, {59, 119}},
        {{10, 13}, {16, 30}, {33, 23}}};

    parseYolov3Feature(img_width,
                       img_height,
                       num_classes,
                       kBoxPerCell,
                       feature_index0,
                       conf_threshold,
                       anchors[0],
                       output0,
                       ids,
                       boxes,
                       confidences);

    parseYolov3Feature(img_width,
                       img_height,
                       num_classes,
                       kBoxPerCell,
                       feature_index1,
                       conf_threshold,
                       anchors[1],
                       output1,
                       ids,
                       boxes,
                       confidences);

    parseYolov3Feature(img_width,
                       img_height,
                       num_classes,
                       kBoxPerCell,
                       feature_index2,
                       conf_threshold,
                       anchors[2],
                       output2,
                       ids,
                       boxes,
                       confidences);

    std::vector<int> indices;

    std::vector<ObjectDetection> detection_results;

    if (is_nms)
    {
        cv::dnn::NMSBoxes(boxes, confidences, conf_threshold, nms_threshold, indices);
    }
    else
    {
        for (int i = 0; i < boxes.size(); ++i)
        {
            indices.push_back(i);
        }
    }

    //{"data":["class":"dog","score":,0,4,"x":1,"y":2,"w":1,"h":2],[]}
	char temp[4096]={0};
	std::string r=temp;

    for (size_t i = 0; i < indices.size(); ++i)
    {
        int idx = indices[i];
        cv::Rect box = boxes[idx];

        // remap box in src input size.
        auto remap_box = RemapBoxOnSrc(cv::Rect2d(box), img_width, img_height);
        ObjectDetection object_detection;
        object_detection.box = remap_box;
        object_detection.cls_id = ids[idx] + 1;  //
        object_detection.confidence = confidences[idx];
        detection_results.push_back(std::move(object_detection));

        float xmin = object_detection.box.x;
        float ymin = object_detection.box.y;
        float xmax = object_detection.box.x + object_detection.box.width;
        float ymax = object_detection.box.y + object_detection.box.height;
        float confidence = object_detection.confidence;
        int cls_id = object_detection.cls_id;

		char *cls_name = cls_names[cls_id];
		if(confidence>ConfidenceThreshold)
		{
			printf("%d %s %.3f %.3f %.3f %.3f %.3f\n", cls_id, cls_name, confidence, xmin, ymin, xmax, ymax);
		}
		memset(temp,0,sizeof(temp));
		r+=temp;
    	if (i!= indices.size()-1)
    	{
    		r+=",";
    	}
		cv::rectangle(imgRGB, cv::Point(xmin,ymin),cv::Point(xmax,ymax),cv::Scalar(255,0,0), 3);
    }
	r+="]}";

    free(data),data=NULL;
    return indices.size();
}

/*
 * 函数：基于模型文件创建Yolov5模型
 * function : Creat Yolov5 model basad mode file
 */
HI_S32 ai_infer_pro::Yolo5Create(const char* modelFile)
{
    HI_S32 s32Ret;

    /*
     * 加载Yolov5模型
     * Load Yolov5 model
     */
    SAMPLE_SVP_TRACE_INFO("Yolov5 Load model!\n");
    s32Ret = NNIE_Load_Model((char*)modelFile, &g_workPlug_yolo.model);
    g_workPlug_yolo.load_flag = 1;
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV5_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, NNIE_Load_Model failed!\n");

    /*
     * Yolov5参数初始化
     * Yolov5 parameter initialization
     */
    SAMPLE_SVP_TRACE_INFO("Yolov5 parameter initialization!\n");
    s32Ret = NNIE_Param_Init(&g_workPlug_yolo.cfg, &g_workPlug_yolo.param, &g_workPlug_yolo.model);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV5_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,NNIE_Param_Init failed!\n");

    return s32Ret;

    YOLOV5_FAIL_0:
        SAMPLE_PRT("Yolo5Create SampleSvpNnieYolov2Deinit\n");
        NNIE_Param_Deinit(&g_workPlug_yolo.param);
        NNIE_Unload_Model(&g_workPlug_yolo.model);
        free(&g_workPlug_yolo.cfg);
        return HI_FAILURE;
}

/*
 * 销毁Yolov5模型
 * Destroy Yolov5 model
 */
HI_VOID ai_infer_pro::Yolo5Destory(HI_VOID)
{
    NNIE_Param_Deinit(&g_workPlug_yolo.param);
    NNIE_Unload_Model(&g_workPlug_yolo.model);
    g_workPlug_yolo.load_flag = 0;
    SAMPLE_COMM_SVP_CheckSysExit();
    free(&g_workPlug_yolo.cfg);
}

/*
 * 对一帧rgb图片进行推理
 * Calculation rgb image
 */
HI_S32 ai_infer_pro::Yolo5CalImg(cv::Mat& imgRGB, std::vector<Object>& objects)
{
    int img_width = imgRGB.cols;
    int img_height = imgRGB.rows;
    int step = imgRGB.step;
    int c = imgRGB.channels();
    int num_classes = 2;
    int kBoxPerCell = 3;

    unsigned char *data = (unsigned char *)malloc(sizeof(unsigned char) * img_width * img_height * c);
    unsigned char *data1 = (unsigned char *)imgRGB.data;
    int count = 0;

    for (int k = 0; k < c; k++)
    {
        for (int i = 0; i < img_height; i++)
        {
            for (int j = 0; j < img_width; j++)
            {
                data[count++] = data1[i * step + j * c + k];
            }
        }
    }

    Tensor output_tensors[5] = {0};


    SAMPLE_SVP_NNIE_Forward(data, &g_workPlug_yolo.model, &g_workPlug_yolo.param, output_tensors);

    free(data);
    data=NULL;

    Tensor output0 = output_tensors[0];
    Tensor output1 = output_tensors[1];
    Tensor output2 = output_tensors[2];

    float conf_threshold = 0.25;
    float nms_threshold = 0.45;

    std::vector<Object> proposals;
    std::vector<size_t> picked;

    const std::vector<std::vector<cv::Size2f>> anchors = {
        {{116, 90}, {156, 198}, {373, 326}},
        {{30, 61}, {62, 45}, {59, 119}},
        {{10, 13}, {16, 30}, {33, 23}}};

    yolov5_generate_proposals(output0, anchors[2], 8, conf_threshold, proposals);

    yolov5_generate_proposals(output1, anchors[1], 16, conf_threshold, proposals);

    yolov5_generate_proposals(output2, anchors[0], 32, conf_threshold, proposals);

    qsort_descent_inplace(proposals);

    yolo_nms(proposals, picked, nms_threshold);

    float src_img_w = (float)AICSTART_VI_OUTWIDTH;
    float src_img_h = (float)AICSTART_VI_OUTHEIGHT;
    float inference_img_w = (float)imgRGB.cols;
    float inference_img_h = (float)imgRGB.rows;

    float scale_w = src_img_w / inference_img_w;
    float scale_h = src_img_h / inference_img_h;

    for (size_t i = 0; i < picked.size(); ++i)
    {
        if (proposals[picked[i]].confidence > ConfidenceThreshold)
        {
            Object obj;
            obj = proposals[picked[i]];

            float x0 = obj.bbox.x * scale_w;
            float x1 = (obj.bbox.x + obj.bbox.width) * scale_w;
            float y0 = obj.bbox.y * scale_h;
            float y1 = (obj.bbox.y + obj.bbox.height) * scale_h;

            x0 = std::min(std::max(x0, 0.f), src_img_w - 1.0f);
            x1 = std::min(std::max(x1, 0.f), src_img_w - 1.0f);
            y0 = std::min(std::max(y0, 0.f), src_img_h - 1.0f);
            y1 = std::min(std::max(y1, 0.f), src_img_h - 1.0f);

            obj.bbox.x = x0;
            obj.bbox.y = y0;
            obj.bbox.width = x1 - x0;
            obj.bbox.height = y1 - y0;

            objects.push_back(obj);
        }
    }

    return objects.size();
}

/*
 * 函数：基于模型文件创建PlateNet模型
 * function : Creat PlateNet model basad mode file
 */
HI_S32 ai_infer_pro::PlateNetCreate(const char* modelFile)
{
    HI_S32 s32Ret;

    /*
     * 加载PlateNet模型
     * Load PlateNet model
     */
    SAMPLE_SVP_TRACE_INFO("PlateNet Load model!\n");
    s32Ret = NNIE_Load_Model((char*)modelFile, &g_workPlug_platenet.model);
    g_workPlug_platenet.load_flag = 1;
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, PLATENET_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, NNIE_Load_Model failed!\n");

    /*
     * PlateNet参数初始化
     * PlateNet parameter initialization
     */
    SAMPLE_SVP_TRACE_INFO("PlateNet parameter initialization!\n");
    s32Ret = NNIE_Param_Init(&g_workPlug_platenet.cfg, &g_workPlug_platenet.param, &g_workPlug_platenet.model);
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, PLATENET_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,NNIE_Param_Init failed!\n");

    return s32Ret;

    PLATENET_FAIL_0:
        SAMPLE_PRT("PlateNetCreate SampleSvpNniePlateNetDeinit\n");
        NNIE_Param_Deinit(&g_workPlug_platenet.param);
        NNIE_Unload_Model(&g_workPlug_platenet.model);
        free(&g_workPlug_platenet.cfg);
        return HI_FAILURE;
}

/*
 * 销毁PlateNet模型
 * Destroy PlateNet model
 */
HI_VOID ai_infer_pro::PlateNetDestory(HI_VOID)
{
    NNIE_Param_Deinit(&g_workPlug_platenet.param);
    NNIE_Unload_Model(&g_workPlug_platenet.model);
    g_workPlug_platenet.load_flag = 0;
    SAMPLE_COMM_SVP_CheckSysExit();
    free(&g_workPlug_platenet.cfg);
}

/*
 * 对一帧rgb图片进行推理
 * Calculation rgb image
 */
HI_S32 ai_infer_pro::PlateNetCalImg(cv::Mat& imgRGB, std::vector<int>& result)
{
    int img_width = imgRGB.cols;
    int img_height = imgRGB.rows;
    int step = imgRGB.step;
    int c = imgRGB.channels();

    unsigned char *data = (unsigned char *)malloc(sizeof(unsigned char) * img_width * img_height * c);
    unsigned char *data1 = (unsigned char *)imgRGB.data;
    int count = 0;

    for (int k = 0; k < c; k++)
    {
        for (int i = 0; i < img_height; i++)
        {
            for (int j = 0; j < img_width; j++)
            {
                data[count++] = data1[i * step + j * c + k];
            }
        }
    }

    Tensor output_tensors[5] = {0};

    SAMPLE_SVP_NNIE_Forward(data, &g_workPlug_platenet.model, &g_workPlug_platenet.param, output_tensors);
    free(data);
    data=NULL;

    Tensor output = output_tensors[0];

    platenet_get_result(output, result);

    return 0;
}
