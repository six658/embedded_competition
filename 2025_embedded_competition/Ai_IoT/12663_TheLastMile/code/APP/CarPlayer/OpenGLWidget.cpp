#include "OpenGLWidget.h"

OpenGLWidget::OpenGLWidget(QWidget *parent) : QOpenGLWidget(parent)
{}

OpenGLWidget::~OpenGLWidget()
{}

void OpenGLWidget::sltOneVFrame(AVFrame *iVFrame)
{
    /* 添加帧率计算*/
    static QElapsedTimer timer;
    static int frameCount = 0;
    if (!timer.isValid()) {
        timer.start();
        frameCount = 0;
    }
    frameCount++;
    if (timer.elapsed() >= 1000) {
        double fps = frameCount * 1000.0 / timer.elapsed();
        qDebug() << "Video FPS:" << fps;
        frameCount = 0;
        timer.restart();
    }
    /* 添加帧率计算 */




	short InWidth = iVFrame->width, InHeight = iVFrame->height;

	// 如果帧长宽为0则不需要绘制
	if (!iVFrame || InWidth == 0 || InHeight == 0) return;

	// 当切换显示的视频后,如果分辨率不同则需要重新创建纹理,否则会崩溃
	if (InWidth != RenderImageSize.width() || InHeight != RenderImageSize.height())
	{
		/* 初始化Y纹理 */
		if (Texture_Y) { Texture_Y->destroy(); delete Texture_Y; }Texture_Y = nullptr;				// 释放旧纹理
		Texture_Y = new QOpenGLTexture(QOpenGLTexture::Target2D);									// 创建2D纹理
		Texture_Y->setSize(InWidth, InHeight);														// 设置纹理大小
		Texture_Y->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);	// 设置放大、缩小过滤器
		Texture_Y->setFormat(QOpenGLTexture::R8_UNorm);												// 设置图像格式
		Texture_Y->allocateStorage();																// 分配内存

		/* 初始化U纹理 */
		if (Texture_U) { Texture_U->destroy(); delete Texture_U; }Texture_U = nullptr;				// 释放旧纹理
		Texture_U = new QOpenGLTexture(QOpenGLTexture::Target2D);									// 创建2D纹理
		Texture_U->setSize(InWidth/2, InHeight/2);													// 设置纹理大小
		Texture_U->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);	// 设置放大、缩小过滤器
		Texture_U->setFormat(QOpenGLTexture::R8_UNorm);												// 设置图像格式
		Texture_U->allocateStorage();																// 分配内存

		/* 初始化V纹理 */
		if (Texture_V) { Texture_V->destroy(); delete Texture_V; }Texture_V = nullptr;				// 释放旧纹理
		Texture_V = new QOpenGLTexture(QOpenGLTexture::Target2D);									// 创建2D纹理
		Texture_V->setSize(InWidth/2, InHeight/2);													// 设置纹理大小
		Texture_V->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);	// 设置放大、缩小过滤器
		Texture_V->setFormat(QOpenGLTexture::R8_UNorm);												// 设置图像格式
		Texture_V->allocateStorage();																// 分配内存

		// 记录图像分辨率
		RenderImageSize.setWidth(InWidth);
		RenderImageSize.setHeight(InHeight);
		resizeGL(this->width(), this->height());
	}

	m_options.setImageHeight(iVFrame->height);
	m_options.setRowLength(iVFrame->linesize[0]);
	Texture_Y->setData(QOpenGLTexture::Red, QOpenGLTexture::UInt8, static_cast<const void *>(iVFrame->data[0]), &m_options);   // 设置图像数据 Y
	m_options.setRowLength(iVFrame->linesize[1]);
	Texture_U->setData(QOpenGLTexture::Red, QOpenGLTexture::UInt8, static_cast<const void *>(iVFrame->data[1]), &m_options);   // 设置图像数据 U
	m_options.setRowLength(iVFrame->linesize[2]);
	Texture_V->setData(QOpenGLTexture::Red, QOpenGLTexture::UInt8, static_cast<const void *>(iVFrame->data[2]), &m_options);   // 设置图像数据 V

	this->update();
}

