作品简介

水上机器人主要负责水面上的垃圾清洁，通过电机驱动模块驱动水下电机在水面上运动。通过超声波模块和红外对管监测垃圾。舵机夹爪对其进行抓取，进而达到清洁·水面的效果·。



void Hcsr04Init(void) //超声波初始化

float GetDistance(void) //超声破数值

void duoji\_1(void) //夹爪夹

void duoji\_2(void)//夹爪松

void qinajing(void)//电机前进

void houtui(void) //电机后退

void zuozhuan(void) //电机左转 

void youzhuan(void) //电机右转

void duqu(void)电机驱动避障函数

uint16\_t MQ2\_co2(void)MQ2烟雾传感器读取函数

static int blinky\_task(const char \*arg) //垃圾夹取函数



