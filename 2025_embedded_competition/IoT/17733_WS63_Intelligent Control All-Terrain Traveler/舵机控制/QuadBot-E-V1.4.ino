
#include <Servo.h>
#include <EEPROM.h>
#include <IRrecv.h>
#include <IRutils.h>
#include "xinbot.h"
#include "webserver.h"
 /*IRemote Define Begin*/                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        
#ifdef ARDUINO_ESP32C3_DEV
const uint16_t kRecvPin = 10;  // 14 on a ESP32-C3 causes a boot loop.
#else  // ARDUINO_ESP32C3_DEV
const uint16_t kRecvPin = D3;
#endif  // ARDUINO_ESP328C3_DEV

IRrecv irrecv(kRecvPin);

decode_results results;

float irnum = 0;
/*IRemote Define End****************************++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++*/

#define  AVOIDDIS  30 //避障距离

float       distance = 0;
//const int   trig_echo=D3;                         //Trig_RX_SCL_I/O 接A5脚
//bool ultra;  

XinBot robot;
void setup()
{
	Serial.begin(9600);
  irrecv.enableIRIn();  // Start the receiver
	Serial.println("QuadBot-E Start!");
  delay(1000);
	webinit();
	robot.init();
	robot.Servo_PROGRAM_Zero();

	// 生成网页
	enableWebServer();
}

void loop()
{

  if (irrecv.decode(&results)) {
    serialPrintUint64(results.value, HEX);
    irnum = results.value;
    delay(150);
    // 接收下一个值
    irrecv.resume();
     if (irnum == 0xFF18E7) {//遥控器按上
      Serial.println("Forward");
      robot.forward();
    }
    if (irnum == 0xFF4AB5) {//遥控器按下
      Serial.println("Backward");
      robot.backward();
    }
    if (irnum == 0xFF10EF) {//遥控器按左
      Serial.println("Left shift");
      robot.leftshift();
    }
    if (irnum == 0xFF5AA5) {//遥控器按右
      Serial.println("Right shift");
      robot.rightshift();
    }
    if (irnum == 0xFF38C7) {//遥控器按ok
      Serial.println("复位");
      robot.zero();
    }
    if (irnum == 0xFFB04F) {//遥控器按#
      Serial.println("待机");
      robot.center();
    }
    if (irnum == 0xFF6897) {//遥控器按*
      Serial.println("睡眠");
      robot.sleep();
    }
    if (irnum == 0xFFA25D) {//遥控器按1
      Serial.println("左转");
      robot.turnleft();
    }
    if (irnum == 0xFF629D) {//遥控器按2
      Serial.println("右转");
      robot.turnright();
    }
    if (irnum == 0xFFE21D) {//遥控器按3
      Serial.println("躺下");
      robot.lie();
    }
    if (irnum == 0xFF22DD) {//遥控器按4
      Serial.println("打招呼");
      robot.hello();
    }
    if (irnum == 0xFF02FD) {//遥控器按5
      Serial.println("战斗");
      robot.fighting();
    }
    if (irnum == 0xFFC23D) {//遥控器按6
      Serial.println("俯卧撑");
      robot.pushup();
    }
    if (irnum == 0xFFE01F) {//遥控器按7
      Serial.println("舞步1");
      robot.dance1();
    }
    if (irnum == 0xFFA857) {//遥控器按8
      Serial.println("舞步2");
      robot.dance2();
    }
    if (irnum == 0xFF906F) {//遥控器按9
      Serial.println("舞步3");
      robot.dance3();
    }
    if (irnum == 0xFF9867) {//遥控器按0 避障模式
      Serial.println("避障");
      //robot.standby();
      Avoid();
    }
    Serial.println(irnum);
    irnum = 0;

  }
	// 构建网页
	handleClient();

	if (Servo_PROGRAM >= 1 ) 
	{
		switch (Servo_PROGRAM) 
		{
			case 1: // Standby 待机
        //Serial.println("Standby");
				robot.standby();
				break;

			case 2: // Forward 前进
        //Serial.println("Forward");
				robot.forward();
				break;

			case 3: // Backward 后退
				robot.backward();
				break;
			
			case 4: // Left shift 左移
				robot.leftshift();
				break;
			
			case 5: // Right shift 右移
				robot.rightshift();
				break;
			
			case 6: // Turn left 左转
				robot.turnleft();
				break;
			
			case 7: // Turn right 右转
				robot.turnright();
				break;
			
			case 8: // Lie 躺下
				robot.lie();
				break;
			
			case 9: // Say Hi 打招呼
				robot.hello();
				break;
			
			case 10: // Fighting 战斗
				robot.fighting();
				break;
			
			case 11: // Push up 俯卧撑
				robot.pushup();
				break;
			
			case 12: // Sleep 睡眠
				robot.sleep();
				break;
			
			case 13: // 舞步 1
				robot.dance1();
				break;
			
			case 14: // 舞步 2
				robot.dance2();
				break;
			
			case 15: // 舞步 3
				robot.dance3();
				break;

      case 21:
        Avoid();
        break;
			
			case 99: // 待机
				robot.center();
				break;
			
			case 100: // 归零
				robot.zero();
				break;
		}
		Servo_PROGRAM = 0;
	}

	if(GPIO_ID < 100)
	{
	  Serial.print("GPIO_ID="); Serial.println(GPIO_ID);
    Serial.print("ival="); Serial.println(ival);
		robot.Set_PWM_to_Servo(GPIO_ID, ival.toInt());
		GPIO_ID = 100;
		ival = "";
	}
}

