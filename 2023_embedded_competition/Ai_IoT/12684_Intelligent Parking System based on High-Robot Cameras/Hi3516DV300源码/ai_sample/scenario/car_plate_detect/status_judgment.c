#include "math.h"
#include "common.h"
#include "status_judgment.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef struct Box {
    float x;
    float y;
    float w;
    float h;
} Box;

// 计算两个框的交集面积
float intersectionArea(const Box* box1, const Box* box2) {
    float x1 = (box1->x > box2->x) ? box1->x : box2->x;
    float y1 = (box1->y > box2->y) ? box1->y : box2->y;
    float x2 = ((box1->x + box1->w) < (box2->x + box2->w)) ? (box1->x + box1->w) : (box2->x + box2->w);
    float y2 = ((box1->y + box1->h) < (box2->y + box2->h)) ? (box1->y + box1->h) : (box2->y + box2->h);

    float intersection_w = (x2 > x1) ? (x2 - x1) : 0;
    float intersection_h = (y2 > y1) ? (y2 - y1) : 0;

    return intersection_w * intersection_h;
}

// 计算两个框的IOU
float calculateIOU(const RectBox* rectbox1, const RectBox* rectbox2) {
    Box box1,box2;

    box1.x = (rectbox1->xmax + rectbox1->xmin) / 2;
    box1.y = (rectbox1->ymax + rectbox1->ymin) / 2;
    box1.w = rectbox1->xmax - rectbox1->xmin;
    box1.h = rectbox1->ymax - rectbox1->ymin;

    box2.x = (rectbox2->xmax + rectbox2->xmin) / 2;
    box2.y = (rectbox2->ymax + rectbox2->ymin) / 2;
    box2.w = rectbox2->xmax - rectbox2->xmin;
    box2.h = rectbox2->ymax - rectbox2->ymin;


    float intersection = intersectionArea(&box1, &box2);
    float union_area = (box1.w * box1.h) + (box2.w * box2.h) - intersection;

    return intersection / union_area;
}

/**
  * @name: CrossOrNotNew
  * @description: 判断车辆状态
  * @return -1:代表该车没有停稳、入库、出库 其他:返回所在的车位的索引
  */

int CrossOrNotNew(RectBox* CarBox)
{
    int i = 0;
    int status = -1;

    float current_iou = 0;
    float last_iou = 0;

    for(i = 0;i < Init_Parking.ParkingCount;i++)
    {
        last_iou = Init_Parking.Object[i].ParkingIOU;
        current_iou = calculateIOU(CarBox, &Init_Parking.Object[i].ParkingCoordinates);
        
        if (fabs(current_iou - last_iou) <= 0.15)
        {
            // SAMPLE_PRT("parking:%d, last_iou:%f, current_iou: %f, flag=%d\n",Init_Parking.Object[i].ParkingID, last_iou, current_iou, Init_Parking.Object[i].ParkingStatus);
            if(current_iou >= 0.5 && last_iou < 0.5)             //正在入库
            {
                if (Init_Parking.Object[i].ParkingStatus == CarStatus_Empty || Init_Parking.Object[i].ParkingStatus == CarStatus_OUT)              //前一状态为空车位
                {
                    Init_Parking.Object[i].ParkingStatus = CarStatus_IN;
                    return i;
                }
            }
            else if(current_iou < 0.45 && last_iou >= 0.45)        //正在出库
            {
                if (Init_Parking.Object[i].ParkingStatus == CarStatus_PARKING || Init_Parking.Object[i].ParkingStatus == CarStatus_IN)            //前一状态为停稳
                {
                    Init_Parking.Object[i].ParkingStatus = CarStatus_OUT;
                    return i;
                }
            }
            else if(current_iou >= 0.73 && last_iou >= 0.73)       //停稳
            {
                if (Init_Parking.Object[i].ParkingStatus == CarStatus_IN)                 //前一状态为正在入库
                {
                    Init_Parking.Object[i].ParkingStatus = CarStatus_PARKING;
                    return i;
                }
            }
            else if(current_iou <= 0.25 && last_iou <= 0.25)         //空车位
            {
                if (Init_Parking.Object[i].ParkingStatus == CarStatus_OUT)                 //前一状态为正在出库
                {
                    Init_Parking.Object[i].ParkingStatus = CarStatus_Empty;
                    return -1;
                }
            }
            Init_Parking.Object[i].ParkingIOU = current_iou;
        }
    }

    return -1;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */


