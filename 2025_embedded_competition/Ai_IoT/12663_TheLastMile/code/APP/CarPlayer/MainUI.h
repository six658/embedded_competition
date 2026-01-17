#pragma once

#include "Global.h"
#include "ui_MainUI.h"
#include "FFmpeg.h"
#include <QtMqtt/qmqttclient.h>
#include "form_km.h"
#include "MQTTManager.h"
#include <QTimer>
#include <QPushButton>
#include <QKeyEvent>
#include <QMenu>
#include <QAction>
#include <QWidgetAction>
#include <QLabel>
#include <QAudioInput>
#include <QProcess>

class MainUI : public QMainWindow
{
    Q_OBJECT

public:
    MainUI(QWidget *parent = nullptr);
    ~MainUI();

protected slots:
    void on_btn_inputUrl_clicked();
    void on_btn_playORstop_clicked();
    void sltRunState(const bool &);
    void sltAudioReady(); // 新增音频准备就绪槽函数
    void change_Speed();  // 改变仪表盘速度值
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
private slots:
    void on_UpButton_pressed();
    void on_DownButton_pressed();
    void on_LeftButton_pressed();
    void on_RightButton_pressed();
    void on_recordButton_toggled(bool checked); // 开启/关闭本地录音向服务器rtsp推流
    void handleFFmpegError(QProcess::ProcessError error);
    void readFFmpegOutput();
    // 声明槽函数（具体功能由你实现）
    void toggleRemoteSound();
    void toggleLeftLight();
    void toggleRightLight();
    void toggleDetection();
    void toggleRecord();
private:
    Ui::MainUIClass ui;
    MQTTManager* m_mqttManager;  // 添加MQTT管理器指针
    FFmpeg VideoDecoder;
    Form_KM  *km;
    QTimer testTimer;
    QPushButton *m_upButton;
    QPushButton *m_downButton;
    QPushButton *m_leftButton;
    QPushButton *m_rightButton;
    /*向外输出音频相关*/
    QAudioInput* audioInput;
    QIODevice* audioDevice;
    QProcess* ffmpegProcess;
    /*菜单相关*/
    void createMenu();
    QMenu *m_menu;
    QPushButton *m_menuButton;
    // 状态变量
    bool soundState = false;
    bool leftLightState = false;
    bool rightLightState = false;
    bool detectionState = false;
    bool recordState = false;
    // 图标路径
    const QString soundOffIcon = ":/Resource/Pic/sound_off.png";
    const QString soundOnIcon = ":/Resource/Pic/sound_on.png";
    const QString leftlightOffIcon = ":/Resource/Pic/leftlight_off.png";
    const QString leftlightOnIcon = ":/Resource/Pic/leftlight_on.png";
    const QString rightlightOffIcon = ":/Resource/Pic/rightlight_off.png";
    const QString rightlightOnIcon = ":/Resource/Pic/rightlight_on.png";
    const QString detectOffIcon = ":/Resource/Pic/detect_off.png";
    const QString detectOnIcon = ":/Resource/Pic/detect_on.png";
    const QString recordOffIcon = ":/Resource/Pic/record_off.png";
    const QString recordOnIcon = ":/Resource/Pic/record_on.png";
};
