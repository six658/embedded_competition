#include "FFmpeg.h"

AVPixelFormat PixelFormat = AV_PIX_FMT_NONE;
AVPixelFormat get_hw_format(AVCodecContext *ctx, const enum AVPixelFormat *pix_fmts)
{
    const enum AVPixelFormat *p;

    for (p = pix_fmts; *p != -1; p++)
    {
        if (*p == PixelFormat)
            return *p;
    }
    return AV_PIX_FMT_NONE;
}

AVBufferRef *hw_device_ctx = nullptr;
int hw_decoder_init(AVCodecContext *ctx, const enum AVHWDeviceType type)
{
    short errorIndex = av_hwdevice_ctx_create(&hw_device_ctx, type, NULL, NULL, 0);
    if (errorIndex < 0) { return errorIndex; }

    ctx->hw_device_ctx = av_buffer_ref(hw_device_ctx);

    return errorIndex;
}

FFmpeg::FFmpeg(QObject *parent) : QThread(parent)
{
    // 设置更大的栈大小 (Windows)
    setStackSize(8 * 1024 * 1024); // 8MB
}

FFmpeg::~FFmpeg()
{
    setThreadFlag(false);
    // 清理音频资源
    if (audioOutput) {
        audioOutput->stop();
        delete audioOutput;
        audioOutput = nullptr;
    }
    audioIO = nullptr;

    if (swrCtx) {
        swr_free(&swrCtx);
        swrCtx = nullptr;
    }
}


void FFmpeg::play(const std::string &url)
{
    URL = url;
    // 如果传入空字符串，使用默认路径
    if (URL.empty()) {
        URL = "F:/test/TEST_FFmpegQOpenGL/TEST_FFmpegQOpenGL/1.mp4";
    }
    qDebug() << "Playing URL:" << QString::fromStdString(URL);
    setThreadFlag(true);
}

void FFmpeg::stop()
{
    setThreadFlag(false);
}

void FFmpeg::setThreadFlag(const bool &b)
{
    ThreadFlag = b;
    if (b)
    {
        if (!isRunning()) {
            start();
        }
    }
    else
    {
        if (isRunning())
        {
            quit();
            wait(10000);
        }
    }
}

// void FFmpeg::run()
// {
//     AVFormatContext *VFormatContext = nullptr;
//     int ErrIndex = -1;
//     if (URL.find("://") == std::string::npos)
//     {
//         ErrIndex = avformat_open_input(&VFormatContext, URL.c_str(), nullptr, nullptr);
//     }
//     else
//     {
//         AVDictionary *Dictionary = nullptr;
//         av_dict_set(&Dictionary, "buffer_size", "4096000", 0);
//         av_dict_set(&Dictionary, "rtsp_transport", "udp", 0);
//         ErrIndex = avformat_open_input(&VFormatContext, URL.c_str(), nullptr, &Dictionary);
//         if (Dictionary) { av_dict_free(&Dictionary); }Dictionary = nullptr;
//     }
//     if (ErrIndex != 0) { sigRunState(false); return; }

//     ErrIndex = avformat_find_stream_info(VFormatContext, nullptr);
//     if (ErrIndex != 0) { sigRunState(false); return; }

//     const AVCodec *vCodec = nullptr;
//     int VideoIndex = av_find_best_stream(VFormatContext, AVMEDIA_TYPE_VIDEO, -1, -1, &vCodec, 0);
//     if (VideoIndex == AVERROR_STREAM_NOT_FOUND) { sigRunState(false); return; }
//     av_dump_format(VFormatContext, 0, URL.c_str(), 0);

//     AVCodecContext *VCodecContext = avcodec_alloc_context3(vCodec);
//     if (!VCodecContext) { sigRunState(false); return; }
//     AVStream *pullVStream = VFormatContext->streams[VideoIndex];

//     ErrIndex = avcodec_parameters_to_context(VCodecContext, pullVStream->codecpar);
//     if (ErrIndex < 0)if (ErrIndex != 0) { sigRunState(false); return; }

