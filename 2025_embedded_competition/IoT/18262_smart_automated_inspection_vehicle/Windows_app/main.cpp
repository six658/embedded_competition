#include <iostream>
#include <string>
#include <stdio.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "mytcp/mytcp.h"
#include <Windows.h>
#include <windowsx.h>
#include <cstdlib>

#pragma comment(lib, "ws2_32.lib")  // 链接Winsock库

#define SERVER_IP "192.168.43.1"
#define SERVER_PORT 8080
#define BUFFER_SIZE 1000

#include "glframework/core.h"
#include "glframework/shader.h"
#include <string>
#include <assert.h>//断言
#include "wrapper/checkError.h"
#include "application/Application.h"
#include "glframework/texture.h"

#include <thread>
#include <chrono>

//引入相机+控制器
#include "application/camera/perspectiveCamera.h"
#include "application/camera/orthographicCamera.h"   v
#include "application/camera/trackBallCameraControl.h"
#include "application/camera/GameCameraControl.h"
//引入小车和墙
#include "application/car/car.h"
#include "application/car/carControl.h"
#include "glframework/geometry.h"
//引入大厅
#include "application/myhall/myhall.h"
#include "application/newhall/newhall.h"

//newhall常量引入
#define BUTTON_START_ID 1001
#define SQUARE_SIZE 300
#define BUTTON_SIZE 80
#define BUTTON_GAP 20
#define SQUARE_START_X 100
#define SQUARE_START_Y 100

bool flag_go = true;  // 添加标志位避免重复发送//////////////////////
bool flag_stop = true;
bool flag_dir = true;
bool barr_flag = false;

float car_now_x = 1.0f;
float car_now_z = 1.0f;

float the_position[100] = { -0.5f, -0.5f, 0.0f };
int the_n = 0;

float now_distance = 1.0f;

// 获取屏幕尺寸
int screenWidth = GetSystemMetrics(SM_CXSCREEN);
int screenHeight = GetSystemMetrics(SM_CYSCREEN);

//来自小车的光温结构体
extern struct Lig_Tem_End my_end;
extern int button_state[10];

//初始化墙
MyHall* myhall = nullptr;
//NewHall* newhall = nullptr;

Shader* shader = nullptr;
Texture* texture = nullptr;

//建造墙
Geometry* geometry_newbox1 = nullptr;
Geometry* geometry_newbox2 = nullptr;
Geometry* geometry_newbox3 = nullptr;
Geometry* geometry_barr = nullptr;
Geometry* geometry_plane = nullptr;
//创建小车
MyCar* geometry_car = nullptr;
MyCarControl* carcontrol = nullptr;

glm::mat4 transform(1.0f);
glm::mat4 transform_move_wall(1.0f);
glm::mat4 transform_move_car(1.0f);

glm::mat4 transformpecture1(1.0f);
glm::mat4 transformpecture2(1.0f);

Texture* texturep1 = { nullptr };
Texture* texturep2 = { nullptr };
Texture* texturep3 = { nullptr };
Texture* texturep4 = { nullptr };

PerspectiveCamera* camera = nullptr;
GameCameraControl* cameraControl = nullptr;

WINDOWPLACEMENT g_wpPrev = { sizeof(g_wpPrev) };
HWND g_Button = NULL; // 第一个按钮句柄
HWND g_Button2 = NULL; // 第二个按钮句柄
HWND g_Button3 = NULL; // 第三个按钮句柄

LRESULT CALLBACK ButtonWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void in_opengl();
void in_myhall();
void in_newhall();

// 更新按钮位置的函数
void UpdateButtonPosition(HWND hwnd) {
	if (!g_Button || !g_Button2 || !g_Button3) return;

	RECT rect;
	GetClientRect(hwnd, &rect);

	// 计算按钮位置使其居中对齐
	const int buttonWidth = 300;  // 设置按钮宽度
	const int buttonHeight = 80;  // 设置按钮高度
	const int buttonSpacing = 20; // 按钮之间的间距

	// 第一个按钮位置
	const int button1X = (rect.right - buttonWidth) / 2;
	const int button1Y = rect.bottom / 4;

	// 第二个按钮位置，在第一个按钮下方
	const int button2X = button1X;
	const int button2Y = button1Y + buttonHeight + buttonSpacing;

	// 第三个按钮位置，在第二个按钮下方
	const int button3X = button1X;
	const int button3Y = button2Y + buttonHeight + buttonSpacing;

	// 移动按钮到新位置
	SetWindowPos(g_Button, NULL, button1X, button1Y, buttonWidth, buttonHeight,
		SWP_NOZORDER);
	SetWindowPos(g_Button2, NULL, button2X, button2Y, buttonWidth, buttonHeight,
		SWP_NOZORDER);
	SetWindowPos(g_Button3, NULL, button3X, button3Y, buttonWidth, buttonHeight,
		SWP_NOZORDER);
}

