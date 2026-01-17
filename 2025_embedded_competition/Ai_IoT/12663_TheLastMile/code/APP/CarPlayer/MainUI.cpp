#include "MainUI.h"
#include "ui_MainUI.h"
#include <QTimeZone>
MainUI::MainUI(QWidget *parent) : QMainWindow(parent)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(":/Resource/Pic/icon.png"));
    setWindowTitle("The Last Mile");
    connect(&VideoDecoder, &FFmpeg::sigRunState, this, &MainUI::sltRunState, Qt::QueuedConnection);
    connect(&VideoDecoder, &FFmpeg::sigOneVFrame, ui.openglWidget, &OpenGLWidget::sltOneVFrame, Qt::BlockingQueuedConnection);
    connect(&VideoDecoder, SIGNAL(sigAudioReady()), this, SLOT(sltAudioReady()));

    km = new Form_KM(this);
    //km->setGeometry(0,0,400,255);
    km->show();
    setMinimumHeight(350);// 设置窗口最小高度确保控件可见
    connect(&testTimer,SIGNAL(timeout()),this,SLOT(change_Speed()));
    testTimer.start(20);

    m_upButton    = ui.UpButton;
    m_downButton  = ui.DownButton;
    m_leftButton  = ui.LeftButton;
    m_rightButton = ui.RightButton;
    // 设置窗口属性以接收键盘事件
    this->setFocusPolicy(Qt::StrongFocus);
    this->setFocus();

    // 创建MQTT管理器
    m_mqttManager = new MQTTManager(this);
    // 设置录音按钮初始状态
    ui.recordButton->setChecked(false); // 默认禁止录音
    // 连接信号和槽
    // connect(ui.recordButton, &QPushButton::toggled,this, &MainUI::on_recordButton_toggled);//被连接过了




    // 创建菜单触发按钮
    m_menuButton  = ui.menuButton;
    // 创建菜单
    createMenu();
    // m_menuButton->setFocusPolicy(Qt::NoFocus);  // 禁止按钮抢焦点
    // m_menu->setFocusPolicy(Qt::StrongFocus);    // 菜单强持焦点
    // 连接按钮点击信号
    connect(m_menuButton, &QPushButton::clicked, [this](){
        m_menu->exec(m_menuButton->mapToGlobal(QPoint(0, m_menuButton->height())));
    });
}

MainUI::~MainUI()
{
}

void MainUI::sltAudioReady()
{
    qDebug() << "Audio device is ready for playback";
}

void MainUI::on_btn_inputUrl_clicked()
{
    QString Url = QFileDialog::getOpenFileName(this, "Select Media File", "./", "*.mp4\n*.flv\n*.*");
    if (!Url.isEmpty()) { ui.le_url->setText(Url); }
}

void MainUI::on_btn_playORstop_clicked()
{
    ui.btn_playORstop->setEnabled(false);

    QString btnText = ui.btn_playORstop->text();
    if (btnText == QString::fromLocal8Bit("play"))
    {
        QString Url = ui.le_url->text();
        if (!Url.isEmpty())
        {
            VideoDecoder.play(Url.toUtf8().toStdString());
        }
    }
    else if (btnText == QString::fromLocal8Bit("stop"))
    {
        VideoDecoder.stop();
    }
}

void MainUI::sltRunState(const bool &b)
{
    ui.btn_playORstop->setText(QString::fromLocal8Bit(b ? "stop" : "play"));
    ui.btn_playORstop->setEnabled(true);
}

static float temp = 60.0;
void MainUI::change_Speed()
{
    temp = temp + 0.5;
    if(temp > 220)
        temp = 0.0;
    km->change_Speed(temp);
}

