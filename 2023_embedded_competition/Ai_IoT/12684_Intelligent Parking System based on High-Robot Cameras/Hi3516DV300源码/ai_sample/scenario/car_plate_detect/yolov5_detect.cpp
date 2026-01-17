#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "ai_infer_process.h"
#include "yolov5_detect.h"

using namespace cv;
using namespace std;

extern AiPlugLib g_workPlug_yolo;

HI_S32 yolov5_detect::Yolo5DetectLoadModel(const char* model_path)
{
    HI_S32 ret;
    ai_infer_pro ai_infer;
    ret = ai_infer.Yolo5Create(model_path);
    SAMPLE_PRT("Yolo5DetectLoad ret:%d\n", ret);

    return ret;
}

HI_S32 yolov5_detect::Yolo5DetectUnloadModel(HI_VOID)
{
    ai_infer_pro ai_infer;
    ai_infer.Yolo5Destory();
    return 0;
}

HI_S32 yolov5_detect::Yolo5DetectCal(cv::Mat& image, std::vector<Object>& objects)
{
    ai_infer_pro ai_infer;

    int ret = ai_infer.Yolo5CalImg(image, objects);
    if (ret < 0) {
        SAMPLE_PRT("Detect Yolo5CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return ret;
}