// 创建按钮窗口并运行窗口循环
void createAndRunButtonWindow() {
	const char CLASS_NAME[] = "ButtonWindowClass";

	WNDCLASS wc = { };
	wc.lpfnWndProc = ButtonWindowProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpszClassName = CLASS_NAME;
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.style = CS_HREDRAW | CS_VREDRAW;

	RegisterClass(&wc);

	HWND hwnd = CreateWindowEx(
		0,
		CLASS_NAME,
		"Control Window",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, screenWidth, screenHeight,
		NULL,
		NULL,
		GetModuleHandle(NULL),
		NULL
	);

	if (hwnd == NULL) {
		return;
	}

	// 创建第一个按钮 (OpenGL)
	g_Button = CreateWindow(
		"BUTTON",
		"Start OpenGL Rendering",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
		0, 0, 300, 80,  // 初始位置和大小
		hwnd,
		(HMENU)1,
		(HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
		NULL
	);

	g_Button2 = CreateWindow(
		"BUTTON",
		"Show Hall",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
		0, 0, 300, 80,  // 初始位置和大小
		hwnd,
		(HMENU)2,
		(HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
		NULL
	);

	g_Button3 = CreateWindow(
		"BUTTON",
		"Show Zone",
		WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
		0, 0, 300, 80,  // 初始位置和大小
		hwnd,
		(HMENU)3,
		(HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
		NULL
	);

	if (!g_Button || !g_Button2 || !g_Button3) {
		return;
	}

	ShowWindow(hwnd, SW_MAXIMIZE);
	// 初始化按钮位置

	UpdateButtonPosition(hwnd);

	MSG msg = { };
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

LRESULT CALLBACK ButtonWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_SIZE:
		UpdateButtonPosition(hwnd);
		break;

	case WM_ERASEBKGND: {
		HDC hdc = (HDC)wParam;
		RECT rect;
		GetClientRect(hwnd, &rect);
		FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));
		return TRUE;
	}

	case WM_COMMAND:
		if (LOWORD(wParam) == 1) { // OpenGL按钮点击
			//GetWindowPlacement(hwnd, &g_wpPrev);
			//ShowWindow(hwnd, SW_HIDE);

			std::thread ti(in_opengl);
			ti.detach();

			//SetWindowPlacement(hwnd, &g_wpPrev);
			//ShowWindow(hwnd, SW_SHOW);
		}
		else if (LOWORD(wParam) == 2) { // Show Hall按钮点击

			std::thread ti(in_myhall);
			ti.detach();
		}
		else if (LOWORD(wParam) == 3) { // Hello World按钮点击

			std::thread t1(in_newhall);
			t1.detach(); 
		}
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;

	default:
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
	return 0;
}


void OnResize(int width, int height) {
	GL_CALL(glViewport(0, 0, width, height));
	//std::cout << "OnResize" << std::endl;
}

void OnKey(int key, int action, int mods) {
	//cameraControl->onKey(key, action, mods);
	//carcontrol->onKey(key, action, mods);

	if (key == 'P' && action == 1) {  // action == 1 表示按键按下
		// 设置小车启动标志
		carcontrol->carStartFlag = 1;
		flag_go = false;
	}
	if (key == 'O' && action == 1) {  
		carcontrol->carStartFlag = 0;
		flag_stop = false;
	}
	if (key == 'I' && action == 1) {
		carcontrol->carStartFlag = 42;
		carcontrol->dir = 1;
		flag_dir = false;
	}
	if (key == 'L' && action == 1) {
		carcontrol->carStartFlag = 42;
		carcontrol->dir = 2;
		flag_dir = false;
	}
	if (key == 'K' && action == 1) {
		carcontrol->carStartFlag = 42;
		carcontrol->dir = 3;
		flag_dir = false;
	}
	if (key == 'J' && action == 1) {
		carcontrol->carStartFlag = 42;
		carcontrol->dir = 4;
		flag_dir = false;
	}

}

//鼠标按下/抬起
void OnMouse(int button, int action, int mods) {
	double x, y;
	app->getCursorPosition(&x, &y);
	//cameraControl->onMouse(button, action, x, y);
}

//鼠标移动
void OnCursor(double xpos, double ypos) {
	//cameraControl->onCursor(xpos, ypos);
}

//鼠标滚轮
void OnScroll(double offset) {
	//cameraControl->onScroll(offset);
}

void prepareVAO() {

	/*geometry_front = Geometry::createBox_front(4.0f);
	geometry_top = Geometry::createBox_top(4.0f);*/
	geometry_newbox1 = Geometry::createBox_new(20.0f, 6.0f, 0.2f);
	geometry_newbox2 = Geometry::createBox_new(15.0f, 6.0f, 0.2f);
	geometry_newbox3 = Geometry::createBox_new(0.2f, 6.0f, 15.0f);
	geometry_barr = Geometry::createBox_new(1.0f, 4.0f, 1.0f);
	geometry_car = MyCar::car(3.0f, 3.0f, 3.0f);
	geometry_plane = Geometry::createPlane(20.0f, 15.0f);
}

void prepareShader_0() {
	shader = new Shader("assets/shaders/vertex.glsl", "assets/shaders/fragment.glsl");
}

void prepareShader_1() {
	shader = new Shader("application/myhall/shaders/vertex.glsl", "application/myhall/shaders/fragment.glsl");
}

void prepareTexture() {
	texturep1 = new Texture("assets/textures/0.jpg", 0);
	texturep2 = new Texture("assets/textures/red.png", 0);
	texturep3 = new Texture("assets/textures/white.png", 0);
	texturep4 = new Texture("assets/textures/gray.png", 0);
}

void prepareCamera() {
	float size = 6.0f;
	//camera = new OrthographicCamera(-size, size, size, -size, size, -size);
	camera = new PerspectiveCamera(
		60.0f,
		(float)app->getWidth() / (float)app->getHeight(),
		0.1f,
		1000.0f
	);

	cameraControl = new GameCameraControl();
	cameraControl->setCamera(camera);
	cameraControl->setSensitivity(0.04f);
}

void prepareCar() {
	carcontrol = new MyCarControl();
}

void prepareHall() {
	myhall = new MyHall();
}

void prepareState() {
	glEnable(GL_DEPTH_TEST);//开启深度检测
	glDepthFunc(GL_LESS);//设置深度检测方式（近挡远）
}

bool is_barr(float x, float z, int dir) {
	if (x >= 4.0f && x <= 12.0f) {
		return true;
	}
	else if(x >= 1.0f && x < 4.0f){
		if (dir == 1){
			return true;
		}
	}
	else if( x > 12.0f && x <= 15.0f){
		if (dir == 3) {
			return true;
		}
	}
	return false;
}

void render() {
	GL_CALL(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

	//绑定当前的program
	shader->begin();
	shader->setInt("sampler", 0);//1:绑在哪个位置的图片

	shader->setMatrix4x4("transform", transform);
	shader->setMatrix4x4("viewMatrix", camera->getViewMatrix());
	shader->setMatrix4x4("projectionMatrix", camera->getProjectionMatrix());

	//绑定当前的vao
	texturep3->bind();
	GL_CALL(glBindVertexArray(geometry_newbox1->getVao_0()));
	//发出绘制指令
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(geometry_newbox3->getVao_0()));
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox3->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	GL_CALL(glBindVertexArray(geometry_newbox1->getVao_0()));
	transform_move_wall = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 15.0f));
	shader->setMatrix4x4("transform", transform_move_wall);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	GL_CALL(glBindVertexArray(geometry_newbox2->getVao_0()))
	transform_move_wall = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f));
	shader->setMatrix4x4("transform", transform_move_wall);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	GL_CALL(glBindVertexArray(geometry_newbox2->getVao_0()))
	transform_move_wall = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 0.0f, 10.0f));
	shader->setMatrix4x4("transform", transform_move_wall);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	GL_CALL(glBindVertexArray(geometry_newbox3->getVao_0()));
	transform_move_wall = glm::translate(glm::mat4(1.0f), glm::vec3(20.0f, 0.0f, 0.0f));
	shader->setMatrix4x4("transform", transform_move_wall);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	if (barr_flag) {
		bool is_wall = is_barr(carcontrol->mposition.x, carcontrol->mposition.z, carcontrol->dir);
		if(is_wall){
			texturep2->bind();
			glm::vec3 the_pos = glm::vec3(1.0f, 1.0f, 1.0f);
			switch (carcontrol->dir) {
			case 1:
				the_pos = glm::vec3(4.0f, 0.0f, 1.0f);
				break;
			case 2:
				the_pos = glm::vec3(1.0f, 0.0f, 4.0f);
				break;
			case 3:
				the_pos = glm::vec3(-2.0f, 0.0f, 1.0f);
				break;
			case 4:
				the_pos = glm::vec3(1.0f, 0.0f, -2.0f);
				break;
			}

			the_pos += carcontrol->mposition;
			GL_CALL(glBindVertexArray(geometry_barr->getVao_0()));
			transform_move_wall = glm::translate(glm::mat4(1.0f), the_pos);
			shader->setMatrix4x4("transform", transform_move_wall);
			GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
			GL_CALL(glBindVertexArray(0));
		}
	}
	//小车
	texturep1->bind();
	GL_CALL(glBindVertexArray(geometry_car->getVao_0()));
	transform_move_car = glm::translate(glm::mat4(1.0f), carcontrol->mposition);
	shader->setMatrix4x4("transform", transform_move_car);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_newbox1->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	//地板
	texturep4->bind();
	GL_CALL(glBindVertexArray(geometry_plane->getVao_0()));
	shader->setMatrix4x4("transform", transform);
	GL_CALL(glDrawElements(GL_TRIANGLES, geometry_plane->getIndicesCount(), GL_UNSIGNED_INT, 0));
	GL_CALL(glBindVertexArray(0));

	shader->end();
}

