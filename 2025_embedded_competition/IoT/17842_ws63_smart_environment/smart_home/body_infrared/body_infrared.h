#ifndef  __body_infrared_h__
#define  __body_infrared_h__ 

enum LED_COLOR{LED_COLOR_RED, LED_COLOR_BLUE, LED_COLOR_GREEN};
enum LED_STATE{LED_OFF, LED_ON};
enum BODY_INFRARED_STATE{HAVE_BODY, NO_BODY};

void led_init(void);
void led_ctrl(int led_color, int led_state);
void body_infrared_init(void);
int body_infrared_get_value(void);
#endif 
