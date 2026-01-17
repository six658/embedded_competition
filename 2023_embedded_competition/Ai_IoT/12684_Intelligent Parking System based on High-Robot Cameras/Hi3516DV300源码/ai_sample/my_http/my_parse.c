#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>

#include "common.h"
#include "cJSON.h"
#include "my_parse.h"

//init key value
#define PTZ_INFO_ROOT                    "PTZ_angle"
#define PTZ_INFO_HORIZONTAL              "horizontal"
#define PTZ_INFO_vertical                "vertical"
#define PARKING_INFO_ROOT                "Parking_info"
#define PARKING_INFO_NAME                "Parking_name"
#define PARKING_INFO_NUM                 "Parking_number"
#define PARKING_INFO_POINT               "Parking_point"
#define POINT_INFO_ID                    "index"
#define POINT_INFO_X_MIN                 "minx"
#define POINT_INFO_X_MAX                 "maxx"
#define POINT_INFO_Y_MIN                 "miny"
#define POINT_INFO_Y_MAX                 "maxy"

// info key value
#define PARKING_NAME                     "Parking_name"
#define CAR_PARKING_ID                   "Parking_id"
#define CAR_PLATE_NUM                    "Plate_number"
#define CAR_PARKING_STATUS               "Car_status"
#define CAR_PARKING_TIME                 "Time_str"
#define Car_INFO_POINT                   "Car_point"
#define CAR_INFO_X_MIN                   "minx"
#define CAR_INFO_X_MAX                   "maxx"
#define CAR_INFO_Y_MIN                   "miny"
#define CAR_INFO_Y_MAX                   "maxy"

ParkingInfo Init_Parking;
PTZAngle Init_Angle;

static int json_info_parse(char *json_str, PTZAngle *PTZ_angle, ParkingInfo *parking_info)
{
    char* printf_str = NULL;

    //从缓冲区中解析出JSON结构
    cJSON * json= cJSON_Parse(json_str);
    if(NULL == json)                                                                                        
    {
		SAMPLE_PRT("ERROR Json is null\n");
        return -1;
    }

    cJSON* PTZ_Info = NULL;
    cJSON* Parking_Info = NULL;
    cJSON* pSub = NULL;
    cJSON* Parking_Points_Array = NULL;
    cJSON* Parking_Point = NULL;
    
    // 解析云台角度
    PTZ_Info = cJSON_GetObjectItem(json, PTZ_INFO_ROOT);

    pSub = cJSON_GetObjectItem(PTZ_Info, PTZ_INFO_HORIZONTAL);
    PTZ_angle->horizontal = pSub->valueint;

    pSub = cJSON_GetObjectItem(PTZ_Info, PTZ_INFO_vertical);
    PTZ_angle->vertical = pSub->valueint;
	
    // 解析停车场信息
	Parking_Info = cJSON_GetObjectItem(json, PARKING_INFO_ROOT);

    pSub = cJSON_GetObjectItem(Parking_Info, PARKING_INFO_NAME);
	strncpy(parking_info->ParkingName, pSub->valuestring, strlen(pSub->valuestring));
    
    pSub = cJSON_GetObjectItem(Parking_Info, PARKING_INFO_NUM);
    parking_info->ParkingCount = pSub->valueint;
    parking_info->Object = (ParkingObject *)malloc(sizeof(ParkingObject) * parking_info->ParkingCount);

    Parking_Points_Array = cJSON_GetObjectItem(Parking_Info, PARKING_INFO_POINT);

    int parking_size = cJSON_GetArraySize(Parking_Points_Array);

    if (parking_info->ParkingCount != parking_size)
    {
        SAMPLE_PRT("Parking_Point_Num error:%d\n", parking_size);
        return -1;
    }
    
    for (size_t i = 0; i < parking_size; i++)
    {
        Parking_Point = cJSON_GetArrayItem(Parking_Points_Array, i);
        
        pSub = cJSON_GetObjectItem(Parking_Point, POINT_INFO_ID);
        parking_info->Object[i].ParkingID = pSub->valueint;

        pSub = cJSON_GetObjectItem(Parking_Point, POINT_INFO_X_MIN);
        parking_info->Object[i].ParkingCoordinates.xmin = pSub->valueint;

        pSub = cJSON_GetObjectItem(Parking_Point, POINT_INFO_X_MAX);
        parking_info->Object[i].ParkingCoordinates.xmax = pSub->valueint;

        pSub = cJSON_GetObjectItem(Parking_Point, POINT_INFO_Y_MIN);
        parking_info->Object[i].ParkingCoordinates.ymin = pSub->valueint;

        pSub = cJSON_GetObjectItem(Parking_Point, POINT_INFO_Y_MAX);
        parking_info->Object[i].ParkingCoordinates.ymax = pSub->valueint;

        parking_info->Object[i].ParkingStatus = CarStatus_Empty;
        parking_info->Object[i].ParkingIOU = 0;
    }

    //将JSON结构所占用的数据空间释放
    cJSON_free(json);
    cJSON_free(PTZ_Info);
    cJSON_free(Parking_Info);
    cJSON_free(Parking_Points_Array);
    cJSON_free(Parking_Point);
    cJSON_free(pSub);

    return 0;
}