void MainUI::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);

    if (km) {
        // 获取窗口尺寸
        int windowWidth = width();
        int windowHeight = height();

        // 计算底部中央位置
        int kmWidth = 400;
        int kmHeight = 255;
        int x = (windowWidth - kmWidth) / 2;
        int y = windowHeight - kmHeight - 10; // -10的意思是向上微调10个单位

        // 设置位置
        km->setGeometry(x, y, kmWidth, kmHeight);

        ui.Buttonframe->move(20,windowHeight-ui.Buttonframe->height()-50);
    }
}

void MainUI::keyPressEvent(QKeyEvent *event)
{
    switch(event->key()) {
        case Qt::Key_W:
            m_upButton->setDown(true);  // 模拟按钮按下(设置按钮为按下状态（视觉上）)
            emit m_upButton->pressed(); // 可选：触发按钮的pressed信号
            // if(m_mqttManager) {
            //     m_mqttManager->publishControlCommand("FORWARD");
            // }
        break;

        case Qt::Key_A:
            m_leftButton->setDown(true);  // 模拟按钮按下(设置按钮为按下状态（视觉上）)
            emit m_leftButton->pressed(); // 可选：触发按钮的pressed信号
            // if(m_mqttManager) {
            //     m_mqttManager->publishControlCommand("LEFT");
            // }
        break;

        case Qt::Key_S:
            m_downButton->setDown(true);  // 模拟按钮按下(设置按钮为按下状态（视觉上）)
            emit m_downButton->pressed(); // 可选：触发按钮的pressed信号
            // if(m_mqttManager) {
            //     m_mqttManager->publishControlCommand("BACKWARD");
            // }
        break;

        case Qt::Key_D:
            m_rightButton->setDown(true);  // 模拟按钮按下(设置按钮为按下状态（视觉上）)
            emit m_rightButton->pressed(); // 可选：触发按钮的pressed信号
            // if(m_mqttManager) {
            //     m_mqttManager->publishControlCommand("RIGHT");
            // }
        break;
    }
    QMainWindow::keyPressEvent(event);
}

void MainUI::keyReleaseEvent(QKeyEvent *event)
{
    switch(event->key()) {
    case Qt::Key_W:
        if (m_upButton) {
            m_upButton->setDown(false);    // 恢复按钮正常状态
            emit m_upButton->released();   // 触发按钮的释放信号
        }
        event->accept();  // 标记事件已处理
        break;

    case Qt::Key_A:
        if (m_leftButton) {
            m_leftButton->setDown(false);
            emit m_leftButton->released();
        }
        event->accept();
        break;

    case Qt::Key_S:
        if (m_downButton) {
            m_downButton->setDown(false);
            emit m_downButton->released();
        }
        event->accept();
        break;

    case Qt::Key_D:
        if (m_rightButton) {
            m_rightButton->setDown(false);
            emit m_rightButton->released();
        }
        event->accept();
        break;

    default:
        // 其他按键交给基类处理
        QMainWindow::keyReleaseEvent(event);
    }
}

void MainUI::on_UpButton_pressed()
{
    // qDebug() << "up_button被按下";
    m_mqttManager->publishControlCommand("Forward");
}


void MainUI::on_DownButton_pressed()
{
    // qDebug() << "down_button被按下";
    m_mqttManager->publishControlCommand("Back");
}


void MainUI::on_LeftButton_pressed()
{
    // qDebug() << "left_button被按下";
    m_mqttManager->publishControlCommand("Left");
}


void MainUI::on_RightButton_pressed()
{
    // qDebug() << "right_button被按下";
    m_mqttManager->publishControlCommand("Right");
}