// #if 0
//     bool GPUDecodeFlag = true;
//     if (GPUDecodeFlag)
//     {
//         bool TrayFailFlag = true;
//         for (int index = 0; index < 100; ++index)
//         {
//             const AVCodecHWConfig *config = avcodec_get_hw_config(vCodec, index);
//             if (config)
//             {
//                 QString str;
//                 switch (config->device_type)
//                 {
//                 case AV_HWDEVICE_TYPE_NONE:			str = "AV_HWDEVICE_TYPE_NONE";			break;
//                 case AV_HWDEVICE_TYPE_VDPAU:		str = "AV_HWDEVICE_TYPE_VDPAU";			break;
//                 case AV_HWDEVICE_TYPE_CUDA:			str = "AV_HWDEVICE_TYPE_CUDA";			break;
//                 case AV_HWDEVICE_TYPE_VAAPI:		str = "AV_HWDEVICE_TYPE_VAAPI";			break;
//                 case AV_HWDEVICE_TYPE_DXVA2:		str = "AV_HWDEVICE_TYPE_DXVA2";			break;
//                 case AV_HWDEVICE_TYPE_QSV:			str = "AV_HWDEVICE_TYPE_QSV";			break;
//                 case AV_HWDEVICE_TYPE_VIDEOTOOLBOX:	str = "AV_HWDEVICE_TYPE_VIDEOTOOLBOX";	break;
//                 case AV_HWDEVICE_TYPE_D3D11VA:		str = "AV_HWDEVICE_TYPE_D3D11VA";		break;
//                 case AV_HWDEVICE_TYPE_DRM:			str = "AV_HWDEVICE_TYPE_DRM";			break;
//                 case AV_HWDEVICE_TYPE_OPENCL:		str = "AV_HWDEVICE_TYPE_OPENCL";		break;
//                 case AV_HWDEVICE_TYPE_MEDIACODEC:	str = "AV_HWDEVICE_TYPE_MEDIACODEC";	break;
//                 case AV_HWDEVICE_TYPE_VULKAN:		str = "AV_HWDEVICE_TYPE_VULKAN";		break;
//                 }
//                 if (!str.isEmpty())
//                 {
//                     std::string HardDecoder = str.toStdString();
//                     bool hardCodec = false;
//                     AVHWDeviceType HWDeviceType = config->device_type;
//                     if (HWDeviceType == AV_HWDEVICE_TYPE_NONE) {  }
//                     else
//                     {
//                         for (int index = 0;; ++index)
//                         {
//                             const AVCodecHWConfig *config = avcodec_get_hw_config(vCodec, index);
//                             if (config && config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX && config->device_type == HWDeviceType)
//                             {
//                                 PixelFormat = config->pix_fmt;
//                                 hardCodec = true; break;
//                             }
//                             if (index >= 100) { break; }
//                         }

//                         if (hardCodec)
//                         {
//                             VCodecContext->get_format = &get_hw_format;
//                             av_opt_set_int(VCodecContext, "refcounted_frames", 1, 0);

//                             ErrIndex = hw_decoder_init(VCodecContext, HWDeviceType);
//                             if (ErrIndex < 0)
//                             {
//                                 /* 这里已无法切换CPU,必须退出后重新初始化CPU才可。 */
//                                 if (VCodecContext) { avcodec_free_context(&VCodecContext); } VCodecContext = nullptr;
//                                 if (VFormatContext) { avformat_close_input(&VFormatContext); }VFormatContext = nullptr;
//                                 GPUDecodeFlag = false; sigRunState(false); return;
//                             }
//                             else
//                             {
//                                 VCodecContext->pix_fmt = PixelFormat;
//                                 TrayFailFlag = false; break;
//                             }
//                         }
//                         else { GPUDecodeFlag = false; }
//                     }
//                 }
//             }
//         }
//     }
// #else
//     bool GPUDecodeFlag = false;
// #endif
//     ErrIndex = avcodec_open2(VCodecContext, vCodec, nullptr);
//     if (ErrIndex < 0)if (ErrIndex != 0) { sigRunState(false); return; }

//     unsigned short ivW = VCodecContext->width, ivH = VCodecContext->height;
//     unsigned short fps1 = av_q2d(VFormatContext->streams[VideoIndex]->avg_frame_rate);
//     unsigned short fps2 = av_q2d(VFormatContext->streams[VideoIndex]->r_frame_rate);
//     unsigned short fps3 = av_q2d(VCodecContext->framerate);
//     unsigned short fps = 25;
//     if (fps1 > 0 && fps1 <= 100) { fps = fps1; }
//     else if (fps2 > 0 && fps2 <= 100) { fps = fps2; }
//     else if (fps3 > 0 && fps3 <= 100) { fps = fps3; }
//     short _FrameInterval_ = 1000 / fps; _FrameInterval_ = _FrameInterval_ <= 0 ? 30 : _FrameInterval_;