static int json_info_create(JSONFile *json_str, char *parking_name, int parking_id,char *plate_num, int car_status, char *time_str, RectBox *car)
{
    char* printf_str = NULL;
    int str_len = 0;

    //从缓冲区中解析出JSON结构
    cJSON * json= cJSON_CreateObject();
    if(NULL == json)                                                                                        
    {
		SAMPLE_PRT("Creat Json faild\n");
        return -1;
    }

    cJSON* Parking_Name = NULL;
    cJSON* Parking_ID = NULL;
    cJSON* Plate_Num = NULL;
    cJSON* Car_Status = NULL;
    cJSON* Time_String = NULL;
    cJSON* Car_Point = NULL;
    cJSON* pSub = NULL;
    
    Parking_Name = cJSON_CreateString(parking_name);
    cJSON_AddItemToObject(json, PARKING_NAME, Parking_Name);

    Parking_ID = cJSON_CreateNumber(parking_id);
    cJSON_AddItemToObject(json, CAR_PARKING_ID, Parking_ID);

    Plate_Num = cJSON_CreateString(plate_num);
    cJSON_AddItemToObject(json, CAR_PLATE_NUM, Plate_Num);

    Car_Status = cJSON_CreateNumber(car_status);
    cJSON_AddItemToObject(json, CAR_PARKING_STATUS, Car_Status);

    Time_String = cJSON_CreateString(time_str);
    cJSON_AddItemToObject(json, CAR_PARKING_TIME, Time_String);

    Car_Point = cJSON_CreateObject();
    cJSON_AddItemToObject(json, Car_INFO_POINT, Car_Point);

    pSub = cJSON_CreateNumber(car->xmin);
    cJSON_AddItemToObject(Car_Point, CAR_INFO_X_MIN, pSub);
    pSub = cJSON_CreateNumber(car->ymin);
    cJSON_AddItemToObject(Car_Point, CAR_INFO_Y_MIN, pSub);
    pSub = cJSON_CreateNumber(car->xmax);
    cJSON_AddItemToObject(Car_Point, CAR_INFO_X_MAX, pSub);
    pSub = cJSON_CreateNumber(car->ymax);
    cJSON_AddItemToObject(Car_Point, CAR_INFO_Y_MAX, pSub);

    printf_str = cJSON_PrintUnformatted(json);
    str_len = strlen(printf_str);

    json_str->size = str_len;
    json_str->content = (unsigned char *)malloc(json_str->size * sizeof(unsigned char));
    memset_s(json_str->content, json_str->size, 0, json_str->size);
    memcpy_s(json_str->content, json_str->size, printf_str, json_str->size);

    //将JSON结构所占用的数据空间释放
    cJSON_free(json);
    cJSON_free(Parking_Name);
    cJSON_free(Parking_ID);
    cJSON_free(Plate_Num);
    cJSON_free(Car_Status);
    cJSON_free(Time_String);
    free(printf_str);

    return 0;
}


int Info_Parse(char *json_str)
{
    int ret = 0;

    ret = json_info_parse(json_str, &Init_Angle, &Init_Parking);

    SAMPLE_PRT("PTZ Angle Info\n");
    SAMPLE_PRT("horizontal:%d\n",Init_Angle.horizontal);
    SAMPLE_PRT("vertical:%d\n",Init_Angle.vertical);

    SAMPLE_PRT("parking info:\n");
    SAMPLE_PRT("parking name:%s\n",Init_Parking.ParkingName);
    SAMPLE_PRT("parking number:%d\n",Init_Parking.ParkingCount);
    for (int i = 0; i < Init_Parking.ParkingCount; i++)
	{
		SAMPLE_PRT("---index=%d---x_min=%d---y_min=%d---x_max=%d---y_max=%d---\n", 
                                                        Init_Parking.Object[i].ParkingID,
                                                        Init_Parking.Object[i].ParkingCoordinates.xmin,
                                                        Init_Parking.Object[i].ParkingCoordinates.ymin,
                                                        Init_Parking.Object[i].ParkingCoordinates.xmax,
                                                        Init_Parking.Object[i].ParkingCoordinates.ymax);
	}

    return 0;
}

int Info_Create(JSONFile *json_str, char *name, ParkingObject *obj)
{
    int ret = 0;
    char *parking_name = name;
    int parking_id = obj->ParkingID;
    int status = obj->ParkingStatus;
    char *plate_num = obj->carobject.number_plate;
    char *time = obj->ParkingTime;
    RectBox carobj;
    carobj.xmin = obj->carobject.CarCoordinates.xmin;
    carobj.ymin = obj->carobject.CarCoordinates.ymin;
    carobj.xmax = obj->carobject.CarCoordinates.xmax;
    carobj.ymax = obj->carobject.CarCoordinates.ymax;


    SAMPLE_PRT("parking_name:%s,parking_id:%d,plate_num:%s,status:%d,time:%s\n", parking_name, parking_id, plate_num, status, time);
    SAMPLE_PRT("Car_Point: xmin:%d,ymin:%d,xmax:%d,ymax:%d\n", carobj.xmin, carobj.ymin, carobj.xmax, carobj.ymax);

    ret = json_info_create(json_str, parking_name, parking_id, plate_num, status, time, &carobj);

    return 0;
}