void MainUI::on_recordButton_toggled(bool checked)
{
    if (checked) {
        qDebug() << "开始录音...";
        // 1. 设置音频格式
        QAudioFormat format;
        format.setSampleRate(44100);       // 采样率
        format.setChannelCount(1);         // 单声道
        format.setSampleSize(16);          // 采样深度
        format.setCodec("audio/pcm");      // PCM格式
        format.setByteOrder(QAudioFormat::LittleEndian);
        format.setSampleType(QAudioFormat::SignedInt);
        // 2. 初始化音频输入设备
        QAudioDeviceInfo info = QAudioDeviceInfo::defaultInputDevice();
        if (!info.isFormatSupported(format)) {
            qWarning() << "默认格式不支持，使用最近似格式";
            format = info.nearestFormat(format);
        }
        audioInput = new QAudioInput(format, this);
        audioDevice = audioInput->start();  // 开始捕获音频
        // 3. 配置FFmpeg进程
        ffmpegProcess = new QProcess(this);
        connect(ffmpegProcess, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(handleFFmpegError(QProcess::ProcessError)));
        connect(ffmpegProcess, &QProcess::readyReadStandardError,this, &MainUI::readFFmpegOutput);
        // 4. 构建FFmpeg命令
        QStringList ffmpegArgs;
        ffmpegArgs << "-f" << "s16le"     // 输入格式: 16位小端PCM
                   << "-ar" << "48000"    // 采样率
                   << "-ac" << "1"        // 声道数
                   << "-i" << "pipe:0"    // 从stdin读取
                   << "-c:a" << "aac"     // 音频编码器
                   << "-b:a" << "128k"    // 比特率
                   << "-f" << "rtsp"      // 输出格式
                   << "rtsp://192.140.166.104:554/app/audio_stream"; // RTSP地址
        // 5. 启动FFmpeg
        ffmpegProcess->start("ffmpeg", ffmpegArgs);
        // 6. 连接音频数据到FFmpeg的输入
        connect(audioDevice, &QIODevice::readyRead, [=](){
            ffmpegProcess->write(audioDevice->readAll());
        });
        m_mqttManager->publishControlCommand("openaudio");
    }
    else {
        qDebug() << "停止录音";
        // 1. 停止音频捕获
        audioInput->stop();
        delete audioInput;
        audioDevice = nullptr;
        // 2. 关闭FFmpeg进程
        if (ffmpegProcess->state() == QProcess::Running) {
            ffmpegProcess->closeWriteChannel();  // 关闭输入管道
            ffmpegProcess->terminate();           // 请求终止
            ffmpegProcess->waitForFinished(1000); // 等待结束
        }
        delete ffmpegProcess;
        m_mqttManager->publishControlCommand("closeaudio");
    }
}

// 错误处理
void MainUI::handleFFmpegError(QProcess::ProcessError error) {
    qDebug() << "FFmpeg错误:" << error << ffmpegProcess->errorString();
}

// 读取FFmpeg输出
void MainUI::readFFmpegOutput() {
    qDebug() << "FFmpeg输出:" << ffmpegProcess->readAllStandardError();
}

void MainUI::toggleRemoteSound()
{
    soundState = !soundState;
    // 更新按钮图标
    QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
    if (!actions.isEmpty()) {
        QPushButton *btn = actions[0]->defaultWidget()->findChild<QPushButton*>();
        if (btn) btn->setIcon(QIcon(soundState ? soundOnIcon : soundOffIcon));
    }

    // 执行实际控制逻辑
    qDebug() << "远程声音状态:" << (soundState ? "开启" : "关闭");
    if(soundState == true)
        m_mqttManager->publishControlCommand("AudioOn");
    else
        m_mqttManager->publishControlCommand("AudioOff");
}

void MainUI::toggleLeftLight()
{
    leftLightState = !leftLightState;
    // 更新按钮图标
    QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
    if (!actions.isEmpty()) {
        QPushButton *btn = actions[1]->defaultWidget()->findChild<QPushButton*>();
        if (btn) btn->setIcon(QIcon(leftLightState ? leftlightOnIcon : leftlightOffIcon));
    }

    // 执行实际控制逻辑
    qDebug() << "左转向灯状态:" << (leftLightState ? "开启" : "关闭");
    if(leftLightState == true)
        m_mqttManager->publishControlCommand("LLightOn");
    else
        m_mqttManager->publishControlCommand("LLightOff");
}

