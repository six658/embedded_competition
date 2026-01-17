


#ifndef __CAPTURE_H
#define __CAPTURE_H

#define WHEEL_LEFT_CA_PIN_NAME     (IOT_IO_NAME_GPIO_0)
#define WHEEL_LEFT_CA_PIN_FUNC     (IOT_IO_FUNC_GPIO_0_GPIO)
#define WHEEL_LEFT_CB_PIN_NAME     (IOT_IO_NAME_GPIO_13)
#define WHEEL_LEFT_CB_PIN_FUNC     (IOT_IO_FUNC_GPIO_13_GPIO)
#define WHEEL_RIGHT_CA_PIN_NAME    (IOT_IO_NAME_GPIO_7)
#define WHEEL_RIGHT_CA_PIN_FUNC    (IOT_IO_FUNC_GPIO_7_GPIO)
#define WHEEL_RIGHT_CB_PIN_NAME    (IOT_IO_NAME_GPIO_1)
#define WHEEL_RIGHT_CB_PIN_FUNC    (IOT_IO_FUNC_GPIO_1_GPIO)
#define COUNT_POSITVE       (1)
#define COUNT_NEGTITVE      (-1)

void init_wheel_codec(void);
void wheel_codec_svr(char *arg);
void INIT_GPIO_IN(IotIoName NAME, unsigned char FUNC);
int16_t get_wheel_cnt_right(void);
int16_t get_wheel_cnt_left(void);
void get_wheel_cnt(int16_t *left, int16_t *right);


#endif 