//     sigRunState(true);

//     AVPixelFormat PixelFormat = AV_PIX_FMT_YUV420P;
//     AVFrame *yuvFrame = av_frame_alloc();
//     int yuvFrameBytes = av_image_get_buffer_size(PixelFormat, ivW, ivH, 1);
//     unsigned char *yuvFrameBuffer = (unsigned char *)av_malloc(yuvFrameBytes * sizeof(unsigned char));
//     av_image_fill_arrays(yuvFrame->data, yuvFrame->linesize, yuvFrameBuffer, PixelFormat, ivW, ivH, 1);
//     yuvFrame->width = ivW; yuvFrame->height = ivH; yuvFrame->format = PixelFormat;

//     SwsContext *swsContext = nullptr;
//     AVPacket *VPacket = av_packet_alloc();
//     while (ThreadFlag)
//     {
//         QTime StartTime = QTime::currentTime();
//         ErrIndex = av_read_frame(VFormatContext, VPacket);
//         if (ErrIndex != 0) { QSleepMs(10); continue; }

//         ErrIndex = avcodec_send_packet(VCodecContext, VPacket);
//         if (ErrIndex != 0) {continue; }

//         AVFrame *VFrame = av_frame_alloc(), *gpuVFrame = av_frame_alloc(), *tVFrame = nullptr;
//         while (ThreadFlag)
//         {
//             if (avcodec_receive_frame(VCodecContext, VFrame) != 0) { break; }
//             if (GPUDecodeFlag)
//             {
// #if 1
//                 if (av_hwframe_transfer_data(gpuVFrame, VFrame, 0) < 0) { break; }
// #else
//                 if (av_hwframe_map(gpuVFrame, VFrame, 0) != 0) { break; }
//                 gpuVFrame->width = VFrame->width; gpuVFrame->height = VFrame->height; gpuVFrame->format = VFrame->format;
// #endif
//                 tVFrame = gpuVFrame;
//             }
//             else { tVFrame = VFrame; }

//             // 防止当输入图像尺寸修改造成的异常
//             if (ivW != tVFrame->width || ivH != tVFrame->height) { break; }

//             if (!swsContext)
//             {
//                 swsContext = sws_getContext
//                 (
//                     ivW,
//                     ivH,
//                     (AVPixelFormat)tVFrame->format,
//                     ivW,
//                     ivH,
//                     PixelFormat,
//                     SWS_FAST_BILINEAR,
//                     nullptr, nullptr, nullptr
//                 );
//                 if (!swsContext) {  break; }
//             }

//             if (tVFrame->format == PixelFormat)
//             {
//                 sigOneVFrame(tVFrame);
//             }
//             else
//             {
//                 if (sws_scale
//                 (
//                     swsContext,
//                     tVFrame->data,
//                     tVFrame->linesize,
//                     0,
//                     ivH,
//                     yuvFrame->data,
//                     yuvFrame->linesize
//                 ) < 0) {
//                     break;
//                 };

//                 sigOneVFrame(yuvFrame);
//             }
//         }
//         if (VFrame) { av_frame_free(&VFrame); }VFrame = nullptr;
//         if (gpuVFrame) { av_frame_free(&gpuVFrame); }gpuVFrame = nullptr;
//         av_packet_unref(VPacket);

//         short SleepMs = _FrameInterval_ - StartTime.msecsTo(QTime::currentTime()); SleepMs = SleepMs < 0 ? 0 : SleepMs*0.7;
//         qDebug() << "sssssssssssss:" << _FrameInterval_ << "  " << StartTime.msecsTo(QTime::currentTime()) << "  " << SleepMs;
//         QSleepMs(SleepMs);
//     }

//     if (swsContext) { sws_freeContext(swsContext); }swsContext = nullptr;
//     if (VPacket) { av_packet_free(&VPacket); }VPacket = nullptr;
//     if (yuvFrame) { av_frame_free(&yuvFrame); }yuvFrame = nullptr;
//     if (yuvFrameBuffer) { av_free(yuvFrameBuffer); }yuvFrameBuffer = nullptr;
//     if (hw_device_ctx) { av_buffer_unref(&hw_device_ctx); }hw_device_ctx = nullptr;
//     if (VCodecContext)
//     {
//         if (VCodecContext->hw_device_ctx) { av_buffer_unref(&(VCodecContext->hw_device_ctx)); }VCodecContext->hw_device_ctx = nullptr;
//         avcodec_close(VCodecContext); avcodec_free_context(&VCodecContext);
//     }VCodecContext = nullptr;
//     if (VFormatContext) { avformat_close_input(&VFormatContext); }VFormatContext = nullptr;
//     pullVStream = nullptr;

