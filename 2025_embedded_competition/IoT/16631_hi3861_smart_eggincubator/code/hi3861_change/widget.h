#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QHostInfo>
#include <QHostAddress>
#include <QDoubleSpinBox>
#include <QDateTime>
#include <QSettings>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QFormLayout>
#include "mymqttclient.h"


class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();
    void resolveHostname(const QString &hostname);


private:
    mymqttclient *myclient;
    QPushButton* connectToIoTDA;
    QPushButton* disconnectToIoTDA;
    //QPushButton* subpushToIoTDA;
    QLabel* showLabel;
    QVBoxLayout* vboxlayout;
    QString IoTDAIPAddress;
    //QLineEdit* inputLineEdit;

    QLabel *dayCounterLabel;        // 显示“第几天”
    QDateTime startTime;            // 起始时间
    QTimer *dayUpdateTimer;         // 每分钟刷新一次显示

    // 新增：查询属性按钮
    //QPushButton *queryPropertiesBtn;

    QPushButton *togglelightButton;
    QPushButton *togglestepmotorButton;

    QPushButton *submitButton;

    QDoubleSpinBox *tempSpinBox;
    QDoubleSpinBox *humSpinBox;

    // 新增：温湿度显示标签
    QLabel *temperatureLabel;
    QLabel *humidityLabel;
    QLabel *fanLabel;
    QLabel *heaterLabel;
    QLabel *humidifierLabel;
    QLabel *lightLabel;
    QLabel *stepmotorLabel;
    QLabel *eggLabel;
    QLabel *tempLabel;
    QLabel *humLabel;
    QTimer *queryTimer;
    QLabel *tipLabel;

    QCheckBox *useRecommendedCheckBox;
    QLabel *settingSourceLabel;

    QComboBox *eggTypeComboBox;
    QString currentEggType = "芦丁鸡蛋";

    // 自动翻蛋
    QCheckBox *autoFlipCheckBox;
    QSpinBox *autoFlipIntervalSpinBox;
    QSpinBox *autoFlipAngleSpinBox;
    QComboBox *autoFlipDirectionComboBox;
    QTimer *autoFlipTimer;

    QDateTime lastFlipTime;
    int flipIntervalMinutes = 120;  // 默认两小时翻一次，后续你可以用 QSpinBox 控制
    bool flipDirectionToggle = true;

    bool newstepmotorState;





public slots:
    void clickConnectToIoTDA();
    void clickDisConnectToIoTDA();
    //void clicksubpushToIoTDA();

    // 新增：查询属性和更新UI的槽
    void clickQueryProperties();
    void updateDeviceProperties(double temperature, double humidity, bool lightState,bool fanState,bool heaterState,bool humidifierState);
    void onTogglelightClicked();
    void onTogglestepmotorClicked();
    void onSubmitTemperatureHumidity();

    void updateDayCounter();        // 刷新函数
    void onStartTimerClicked();     // 启动按钮
    void onResetTimerClicked();     // 重置按钮

    void updateTodayHatchTip(int day);

    void onUseRecommendedChanged(int state);

    void onEggTypeChanged();

    void onAutoFlipTimeout();
};
#endif // WIDGET_H

