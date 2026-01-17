#include "myhall.h"

MyHall::MyHall() {

}
MyHall::~MyHall() {
	if (mVao != 0) {
		glDeleteVertexArrays(1, &mVao);
	}
	if (mPosVbo != 0) {
		glDeleteBuffers(1, &mPosVbo);
	}
	if (mColVbo != 0) {
		glDeleteBuffers(1, &mColVbo);
	}
	if (mUvVbo != 0) {
		glDeleteBuffers(1, &mUvVbo);
	}
	if (mEbo != 0) {
		glDeleteBuffers(1, &mEbo);
	}
}

MyHall* MyHall::DrawFrame() {
	MyHall* myhall = new MyHall();

	float* positions;
	for (int i = 0; i < 3 * the_n + 3; i++) {
		positions[i] = the_position[i];
	}

	float *colors;
	for (int i = 0; i < 3 * the_n + 3; i++) {
		positions[i] = 1.0f;
	}

	unsigned int *indices;
	for (int i = 0; i < the_n; i++) {
		indices[i] = i;
	}

	glGenVertexArrays(1, &myhall->mVao);
	glBindVertexArray(myhall->mVao);

	glGenBuffers(1, &myhall->mPosVbo);
	glBindBuffer(GL_ARRAY_BUFFER, myhall->mPosVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(positions), positions, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

	glGenBuffers(1, &myhall->mColVbo);
	glBindBuffer(GL_ARRAY_BUFFER, myhall->mColVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(colors), colors, GL_STATIC_DRAW);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

	glGenBuffers(1, &myhall->mEbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, myhall->mEbo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glBindVertexArray(0);

	return myhall;
}


void MyHall::hall_render(Shader* shader) {
	//执行opengl清屏和着色器
	GL_CALL(glClear(GL_COLOR_BUFFER_BIT));

	shader->begin();

	GL_CALL(glBindVertexArray(MyHall::DrawFrame()->mVao));

	float lineColor[] = { 0.0f, 0.0f, 0.0f };
	shader->setVector3("uColor", lineColor);
	glDrawElements(GL_LINE_STRIP, 4, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
	shader->end();
} 
