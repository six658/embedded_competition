#pragma once

#include <QtWidgets/QMainWindow>
#include <QFileDialog>
#include <QThread>
#include <QTime>
#include <QDebug>
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLTexture>
#include <QOpenGLPixelTransferOptions>
#include <QOpenGLShaderProgram>
#include <QElapsedTimer>// 添加QElapsedTimer
// 添加Qt5音频头文件
#include <QAudioOutput>
#include <QAudioDeviceInfo>
#define  QSleepMs(ms) (QThread::msleep(ms))

extern "C"
{
#include "libavformat/avformat.h"
#include "libswscale/swscale.h"
#include "libswresample/swresample.h"
#include "libavdevice/avdevice.h"
#include "libavcodec/avcodec.h"
#include "libavutil/imgutils.h"
#include "libavutil/time.h"
#include "libavutil/error.h" // 确保包含此头文件
#include "libavutil/opt.h" // 新增
}