//     sigRunState(false);
// }

void FFmpeg::run()
{
    // 初始化FFmpeg相关变量
    AVFormatContext* formatCtx = nullptr;
    AVCodecContext* videoCodecCtx = nullptr;
    AVCodecContext* audioCodecCtx = nullptr;
    SwrContext* swrCtx = nullptr;
    AVStream* videoStream = nullptr;
    AVStream* audioStream = nullptr;
    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    int videoStreamIndex = -1;
    int audioStreamIndex = -1;
    const AVCodec* videoCodec = nullptr;
    const AVCodec* audioCodec = nullptr;

    // 音视频同步相关变量
    double audioClock = 0;         // 音频主时钟
    double videoClock = 0;         // 视频时钟
    double frameTimer = 0;         // 帧计时器
    double frameLastDelay = 0.04;  // 默认帧延迟(25fps)
    double frameLastPts = 0;       // 上一帧的PTS
    int64_t startTime = av_gettime(); // 播放开始时间

    // 1. 打开媒体文件
    int ret = avformat_open_input(&formatCtx, URL.c_str(), nullptr, nullptr);
    if (ret < 0) {
        char errbuf[AV_ERROR_MAX_STRING_SIZE];
        av_strerror(ret, errbuf, sizeof(errbuf));
        qWarning() << "Could not open file:" << URL.c_str() << "Error:" << errbuf;
        sigRunState(false);
        goto cleanup;
    }

    // 2. 获取流信息
    ret = avformat_find_stream_info(formatCtx, nullptr);
    if (ret < 0) {
        qWarning() << "Could not find stream information";
        sigRunState(false);
        goto cleanup;
    }

    // 3. 查找视频流
    videoStreamIndex = av_find_best_stream(formatCtx, AVMEDIA_TYPE_VIDEO, -1, -1, &videoCodec, 0);
    if (videoStreamIndex < 0) {
        qWarning() << "Could not find video stream";
    }
    else {
        videoStream = formatCtx->streams[videoStreamIndex];

        // 创建视频解码上下文
        videoCodecCtx = avcodec_alloc_context3(videoCodec);
        if (!videoCodecCtx) {
            qWarning() << "Failed to allocate video codec context";
        }
        else {
            // 复制流参数到解码器上下文
            if (avcodec_parameters_to_context(videoCodecCtx, videoStream->codecpar) < 0) {
                qWarning() << "Failed to copy video codec parameters";
                avcodec_free_context(&videoCodecCtx);
                videoCodecCtx = nullptr;
            }
            else {
                // 打开视频解码器
                if (avcodec_open2(videoCodecCtx, videoCodec, nullptr) < 0) {
                    qWarning() << "Failed to open video codec";
                    avcodec_free_context(&videoCodecCtx);
                    videoCodecCtx = nullptr;
                }
            }
        }
    }

    // 4. 查找音频流
    audioStreamIndex = av_find_best_stream(formatCtx, AVMEDIA_TYPE_AUDIO, -1, -1, &audioCodec, 0);
    if (audioStreamIndex < 0) {
        qWarning() << "Could not find audio stream";
    }
    else {
        audioStream = formatCtx->streams[audioStreamIndex];

        // 创建音频解码上下文
        audioCodecCtx = avcodec_alloc_context3(audioCodec);
        if (!audioCodecCtx) {
            qWarning() << "Failed to allocate audio codec context";
        }
        else {
            // 复制流参数到解码器上下文
            if (avcodec_parameters_to_context(audioCodecCtx, audioStream->codecpar) < 0) {
                qWarning() << "Failed to copy audio codec parameters";
                avcodec_free_context(&audioCodecCtx);
                audioCodecCtx = nullptr;
            }
            else {
                // 打开音频解码器
                if (avcodec_open2(audioCodecCtx, audioCodec, nullptr) < 0) {
                    qWarning() << "Failed to open audio codec";
                    avcodec_free_context(&audioCodecCtx);
                    audioCodecCtx = nullptr;
                }
                else {
                    // 初始化音频重采样器
                    swrCtx = swr_alloc();
                    av_opt_set_int(swrCtx, "in_channel_layout", audioCodecCtx->channel_layout, 0);
                    av_opt_set_int(swrCtx, "out_channel_layout", AV_CH_LAYOUT_STEREO, 0);
                    av_opt_set_int(swrCtx, "in_sample_rate", audioCodecCtx->sample_rate, 0);
                    av_opt_set_int(swrCtx, "out_sample_rate", 44100, 0);
                    av_opt_set_sample_fmt(swrCtx, "in_sample_fmt", audioCodecCtx->sample_fmt, 0);
                    av_opt_set_sample_fmt(swrCtx, "out_sample_fmt", AV_SAMPLE_FMT_S16, 0);

                    if (swr_init(swrCtx) < 0) {
                        qWarning() << "Failed to initialize audio resampler";
                        swr_free(&swrCtx);
                        swrCtx = nullptr;
                    }
                    else
                    {
                        // 初始化QT5音频设备
                        QAudioFormat format;
                        format.setSampleRate(44100);
                        format.setChannelCount(2);
                        format.setSampleSize(16);              // 设置采样大小
                        format.setCodec("audio/pcm");           // 设置编解码器
                        format.setByteOrder(QAudioFormat::LittleEndian);
                        format.setSampleType(QAudioFormat::SignedInt);

                        // 获取默认音频输出设备
                        QAudioDeviceInfo outputDevice = QAudioDeviceInfo::defaultOutputDevice();
                        if (!outputDevice.isFormatSupported(format)) {
                            format = outputDevice.nearestFormat(format);
                            qWarning() << "Using nearest supported audio format";
                        }

                        audioOutput = new QAudioOutput(outputDevice, format, this);
                        audioOutput->setBufferSize(44100 * 2 * sizeof(int16_t) / 2); // 500ms缓冲区
                        audioIO = audioOutput->start();  // 启动音频设备
                        audioReady = true;
                        emit sigAudioReady();
                    }
                }
            }
        }
    }

    // 如果没有找到视频流和音频流，则退出
    if (videoStreamIndex < 0 && audioStreamIndex < 0) {
        qWarning() << "No playable streams found";
        sigRunState(false);
        goto cleanup;
    }

    // 发送播放开始信号
    sigRunState(true);

    // 5. 主播放循环
    while (ThreadFlag) {
        // 读取数据包
        ret = av_read_frame(formatCtx, packet);
        if (ret < 0) {
            // 处理文件结束或错误
            if (ret == AVERROR_EOF) {
                // 文件结束，重新定位到开头
                av_seek_frame(formatCtx, videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD);
                continue;
            }

            // 非结束错误，短暂等待后继续
            QSleepMs(10);
            continue;
        }

        // 处理音频包
        if (packet->stream_index == audioStreamIndex && audioCodecCtx) {
            // 发送数据包到解码器
            ret = avcodec_send_packet(audioCodecCtx, packet);
            if (ret < 0) {
                av_packet_unref(packet);
                continue;
            }

            // 接收解码后的音频帧
            while (ret >= 0 && ThreadFlag) {
                ret = avcodec_receive_frame(audioCodecCtx, frame);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                    break;
                }
                else if (ret < 0) {
                    break;
                }

                // 更新音频时钟
                if (frame->pts != AV_NOPTS_VALUE) {
                    audioClock = frame->pts * av_q2d(audioStream->time_base);
                }
                else {
                    // 如果没有PTS，使用解码时间
                    audioClock += (double)frame->nb_samples / audioCodecCtx->sample_rate;
                }

                // 计算输出缓冲区大小
                int out_samples = av_rescale_rnd(
                    swr_get_delay(swrCtx, audioCodecCtx->sample_rate) + frame->nb_samples,
                    44100, audioCodecCtx->sample_rate, AV_ROUND_UP
                    );

                // 分配输出缓冲区
                uint8_t* output = nullptr;
                av_samples_alloc(&output, nullptr, 2, out_samples, AV_SAMPLE_FMT_S16, 0);

                // 重采样音频
                int converted = swr_convert(swrCtx, &output, out_samples,
                                            (const uint8_t**)frame->data, frame->nb_samples);

                if (converted > 0) {
                    int data_size = converted * 2 * sizeof(int16_t);

                    // 写入音频设备
                    if (audioReady && audioIO) {
                        // 检查缓冲区空间
                        int free = audioOutput->bytesFree();
                        if (free >= data_size) {
                            audioIO->write((const char*)output, data_size);
                        }
                        else {
                            // 缓冲区满，等待空间
                            QSleepMs(10);
                        }
                    }
                }

                // 释放资源
                av_freep(&output);
                av_frame_unref(frame);
            }
        }
        // 处理视频包
        else if (packet->stream_index == videoStreamIndex && videoCodecCtx) {
            // 发送数据包到解码器
            ret = avcodec_send_packet(videoCodecCtx, packet);
            if (ret < 0) {
                av_packet_unref(packet);
                continue;
            }

            // 接收解码后的视频帧
            while (ret >= 0 && ThreadFlag) {
                ret = avcodec_receive_frame(videoCodecCtx, frame);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                    break;
                }
                else if (ret < 0) {
                    break;
                }

                // ================ 修复音视频同步逻辑 ================
                double pts = frame->best_effort_timestamp;
                if (pts == AV_NOPTS_VALUE) {
                    pts = 0;
                }
                pts *= av_q2d(videoStream->time_base);

                // 计算帧显示延迟
                double delay = pts - frameLastPts;
                if (delay <= 0 || delay > 1.0) {
                    // 无效延迟，使用上一帧延迟或默认值
                    delay = frameLastDelay;
                }
                else {
                    // 有效延迟，更新上一帧PTS
                    frameLastPts = pts;
                }

                // 基于音频时钟调整视频帧显示时间
                if (audioStreamIndex >= 0 && audioCodecCtx) {
                    // 计算与音频时钟的差异
                    double diff = audioClock - pts;

                    // 调整同步阈值
                    double sync_threshold = (delay > 0.01) ? delay : 0.01;

                    // 调整视频帧显示时间
                    if (fabs(diff) < 10.0) { // 防止过大差异
                        if (diff < -sync_threshold) {
                            // 视频落后于音频，减少延迟
                            delay = qMax(delay * 0.7, 0.001);
                        }
                        else if (diff > sync_threshold) {
                            // 视频超前于音频，增加延迟
                            delay = delay * 1.3;
                        }
                    }
                }
                else {
                    // 没有音频，使用帧率控制
                    if (videoStream->avg_frame_rate.num && videoStream->avg_frame_rate.den) {
                        delay = av_q2d(videoStream->avg_frame_rate);
                        delay = 1.0 / delay;
                    }
                    if (delay <= 0) delay = 0.04; // 默认25fps
                }

                // 保存当前延迟用于下一帧
                frameLastDelay = delay;

                // 计算实际需要等待的时间
                double currentTime = (av_gettime() - startTime) / 1000000.0;
                double actual_delay = frameTimer + delay - currentTime;

                if (actual_delay > 0) {
                    // 等待到正确的显示时间
                    QSleepMs(static_cast<int>(actual_delay * 1000));
                }

                // 更新帧计时器
                frameTimer += delay;
                // ================ 结束音视频同步逻辑 ================

                // 处理视频帧
                AVFrame* gpuFrame = av_frame_alloc();
                AVFrame* outputFrame = nullptr;

                // GPU解码处理（如果有）
                // ... 你的GPU解码代码 ...

                // 如果没有GPU解码，直接使用CPU解码帧
                if (!outputFrame) outputFrame = frame;

                // 发送视频帧到OpenGL渲染
                emit sigOneVFrame(outputFrame);

                // 清理临时帧
                if (gpuFrame) av_frame_free(&gpuFrame);
                av_frame_unref(frame);
            }
        }

        // 释放数据包资源
        av_packet_unref(packet);
    }

// 6. 清理资源
cleanup:
    // 清理音频资源
    if (audioOutput) {
        audioOutput->stop();
        delete audioOutput;
        audioOutput = nullptr;
    }
    audioIO = nullptr;

    if (swrCtx) {
        swr_free(&swrCtx);
        swrCtx = nullptr;
    }

    if (audioCodecCtx) {
        avcodec_close(audioCodecCtx);
        avcodec_free_context(&audioCodecCtx);
    }

    // 清理视频资源
    if (videoCodecCtx) {
        avcodec_close(videoCodecCtx);
        avcodec_free_context(&videoCodecCtx);
    }

    // 清理格式上下文
    if (formatCtx) {
        avformat_close_input(&formatCtx);
    }

    // 释放临时资源
    if (packet) av_packet_free(&packet);
    if (frame) av_frame_free(&frame);

    // 发送播放结束信号
    sigRunState(false);
}
