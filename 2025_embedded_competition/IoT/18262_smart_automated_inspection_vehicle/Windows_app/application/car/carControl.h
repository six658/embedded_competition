#pragma once

#include "../../glframework/core.h"
#include "car.h"
#include <map>

class MyCarControl {
public:
	MyCarControl ();
	~MyCarControl ();

	void onKey(int key, int action, int mods);

	void update();

public:

	std::map<int, bool> mKeyMap;
	MyCar* myCar = nullptr;

	glm::vec3 mposition = glm::vec3(1.0f, 1.0f, 1.5f); // 小车的位置
	float moveSpeed = 0.007f;     // 小车的运动速度
	int carStartFlag = 42;        // 小车启动标志，0表示未启动，1表示启动
	int dir = 1;
};