void MainUI::toggleRightLight()
{
    rightLightState = !rightLightState;
    // 更新按钮图标
    QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
    if (!actions.isEmpty()) {
        QPushButton *btn = actions[2]->defaultWidget()->findChild<QPushButton*>();
        if (btn) btn->setIcon(QIcon(rightLightState ? rightlightOnIcon : rightlightOffIcon));
    }

    // 执行实际控制逻辑
    qDebug() << "左转向灯状态:" << (rightLightState ? "开启" : "关闭");
    if(rightLightState == true)
        m_mqttManager->publishControlCommand("RLightOn");
    else
        m_mqttManager->publishControlCommand("RLightOff");
}

void MainUI::toggleDetection()
{
    detectionState = !detectionState;
    // 更新按钮图标
    QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
    if (!actions.isEmpty()) {
        QPushButton *btn = actions[3]->defaultWidget()->findChild<QPushButton*>();
        if (btn) btn->setIcon(QIcon(detectionState ? detectOnIcon : detectOffIcon));
    }

    // 执行实际控制逻辑
    qDebug() << "左转向灯状态:" << (detectionState ? "开启" : "关闭");
    if(detectionState == true)
        m_mqttManager->publishControlCommand("YoloOn");
    else
        m_mqttManager->publishControlCommand("YoloOff");
}

void MainUI::toggleRecord()
{
    recordState = !recordState;
    // 更新按钮图标
    QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
    if (!actions.isEmpty()) {
        QPushButton *btn = actions[4]->defaultWidget()->findChild<QPushButton*>();
        if (btn) btn->setIcon(QIcon(recordState ? recordOnIcon : recordOffIcon));
    }

    // 执行实际控制逻辑
    qDebug() << "视频录制状态:" << (recordState ? "开启" : "关闭");
    if(recordState == true)
        m_mqttManager->publishControlCommand("RecordOn");
    else
        m_mqttManager->publishControlCommand("RecordOff");
}

// void MainUI::toggleRecord()
// {
//     recordState = !recordState;
//     // 更新按钮图标
//     QList<QWidgetAction*> actions = m_menu->findChildren<QWidgetAction*>();
//     if (!actions.isEmpty()) {
//         QPushButton *btn = actions[4]->defaultWidget()->findChild<QPushButton*>();
//         if (btn) btn->setIcon(QIcon(recordState ? recordOnIcon : recordOffIcon));
//     }

//     // 生成带时区信息的时间戳
//     QDateTime currentTime = QDateTime::currentDateTime();
//     QString timestamp = currentTime.toString("yyyy-MM-dd HH:mm:ss.zzz");

//     // 添加时区偏移信息
//     QTimeZone systemTimeZone = QTimeZone::systemTimeZone();
//     int offsetSec = systemTimeZone.offsetFromUtc(currentTime);
//     QString timezone = QString("UTC%1%2")
//                            .arg(offsetSec >= 0 ? "+" : "")
//                            .arg(offsetSec / 3600.0, 0, 'f', 1);

//     QString fullTimestamp = QString("[%1 %2]").arg(timestamp).arg(timezone);

//     // 发送时间戳命令
//     qDebug() << "视频录制状态:" << (recordState ? "开启" : "关闭")
//              << "时间戳:" << fullTimestamp;

//     if(recordState == true)
//         m_mqttManager->publishControlCommand("RecordStart_" + fullTimestamp);
//     else
//         m_mqttManager->publishControlCommand("RecordStop_" + fullTimestamp);
// }

