#pragma once

#include"../../glframework/core.h"

class MyCar {
public:
	MyCar();
	~MyCar();

	static MyCar* car(float size_long, float size_wide, float size_high);

	GLint getVao_0()const { return mVao; }
	uint32_t getIndicesCount()const { return mIndicesCount; }

public:
	GLuint mVao{ 0 };
	GLuint mPosVbo{ 0 };
	GLuint mColVbo{ 0 };
	GLuint mUvVbo{ 0 };
	GLuint mEbo{ 0 };

	uint32_t mIndicesCount{ 0 };//绘制的点数

	static glm::vec3 mposition; // 小车的位置（静态成员变量）

};