bool Avoid(void)
{
  //uint32_t dis[3];
  //int i = 0;
  while (1)
  {
    // pinMode(trig_echo,OUTPUT);                       //设置Trig_RX_SCL_I/O为输出
  //digitalWrite(trig_echo,HIGH);
  //delayMicroseconds(10);
  //digitalWrite(trig_echo,LOW);                     //Trig_RX_SCL_I/O脚输出10US高电平脉冲触发信号     
  //pinMode(trig_echo,INPUT);                        //设置Trig_RX_SCL_I/O为输入，接收模块反馈的距离信号
  while (Serial.available() > 0) {  
        Serial.read(); // 读取并丢弃字节  
    }  
  // 发送触发字节0xA0到超声波传感器  
  Serial.write(0xA0);  
  
  // 等待一段时间让传感器发送数据（根据传感器文档中的说明）  
  delay(100); // 假设传感器需要10毫秒来发送数据  
  
  // 读取并处理从传感器返回的数据  
  if (Serial.available() > 0) {  
    // 读取距离数据（具体格式取决于你的传感器）  
    // 这里假设数据是两个字节，代表距离的厘米值（高字节和低字节）  
    byte highByte = Serial.read();  
    byte midByte = Serial.read();
    byte lowByte = Serial.read();  
  
    // 组合高低字节以获取完整的距离值（注意：这取决于你的传感器如何发送数据）  
    distance = ((highByte << 16) | (midByte << 8) | lowByte) /10000;  
  
    // 打印距离到串口监视器  
    //Serial.print("Distance: ");  
    //Serial.println(distance, DEC); // 使用十进制打印  
  }  
  if (distance<AVOIDDIS && distance>0) 
  {
    robot.center();
    delay(100);
    robot.turnleft();
  }
  else if(distance >= AVOIDDIS)
  {
    robot.forward();
  }

 handleClient();

  if (irrecv.decode(&results)) {
      serialPrintUint64(results.value, HEX);
      irnum = results.value;
      delay(150);
      // 接收下一个值
      irrecv.resume();
       if (irnum == 0xFF38C7) {//遥控器按ok
        break;
      }
  }
  
 if (Servo_PROGRAM == 22 ) 
  {
        break;  
  }
  
  }
  delay(1000);
}