void MainUI::createMenu() {
    m_menu = new QMenu(this);
//m_menu->setWindowFlags(m_menu->windowFlags() | Qt::Popup);
    // 创建声音菜单项
    QWidgetAction *soundAction = new QWidgetAction(m_menu);
    QWidget *soundWidget = new QWidget();
    QHBoxLayout *soundLayout = new QHBoxLayout(soundWidget);
    QPushButton *soundBtn = new QPushButton();
    soundBtn->setIcon(QIcon(soundOffIcon));
    soundBtn->setIconSize(QSize(20, 20));
    soundLayout->addWidget(soundBtn);
    soundLayout->addWidget(new QLabel("远程声音"));
    soundLayout->setContentsMargins(5, 2, 5, 2);
    soundAction->setDefaultWidget(soundWidget);
    m_menu->addAction(soundAction);
    connect(soundBtn, &QPushButton::clicked, this, &MainUI::toggleRemoteSound);// 连接声音按钮信号

    // 左转向灯
    QWidgetAction *leftLightAction = new QWidgetAction(m_menu);
    QWidget *leftLightWidget = new QWidget();
    QHBoxLayout *leftLayout = new QHBoxLayout(leftLightWidget);
    QPushButton *leftBtn = new QPushButton();
    leftBtn->setIcon(QIcon(leftlightOffIcon));
    leftBtn->setIconSize(QSize(20, 20));
    leftLayout->addWidget(leftBtn);
    leftLayout->addWidget(new QLabel("左转向灯"));
    leftLayout->setContentsMargins(5, 2, 5, 2);
    leftLightAction->setDefaultWidget(leftLightWidget);
    m_menu->addAction(leftLightAction);
    connect(leftBtn, &QPushButton::clicked, this, &MainUI::toggleLeftLight);

    // 右转向灯（类似左转向灯）
    QWidgetAction *rightLightAction = new QWidgetAction(m_menu);
    QWidget *rightLightWidget = new QWidget();
    QHBoxLayout *rightLayout = new QHBoxLayout(rightLightWidget);
    QPushButton *rightBtn = new QPushButton();
    rightBtn->setIcon(QIcon(rightlightOffIcon));
    rightBtn->setIconSize(QSize(20, 20));
    rightLayout->addWidget(rightBtn);
    rightLayout->addWidget(new QLabel("右转向灯"));
    rightLayout->setContentsMargins(5, 2, 5, 2);
    rightLightAction->setDefaultWidget(rightLightWidget);
    m_menu->addAction(rightLightAction);
    connect(rightBtn, &QPushButton::clicked, this, &MainUI::toggleRightLight);

    // 目标检测（类似声音）
    QWidgetAction *detectAction = new QWidgetAction(m_menu);
    QWidget *detectWidget = new QWidget();
    QHBoxLayout *detectLayout = new QHBoxLayout(detectWidget);
    QPushButton *detectBtn = new QPushButton();
    detectBtn->setIcon(QIcon(detectOffIcon));
    detectBtn->setIconSize(QSize(20, 20));
    detectLayout->addWidget(detectBtn);
    detectLayout->addWidget(new QLabel("目标检测"));
    detectLayout->setContentsMargins(5, 2, 5, 2);
    detectAction->setDefaultWidget(detectWidget);
    m_menu->addAction(detectAction);
    connect(detectBtn, &QPushButton::clicked, this, &MainUI::toggleDetection);

    // 视频录制
    QWidgetAction *recordAction = new QWidgetAction(m_menu);
    QWidget *recordWidget = new QWidget();
    QHBoxLayout *recordLayout = new QHBoxLayout(recordWidget);
    QPushButton *recordBtn = new QPushButton();
    recordBtn->setIcon(QIcon(recordOffIcon));
    recordBtn->setIconSize(QSize(20, 20));
    recordLayout->addWidget(recordBtn);
    recordLayout->addWidget(new QLabel("视频录制"));
    recordLayout->setContentsMargins(5, 2, 5, 2);
    recordAction->setDefaultWidget(recordWidget);
    m_menu->addAction(recordAction);
    connect(recordBtn, &QPushButton::clicked, this, &MainUI::toggleRecord);
}
