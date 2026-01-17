#pragma once

#include <iostream>
#include <Windows.h>
#include <windowsx.h>
#include"../../glframework/core.h"
#include "../../glframework/shader.h"
#include"../Application.h"
#include "../../wrapper/checkError.h"

extern float the_position[100];  // 声明数组
extern int the_n;

class MyHall {
public:
	MyHall();
	~MyHall();

	// 绘制方框
	static MyHall* DrawFrame();

	void hall_render(Shader* shader);

	GLint getVao_0()const { return mVao; }
	uint32_t getIndicesCount()const { return mIndicesCount; }

public:
	GLuint mVao{ 0 };
	GLuint mPosVbo{ 0 };
	GLuint mColVbo{ 0 };
	GLuint mUvVbo{ 0 };
	GLuint mEbo{ 0 };


	GLuint mLineVao{ 0 };
	GLuint mLineVbo{ 0 };

	uint32_t mIndicesCount{ 0 };//绘制的点数

	// 方框属性
	float frameWidth;
	float frameHeight;

	// 按钮属性
	//struct {
	//	float x, y;        // 按钮位置
	//	float width;       // 按钮宽度
	//	float height;      // 按钮高度
	//	bool isHovered;    // 鼠标是否悬停
	//	bool isPressed;    // 按钮是否被按下
	//} button;

};