static float vertices[] = 
{
	 1.0f,  1.0f, 0.0f,		1.0f, 1.0f,      // 右上
	 1.0f, -1.0f, 0.0f,		1.0f, 0.0f,      // 右下
	-1.0f, -1.0f, 0.0f,		0.0f, 0.0f,      // 左下
	-1.0f,  1.0f, 0.0f,		0.0f, 1.0f		 // 左上
};
static unsigned int indices[] =
{
	0, 1, 3,
	1, 2, 3
};
void OpenGLWidget::initializeGL()
{
	initializeOpenGLFunctions();

	// 加载shader脚本程序
	OpenGLShaderProgram = new QOpenGLShaderProgram(this);
    OpenGLShaderProgram->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/Sharder/Resource/Shader/vertex.glsl");
    OpenGLShaderProgram->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/Sharder/Resource/Shader/fragment.glsl");
	if (!OpenGLShaderProgram->link()) { return; }


	///////////////////////////////////////////////////////
	// 绑定YUV 变量值
	OpenGLShaderProgram->bind();
	OpenGLShaderProgram->setUniformValue("tex_y", 0);
	OpenGLShaderProgram->setUniformValue("tex_u", 1);
	OpenGLShaderProgram->setUniformValue("tex_v", 2);
	///////////////////////////////////////////////////////


	///////////////////////////////////////////////////////
	// 创建VAO
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);

	// 创建EBO
	unsigned int EBO = 0;
	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_DYNAMIC_DRAW);

	// 创建VBO
	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

	// 锚点数据
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)(sizeof(float) * 3));

	// 激活锚点(参数:第n个layout)
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);

	// 释放VBO
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	// VBO解绑VAO
	glBindVertexArray(0);
	///////////////////////////////////////////////////////
}

void OpenGLWidget::resizeGL(int w, int h)
{
	if(RenderImageSize.width() < 0 || RenderImageSize.height() < 0) return;

	// 计算需要显示图片的窗口大小，用于实现长宽等比自适应显示
	if ((double(w) / h) < (double(RenderImageSize.width()) / RenderImageSize.height()))
	{
		ZoomSize.setWidth(w);
		ZoomSize.setHeight(((double(w) / RenderImageSize.width()) * RenderImageSize.height()));   // 这里不使用QRect，使用QRect第一次设置时有误差bug
	}
	else
	{
		ZoomSize.setHeight(h);
		ZoomSize.setWidth((double(h) / RenderImageSize.height()) * RenderImageSize.width());
	}
	RenderImagePos.setX(double(w - ZoomSize.width()) / 2);
	RenderImagePos.setY(double(h - ZoomSize.height()) / 2);
	this->update(QRect(0, 0, w, h));
}

void OpenGLWidget::paintGL()
{
	glClear(GL_COLOR_BUFFER_BIT);
	glViewport(RenderImagePos.x(), RenderImagePos.y(), ZoomSize.width(), ZoomSize.height());
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);        // 指定颜色缓冲区的清除值(背景色)

	OpenGLShaderProgram->bind();
	if (Texture_Y) { Texture_Y->bind(0); }
	if (Texture_U) { Texture_U->bind(1); }
	if (Texture_V) { Texture_V->bind(2); }

	glBindVertexArray(VAO);           // 绑定VAO

	glDrawElements(GL_TRIANGLES,6,GL_UNSIGNED_INT,nullptr);

	glBindVertexArray(0);
	
	if (Texture_Y) { Texture_Y->release(); }
	if (Texture_U) { Texture_U->release(); }
	if (Texture_V) { Texture_V->release(); }

	OpenGLShaderProgram->release();
}
