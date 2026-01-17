
#ifndef __COMMON_H
#define __COMMON_H

#include "ext_util.h"

#ifndef SAMPLE_PRT
#define SAMPLE_PRT(fmt...) \
    do { \
        printf("[%s]-%d: ", __FUNCTION__, __LINE__); \
        printf(fmt); \
    } while (0)
#endif

#define BUFFER_SIZE 1024

#define Device_ID 0x01

#define NTP_HOST "203.107.6.88"
#define NTP_PORT 123

#define PTZ_Host "192.168.2.3"
#define PTZ_Port 19999

#define GET_URL "http://192.168.2.2:8000/getpark/?cid=%d"
#define POST_URL "http://192.168.2.2:8000/uploadinfo/"

#define POST_FRM_WIDTH     1920
#define POST_FRM_HEIGHT    1080

#define BUFF_FRAME_HEADER_1 0xDE
#define BUFF_FRAME_HEADER_2 0XDD
#define BUFF_FRAME_TAIL_1 0xFA
#define BUFF_FRAME_TAIL_2 0xFB
#define BUFF_FRAME_LEN 0x0D
#define BUFF_CONTENT_LEN 0x05

#define CLS_PLATE 0
#define CLS_CAR   1

enum CarStatus
{
    CarStatus_Empty = 0,
    CarStatus_IN = 1,
    CarStatus_PARKING,
    CarStatus_OUT,
};

typedef struct
{
    RectBox CarCoordinates;
    char number_plate[BUFFER_SIZE];
}CarObject;

typedef struct
{
    int ParkingID;
    int ParkingStatus;
    int ParkingStatusFlag;
    float ParkingIOU;
    char ParkingTime[BUFFER_SIZE];
    RectBox ParkingCoordinates;
    CarObject carobject;
}ParkingObject;

typedef struct
{
    ParkingObject *Object;
    int ParkingCount;
    char ParkingName[BUFFER_SIZE];
}ParkingInfo;

typedef struct
{
    int horizontal;
    int vertical;
}PTZAngle;

typedef struct
{
    int size;
    unsigned char* content;
}IMGFile;

typedef struct
{
    int size;
    unsigned char* content;
}JSONFile;

extern const char plate_chr[][20];
extern ParkingInfo Init_Parking;
extern PTZAngle Init_Angle;

#endif