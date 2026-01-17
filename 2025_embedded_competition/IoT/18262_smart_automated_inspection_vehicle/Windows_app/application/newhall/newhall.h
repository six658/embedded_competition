#pragma once
#include <windows.h>
#include <string>
#include <thread>

// 常量定义
#define BUTTON_START_ID 1001
#define SQUARE_SIZE 300
#define BUTTON_SIZE 80
#define BUTTON_GAP 20
#define SQUARE_START_X 100
#define SQUARE_START_Y 100

// 全局变量声明
extern HWND buttons[9];

// 函数声明
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
HWND CreateMainWindow(HINSTANCE hInstance, const char* className, const char* windowTitle);
void CreateButtons(HWND hwnd, HINSTANCE hInstance);

struct Lig_Tem_End
{
	char tem_log[10][255] = { 0 };
	int num[10] = { 42,3,4,9,2,5,8,1,6,7 };
};

extern Lig_Tem_End my_end;