void in_opengl() {

	app->init(1000, 700);
	//设置opengl视口以及清理颜色
	GL_CALL(glViewport(0, 0, 1000, 700));
	GL_CALL(glClearColor(0.2f, 0.3f, 0.3f, 1.0f));

	prepareShader_0();
	prepareVAO();
	prepareTexture();
	prepareCamera();
	prepareState();
	prepareCar();

	while (app->update()) {
		cameraControl->update();
		carcontrol->update();
		render();
	}

	app->destroy();
}

void in_myhall() {

	app->init(800, 600);
	//设置opengl视口以及清理颜色
	GL_CALL(glViewport(0, 0, 800, 600));
	GL_CALL(glClearColor(1.0f, 1.0f, 1.0f, 1.0f));

	prepareShader_1();
	prepareHall();
	myhall->DrawFrame();

	while (app->update()) {

		myhall->hall_render(shader);;

	}

	app->destroy();

}

void in_newhall() {
	const char CLASS_NAME[] = "Sample Window Class";

	// 创建主窗口
	HWND hwnd = CreateMainWindow(GetModuleHandle(NULL), CLASS_NAME, "AAA");

	if (hwnd == NULL) {
		return;
	}

	// 创建按钮
	CreateButtons(hwnd, GetModuleHandle(NULL));

	ShowWindow(hwnd, SW_SHOW);
	UpdateWindow(hwnd);

	// 消息循环
	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

void in_mytcp() {
	// 初始化TCP客户端
	if (initTcpClient() != 0) {
		printf("TCP client initialization failed\n");
		return;
	}

	// 连接服务器
	SOCKET clientSocket = connectToServer(SERVER_IP, SERVER_PORT);
	if (clientSocket == INVALID_SOCKET) {
		printf("Failed to connect to server\n");
		return;
	}

	// 接收数据
	char recvBuf[BUFFER_SIZE] = { 0 };
	int recvLen = receiveData(clientSocket, recvBuf, BUFFER_SIZE);
	if (recvLen > 0) {
		printf("Received: %s\n", recvBuf);
		strncpy(my_end.tem_log[0], recvBuf, sizeof(my_end.tem_log[0]) - 1);
	}

	// 发送初始数据
	const char sendBuf[] = "hello";
	int sendLen = sendData(clientSocket, sendBuf, sizeof(sendBuf));
	if (sendLen > 0) {
		printf("Data sent successfully\n");
	}

	// 只关闭这个初始连接，不清理Winsock
	cleanupTcp(clientSocket);
}


glm::vec3 my_barr_pos = glm::vec3(1.0f, 1.0f, 1.0f);
void my_barr(int a) {
	switch (a) {
	case 1:
		my_barr_pos = glm::vec3(4.0f, 0.0f, 1.0f);
		break;
	case 2:
		my_barr_pos = glm::vec3(1.0f, 0.0f, 4.0f);
		break;
	case 3:
		my_barr_pos = glm::vec3(-2.0f, 0.0f, 1.0f);
		break;
	case 4:
		my_barr_pos = glm::vec3(1.0f, 0.0f, -2.0f);
		break;
	}
	my_barr_pos += carcontrol->mposition;
}

int main() {
	std::cout << "begin" << std::endl;

	for (int i = 1; i < 10; i++) {
		sprintf(my_end.tem_log[my_end.num[i]], "%d unknow",i);
	}
	sprintf(my_end.tem_log[my_end.num[7]], "start point");
	int n = 2;

	// 初始化Winsock
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
		std::cout << "WSAStartup failed" << std::endl;
		return -1;
	}

	if (initTcpClient() != 0) {
		printf("TCP client initialization failed\n");
	}

	/*std::cout << tem_light.tem_log << std::endl;
	strncpy(tem_light0.tem_log, tem_light.tem_log, sizeof(tem_light0.tem_log) - 1);*/

	prepareCar();

	app->setResizeCallback(OnResize);
	app->setKeyBoardCallback(OnKey);
	app->setMouseCallback(OnMouse);
	app->setCursorCallback(OnCursor);
	app->setScrollCallback(OnScroll);

	// 创建按钮窗口线程并detach
	std::thread t0(createAndRunButtonWindow);
	t0.detach();

	// 创建TCP连接
	SOCKET clientSocket0 = connectToServer(SERVER_IP, SERVER_PORT);
	if (clientSocket0 == INVALID_SOCKET) {
		std::cout << "Failed to create TCP connection" << std::endl;
		WSACleanup();
		return -1;
	}

	DWORD timeout = 10; // 1秒超时
	if (setsockopt(clientSocket0, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout)) < 0) {
		printf("Failed to set receive timeout\n");
	}

	char recvBuf[BUFFER_SIZE];
	//bool startSignalSent = false;
	while (true) {

		//printf("%d", carcontrol->carStartFlag);
		if (carcontrol->carStartFlag == 1 && !flag_go) {
			printf("Sending start signal to car...\n");
			const char sendBuf[] = "1";
			if (sendData(clientSocket0, sendBuf, sizeof(sendBuf)) > 0) {
				printf("Start signal sent successfully\n");
				flag_go = true;  
			}
			else {
				printf("Failed to send start signal\n");
			}
		}
		if (carcontrol->carStartFlag == 0 && !flag_stop) {
			printf("Sending stop signal to car...\n");
			const char sendBuf[] = "0";
			if (sendData(clientSocket0, sendBuf, sizeof(sendBuf)) > 0) {
				printf("Stop signal sent successfully\n");
				flag_stop = true; 
			}
			else {
				printf("Failed to send Stop signal\n");
			}
		}

		if (!flag_dir) {
			printf("Sending stop signal to car...\n");
			const char* sendBuf = nullptr; 
			switch (carcontrol->dir) {
			case 1:
				sendBuf = "i";
				break;
			case 2:
				sendBuf = "l";
				break;
			case 3:
				sendBuf = "k";
				break;
			case 4:
				sendBuf = "j";
				break;
			default:
				printf("wrong:dir\n");
				break;
			}

			if (sendBuf && sendData(clientSocket0, sendBuf, strlen(sendBuf) + 1) > 0) {
				printf("Stop signal sent successfully\n");
				flag_dir = true;
			}
			else {
				printf("Failed to send Stop signal\n");
			}
		}

		float ch_x = abs(carcontrol->mposition.x - car_now_x);
		float ch_z = abs(carcontrol->mposition.z - car_now_z);

		if (ch_x >= 6.0f || ch_z >= 4.0f) {
			printf("Sending stop signal to car...\n");
			const char sendBuf[] = "a";
			if (sendData(clientSocket0, sendBuf, sizeof(sendBuf)) > 0) {
				printf("sensor signal sent successfully\n");
			}
			else {
				printf("Failed to send start signal\n");
			}
			if (ch_x >= 3.0f){
				car_now_x = carcontrol->mposition.x;
			}
			else if (ch_z >= 3.0f) {
				car_now_z = carcontrol->mposition.z;
			}
		}
		//printf("send_end\n");

		memset(recvBuf, 0, sizeof(recvBuf));
		//printf("Waiting for server response...\n");
		int recvLen = receiveData(clientSocket0, recvBuf, BUFFER_SIZE);

		if (recvLen > 0) { // 成功接收到数据
			recvBuf[recvLen] = '\0';
			printf("Received data: %s (length: %d)\n", recvBuf, recvLen);
			if (recvBuf[0] == 'T') {
				strncpy(my_end.tem_log[n], recvBuf, sizeof(my_end.tem_log[n]) - 1);
				button_state[n] = 1;
				n++;
				//printf("new date: %s", tem_light0.tem_log);
			}

			if (recvBuf[0] == 'd') {
				int now_dir = 42;
				sscanf(recvBuf, "dis:%d,%d", now_dir, the_n);
				int nn = the_n;

				if (now_dir == 1) {
					the_position[3 * nn] = the_position[3 * nn - 3];
					the_position[3 * nn + 1] = the_position[3 * nn - 2] + now_distance;
					the_position[3 * nn + 2] = 0.0f;
				}
				if (now_dir == 2) {
					the_position[3 * nn] = the_position[3 * nn - 3] + now_distance;
					the_position[3 * nn + 1] = the_position[3 * nn - 2];
					the_position[3 * nn + 2] = 0.0f;
				}
				if (now_dir == 3) {
					the_position[3 * nn] = the_position[3 * nn - 3];
					the_position[3 * nn + 1] = the_position[3 * nn - 2] - now_distance;
					the_position[3 * nn + 2] = 0.0f;
				}
				if (now_dir == 4) {
					the_position[3 * nn] = the_position[3 * nn - 3] - now_distance;
					the_position[3 * nn + 1] = the_position[3 * nn - 2];
					the_position[3 * nn + 2] = 0.0f;
				}
			}
			bool is_wall = is_barr(carcontrol->mposition.x, carcontrol->mposition.z, carcontrol->dir);

			if (recvLen == 1 && recvBuf[0] == '0' && is_wall) {
				printf("Received stop signal from server\n");
				carcontrol->carStartFlag = 0;
				flag_stop = false;
				barr_flag = true;
				char barrbuf[100];
				my_barr(carcontrol->dir);
				float xxx = my_barr_pos.x;
				float yyy = my_barr_pos.z;
				snprintf(barrbuf, sizeof(barrbuf), "unknown barrier: zone:%d, position:x=%f,y=%f", my_end.num[n-1], xxx, yyy);
				strcat(my_end.tem_log[n-1], "\n");
				strcat(my_end.tem_log[n-1], barrbuf);
			}
			
			// 这里可以添加其他服务器指令的处理
			if (recvLen == 1 && recvBuf[0] == 's') {
				printf("Received human signal from server\n");
				char humbuf[100];
				float xxx = carcontrol->mposition.x;
				float yyy = carcontrol->mposition.z;
				snprintf(humbuf, sizeof(humbuf), "found human: zone:%d, position:x=%f,y=%f", my_end.num[n - 1], xxx, yyy);
				strcat(my_end.tem_log[n - 1], "\n");
				strcat(my_end.tem_log[n - 1], humbuf);
				button_state[n - 1] = 2;
			}
		}
		else if (recvLen == 0) { // 连接关闭
			printf("Connection closed by server\n");
			break; // 退出循环
		}
		else { // 发生错误或超时
			int error = WSAGetLastError();
			if (error == WSAETIMEDOUT) {
				//printf("Receive timeout, continuing...\n");
				continue;
			}
			else {
				printf("Error receiving data: %d\n", error);
				break; // 发生其他错误，退出循环
			}
		}
		//printf("find\n");

		Sleep(10);

	}
	// 清理连接和Winsock
	cleanupTcp(clientSocket0);


	WSACleanup();
 
	std::cout << "end" << std::endl;
	return 0;
}