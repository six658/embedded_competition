#pragma once

#include "Global.h"

class OpenGLWidget  : public QOpenGLWidget,public QOpenGLFunctions_3_3_Core
{
	Q_OBJECT

public:
	OpenGLWidget(QWidget *parent = Q_NULLPTR);
	~OpenGLWidget();

public slots:
	void sltOneVFrame(AVFrame *);

protected:
	void initializeGL() override;			// 初始化gl
	void resizeGL(int w, int h) override;	// 窗口尺寸变化
	void paintGL() override;				// 刷新显示

private:
	QSize RenderImageSize;
	QSizeF  ZoomSize;
	QPointF RenderImagePos;

	QOpenGLPixelTransferOptions m_options;

	QOpenGLTexture* Texture_Y = nullptr;		// 存储YUV图像中的Y数据
	QOpenGLTexture* Texture_U = nullptr;		// 存储YUV图像中的U数据
	QOpenGLTexture* Texture_V = nullptr;		// 存储YUV图像中的V数据

	QOpenGLShaderProgram* OpenGLShaderProgram = nullptr;

	unsigned int VBO = 0, VAO = 0, EBO = 0;
};
