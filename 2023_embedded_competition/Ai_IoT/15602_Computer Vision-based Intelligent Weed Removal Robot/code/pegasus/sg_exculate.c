#include "auto_move_control.h"
#include "move_control.h"
#include "hi_task.h"
#include "math.h"
extern hi_float now_right_vel;
extern hi_float now_left_vel;
extern hi_s32 mozu_work_status;
extern hi_s32 move_mode;
extern hi_s32 move_mozu_mode;
extern hi_bool mozu_working_lock;

hi_float distance2linearvel(hi_float distance){
    if ((distance - MIN_DISTANCE)>100){
        return 25.0;
    }
    else{
        return (distance - MIN_DISTANCE) / 4;
    }
}

hi_float distance2linearvel_lawn(hi_float distance){
    if ((distance - STOP_Y_DISTANCE)>60){
        return 20.0;
    }
    else{
        return (distance - STOP_Y_DISTANCE) / 3;
    }
}

hi_float angle2anglevel(hi_float angle){
    if (angle / 2 > 0.2){
        return 0.2;
    }else if (angle / 2 < -0.2){
        return -0.2;
    }
    else{
        return angle / 2;
    }
}

hi_float ydist2xdist(hi_float ydist){
    return Y_DIST_2_WIDTH_K * ydist + Y_DIST_2_WIDTH_B;
}

hi_u8 mozu_step_transform(hi_float mozu_step){
    hi_s32 step = (hi_s32)(mozu_step / 3);
    if(step==7){
        return 0x07;
    }else if(step > 7){
        return 0x07;
    }
    else if(step==6){
        return 0x06;
    }else if(step==5){
        return 0x05;
    }else if(step==4){
        return 0x04;
    }else if(step==3){
        return 0x03;
    }else if(step==2){
        return 0x02;
    }else if(step==1){
        return 0x01;
    }else if(step==0){
        return 0x01;
    }else{
        return 0x01;
    } 
}

hi_double my_cos(hi_double x){
    hi_s32 n = 0;
    hi_s32 flag = 1;
    hi_double ans = 0;
    hi_double tmp_x = 1;
    hi_double tmp_a = 1;
    for (n=0;n<20;n+=2){
        ans += flag * 1.0 / tmp_a * tmp_x;
        flag *= -1;
        tmp_a = tmp_a * (n+1) * (n+2);
        tmp_x = tmp_x * x * x;
    }
    return ans;
}

hi_double my_sin(hi_double x){
    hi_s32 n = 0;
    hi_s32 flag = 1;
    hi_double ans = 0;
    hi_double tmp_x = x;
    hi_double tmp_a = 1;
    for (n=1;n<21;n+=2){
        ans += flag * 1.0 / tmp_a * tmp_x;
        flag *= -1;
        tmp_a = tmp_a * (n+1) * (n+2);
        tmp_x = tmp_x * x * x;
    }
    return ans;
}

hi_double my_tan(hi_double x){
    return my_sin(x) / my_cos(x);
}

hi_double calc_lawn_distance(hi_s32 y_pixel){
    hi_double b = sqrt(pow(SENSOR_HEIGHT,2)+pow(Y_MIN_DISTANCE,2));
    hi_double a = 2 * (SENSOR_ANGLE - atan(Y_MIN_DISTANCE / SENSOR_HEIGHT) *180/3.1415926); //角度制
    hi_double l = 2 * b * my_sin((a / 2)*3.1415926/180);
    hi_double y = l * y_pixel / Y_PIXELS;
    hi_double c = sqrt(pow(y,2)+pow(b,2)-2*b*y*my_sin((a/2) *3.1415926/180));
    hi_double a1 = acos((b-y*my_sin((a/2) *3.1415926/180)) / c) *180/3.1415926;
    hi_double ans;
    ans = SENSOR_HEIGHT * my_tan((SENSOR_ANGLE - a / 2 + a1) *3.1415926/180);
    return ans;
}

hi_void auto_move_lawn_control(hi_s32 x,hi_s32 y){
    if (move_mode == MOVE_AUTOMODE && move_mozu_mode == MOVE_MOZU_AUTOMODE){
        hi_float distance,angle;
        distance = calc_lawn_distance(y);
        angle = -atan(((hi_float)x - X_PIXELS/2) * ydist2xdist(distance) / X_PIXELS / distance)*180/3.1415926; //摄像头倒立所以加个负号
        printf("%f %.2f\n",distance,angle);
        if (distance <= STOP_Y_DISTANCE){
            vel_transfrom((float)0,(float)0);
            if (now_left_vel <= 0.001 && now_right_vel <= 0.001 && mozu_working_lock == HI_FALSE){
                mozu_working_lock = HI_TRUE;
                hi_float x_mozu_step = -(((hi_float)x - X_PIXELS/2) * ydist2xdist(distance) / X_PIXELS);
                hi_float y_mozu_step = (STOP_Y_DISTANCE - 35) - distance;
                send_lawn_location(mozu_step_transform(y_mozu_step),mozu_step_transform(x_mozu_step),0x08);
                int wait_count = 0;
                while(mozu_work_status != MOZU_STOP){
                    hi_sleep(200);
                    wait_count += 1;
                    if (wait_count>50){
                        mozu_work_status = MOZU_STOP;
                        mozu_working_lock = HI_FALSE;
                        return;
                    }
                }
                
                while(mozu_work_status != MOZU_STOP){
                    hi_sleep(200);
                    wait_count += 1;
                    if (wait_count>50){
                        mozu_work_status = MOZU_STOP;
                        mozu_working_lock = HI_FALSE;
                        return;
                    }
                }
                hi_sleep(2000);
                mozu_working_lock = HI_FALSE;
            }
        }else{
            vel_transfrom(distance2linearvel_lawn(distance),angle2anglevel(angle));
        }
    }
}

hi_float pixel2distance(hi_s32 pixel){
    return (hi_float)(11350*pow(pixel,-0.96));
}
hi_void auto_move_qr_control(hi_s32 x,hi_s32 l){
    if (move_mode == MOVE_AUTOMODE){
        hi_float distance,angle;
        distance = pixel2distance(l);
        angle = atan(((hi_float)x - X_PIXELS/2) * ydist2xdist(distance) / distance / X_PIXELS)*180/3.1415926; 
        printf("distance: %.2f angle: %.2f\n",distance,angle);
        if (distance<MIN_DISTANCE){
            vel_transfrom((float)0,(float)0);
        }else{
            vel_transfrom(distance2linearvel(distance),angle2anglevel(angle));
        }
    }
}