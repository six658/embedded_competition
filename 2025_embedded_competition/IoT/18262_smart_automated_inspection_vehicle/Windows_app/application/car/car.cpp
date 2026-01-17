  #include "car.h"

//glm::vec3 MyCar::mposition = glm::vec3(1.0f, 1.0f, 1.0f);

MyCar::MyCar(){
	 
}

MyCar::~MyCar() {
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

MyCar* MyCar::car(float size_long, float size_wide, float size_high) {
	MyCar* geometry = new MyCar();
	geometry->mIndicesCount = 36;

	// 定义顶点位置数组，每个顶点包含 x, y, z 坐标
	float positions[] = {
		// 前脸 (Front face)
		0.0f, 0.0f, 0.0f,            // 左下前
		size_long, 0.0f, 0.0f,       // 右下前
		size_long, size_wide, 0.0f,  // 右上前
		0.0f, size_wide, 0.0f,       // 左上前

		// 后脸 (Back face)
		0.0f, 0.0f, size_high,       // 左下后
		0.0f, size_wide, size_high,  // 左上后
		size_long, size_wide, size_high, // 右上后
		size_long, 0.0f, size_high,  // 右下后

		// 顶面 (Top face)
		0.0f, size_wide, 0.0f,       // 左上前
		size_long, size_wide, 0.0f,  // 右上前
		size_long, size_wide, size_high, // 右上后
		0.0f, size_wide, size_high,  // 左上后

		// 底面 (Bottom face)
		0.0f, 0.0f, size_high,       // 左下后
		0.0f, 0.0f, 0.0f,            // 左下前
		size_long, 0.0f, 0.0f,       // 右下前
		size_long, 0.0f, size_high,  // 右下后

		// 右侧面 (Right face)
		size_long, 0.0f, 0.0f,       // 右下前
		size_long, size_wide, 0.0f,  // 右上前
		size_long, size_wide, size_high, // 右上后
		size_long, 0.0f, size_high,  // 右下后

		// 左侧面 (Left face)
		0.0f, 0.0f, size_high,       // 左下后
		0.0f, 0.0f, 0.0f,            // 左下前
		0.0f, size_wide, 0.0f,       // 左上前
		0.0f, size_wide, size_high   // 左上后
	};

	float colors[] = {
		// 前脸 (Front face) - 红色
		1.0f, 0.0f, 0.0f,  // 左下前
		1.0f, 0.0f, 0.0f,  // 右下前
		1.0f, 0.0f, 0.0f,  // 右上前
		1.0f, 0.0f, 0.0f,  // 左上前

		// 后脸 (Back face) - 蓝色
		0.0f, 0.0f, 1.0f,  // 左下后
		0.0f, 0.0f, 1.0f,  // 左上后
		0.0f, 0.0f, 1.0f,  // 右上后
		0.0f, 0.0f, 1.0f,  // 右下后

		// 顶面 (Top face) - 绿色
		0.0f, 1.0f, 0.0f,  // 左上前
		0.0f, 1.0f, 0.0f,  // 右上前
		0.0f, 1.0f, 0.0f,  // 右上后
		0.0f, 1.0f, 0.0f,  // 左上后

		// 底面 (Bottom face) - 黄色
		1.0f, 1.0f, 0.0f,  // 左下后
		1.0f, 1.0f, 0.0f,  // 左下前
		1.0f, 1.0f, 0.0f,  // 右下前
		1.0f, 1.0f, 0.0f,  // 右下后

		// 右侧面 (Right face) - 青色
		0.0f, 1.0f, 1.0f,  // 右下前
		0.0f, 1.0f, 1.0f,  // 右上前
		0.0f, 1.0f, 1.0f,  // 右上后
		0.0f, 1.0f, 1.0f,  // 右下后

		// 左侧面 (Left face) - 紫色
		1.0f, 0.0f, 1.0f,  // 左下后
		1.0f, 0.0f, 1.0f,  // 左下前
		1.0f, 0.0f, 1.0f,  // 左上前
		1.0f, 0.0f, 1.0f   // 左上后
	};

	float uvs[] = {
		0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0,
		0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 0.0,
		0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0,
		0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0,
		0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0,
		0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0,
	};

	unsigned int indices[] = {
		0, 1, 2, 2, 3, 0,   // Front face
		4, 5, 6, 6, 7, 4,   // Back face
		8, 9, 10, 10, 11, 8,  // Top face
		12, 13, 14, 14, 15, 12, // Bottom face
		16, 17, 18, 18, 19, 16, // Right face
		20, 21, 22, 22, 23, 20  // Left face
	};

	//2 VBO创建
	GLuint& posVbo = geometry->mPosVbo, uvVbo = geometry->mUvVbo, colVbo = geometry->mColVbo;
	glGenBuffers(1, &posVbo);
	glBindBuffer(GL_ARRAY_BUFFER, posVbo);//将此vbo与状态机插口链接
	glBufferData(GL_ARRAY_BUFFER, sizeof(positions), positions, GL_STATIC_DRAW);//vbo填入数据
	//插口；内存；装有数据的指针；当前buffer用法（一般只用这个）

	glGenBuffers(1, &colVbo);
	glBindBuffer(GL_ARRAY_BUFFER, colVbo);//将此vbo与状态机插口链接
	glBufferData(GL_ARRAY_BUFFER, sizeof(colors), colors, GL_STATIC_DRAW);//vbo填入数据

	glGenBuffers(1, &uvVbo);
	glBindBuffer(GL_ARRAY_BUFFER, uvVbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(uvs), uvs, GL_STATIC_DRAW);

	//3 EBO创建
	glGenBuffers(1, &geometry->mEbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry->mEbo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	//4 VAO创建
	glGenVertexArrays(1, &geometry->mVao);
	glBindVertexArray(geometry->mVao);

	glBindBuffer(GL_ARRAY_BUFFER, posVbo);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, (void*)0);

	glBindBuffer(GL_ARRAY_BUFFER, uvVbo);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, (void*)0);

	glBindBuffer(GL_ARRAY_BUFFER, colVbo);
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 3, (void*)0);

	//5.4 加入ebo到当前的vao
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geometry->mEbo);

	glBindVertexArray(0);

	return geometry;
}
