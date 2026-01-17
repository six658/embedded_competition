#ifndef __BLUE_H
#define __BLUE_H

 extern unsigned char Temp;
 extern unsigned char Humi;
 //**************rgb
 extern char  Rgb_state;
 extern char Fan_state;   //open--31  close--32
 extern char Door_state;  //open--33   close--34
 extern char HuM_state;   //open--31    close--32
 extern char Person_state;//open--31    close--32
 extern osThreadId_t PWM_ID;
#endif 

