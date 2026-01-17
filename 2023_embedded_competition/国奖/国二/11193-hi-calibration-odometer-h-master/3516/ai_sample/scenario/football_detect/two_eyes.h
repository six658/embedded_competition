#ifndef TWO_EYES_H
#define TWO_EYES_H

//#include <opencv2/opencv.hpp>  
//#include "opencv2/imgcodecs/legacy/constants_c.h"
//#include <opencv2/highgui/highgui_c.h>
//#include<opencv2/core/core_c.h>
//using namespace cv;


#ifdef __cplusplus 
extern "C" { 
#endif 

// SGBM算法参数
void sgbm_init();

/* 进行立体更正*/
void map_init();

 //打开摄像头
int open_cam(void);

/* 捕获图像 时间戳的函数 单独线程进行 */
int capture_img(void);
/* 将捕获图像线程停止标志位置ture */
void stop_cap_thread_func();

/*计时函数 flag = 0 重新计时，flag = 1 计算开始至今的时间*/
void record_time(int flag);

//int read_img(void);

/* 计算全视差图*/
int calcu_img_full(void);
/* 计算部分视差图*/
int calcu_img_part(int x_min,int y_min,int x_max,int y_max);



/*保存编号为i的一组照片*/
int save_img(int i);
/*裁剪图像*/
int crop_img(int x_min,int y_min,int x_max,int y_max);

void get_threeD(int x,int y,float *cx,float *cy,float *cz);



int detect_start_sig(int num,int *x_min,int *y_min,int *x_max,int *y_max,float *cx,float *cy,float *cz,float target_time_stamp);

signed int sg_x;
signed int sg_y;
signed int sg_z;
void cam_to_sg(float *cx,float *cy,float *cz);
void cam_to_imu(float *cx,float *cy,float *cz,float *xi,float *yi,float *zi);
void imu_to_world(float xi,float yi,float zi,float th_xy,float *detX,float *detY);
void quat2euler(float quat[4] ,float *th_xy);
void check_odom(float xo,float yo,float detX,float detY);

void open_bias_txt();
void close_bias_txt();
void bias_write(unsigned int imu_ms,float time_stamp );
#ifdef __cplusplus 
} 
#endif 
#endif