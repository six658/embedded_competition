#pragma once

#include "Global.h"

class FFmpeg  : public QThread
{
	Q_OBJECT

public:
	FFmpeg(QObject *parent = Q_NULLPTR);
	~FFmpeg();
    void play(const std::string &url);
	void stop();
protected:
    bool ThreadFlag = false;
	void setThreadFlag(const bool &);
	void run() override;
signals:
	void sigRunState(const bool &);		// true运行良好、false退出运行
	void sigOneVFrame(AVFrame *);
    void sigAudioReady();                 // 音频设备准备就绪信号
private:
	std::string URL;
    // 音频相关成员
    int audioStreamIndex = -1;
    AVCodecContext* audioCodecCtx = nullptr;
    SwrContext* swrCtx = nullptr;
    QAudioOutput* audioOutput = nullptr;  // QT5 使用 QAudioOutput
    QIODevice* audioIO = nullptr;
    std::atomic<double> audioClock{ 0 };    // 音频时钟，用于音视频同步
    std::atomic<double> videoClock{ 0 };    // 视频时钟
    std::atomic<bool> audioReady{ false };  // 音频设备准备标志
    QAudioFormat audioFormat;             // 音频格式
};
