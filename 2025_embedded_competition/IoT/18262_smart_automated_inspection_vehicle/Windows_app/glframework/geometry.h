#pragma once

#include "core.h"

class Geometry {
public:
	Geometry();
	~Geometry();


	static Geometry* createBox_front(float size);
	static Geometry* createBox_top(float size);
	//static Geometry* createBox_rl(float size);
	static Geometry* createBox_new(float size_long,float size_wide,float size_high);

	static Geometry* createPlane(float width, float height);

	GLint getVao_0()const { return mVao; }
	GLint getVao_1()const { return mVao + 1; }
	GLint getVao_2()const { return mVao + 2; }
	uint32_t getIndicesCount()const { return mIndicesCount; }

private:
	GLuint mVao{ 0 };
	GLuint mPosVbo{ 0 };
	GLuint mColVbo{ 0 };
	GLuint mUvVbo{ 0 };
	GLuint mEbo{ 0 };

	uint32_t mIndicesCount{ 0 };//绘制的点数

};