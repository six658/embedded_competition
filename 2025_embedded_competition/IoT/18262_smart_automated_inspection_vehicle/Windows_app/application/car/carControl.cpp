# include "carControl.h"
#include <iostream>

MyCarControl::MyCarControl(){}

MyCarControl::~MyCarControl(){}

void MyCarControl::onKey(int key, int action, int mods) {

	bool pressed = action == GLFW_PRESS ? true : false;

	if (action == GLFW_REPEAT) {
		return;
	}
	//2 记录在keyMap
	mKeyMap[key] = pressed;

}

//每一帧更新前都调用
void MyCarControl::update() {
	/*if (mKeyMap[GLFW_KEY_I]) {
		mposition.x += moveSpeed;
	}
	if (mKeyMap[GLFW_KEY_K]) {
		mposition.x -= moveSpeed;
	}
	if (mKeyMap[GLFW_KEY_L]) {
		mposition.z += moveSpeed;
	}
	if (mKeyMap[GLFW_KEY_J]) {
		mposition.z -= moveSpeed;
	}*/
	if (carStartFlag == 1) {
		switch (dir) {
		case 1:
			mposition.x += moveSpeed / 10;
			break;
		case 2:
			mposition.z += moveSpeed / 10;
			break;
		case 3:
			mposition.x -= moveSpeed / 10;
			break;
		case 4:
			mposition.z -= moveSpeed / 10;
			break;
		default:
			std::cout << "wrong:dir" << std::endl;

		}
	}

}