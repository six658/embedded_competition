#include "widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    // 设置窗口大小
    resize(400, 500);  // 更合理的初始尺寸

    // 创建控件（不要加 this）：
    connectToIoTDA = new QPushButton("连接");
    disconnectToIoTDA = new QPushButton("断开");
    submitButton = new QPushButton("应用设置");
    togglelightButton = new QPushButton("切换灯状态");
    togglestepmotorButton = new QPushButton("翻蛋控制");

    showLabel = new QLabel;
    temperatureLabel = new QLabel("温度: --");
    humidityLabel = new QLabel("湿度: --");
    fanLabel = new QLabel("风扇状态: --");
    heaterLabel = new QLabel("加热器状态: --");
    humidifierLabel = new QLabel("加湿器状态: --");
    lightLabel = new QLabel("灯状态: --");
    // stepmotorLabel = new QLabel("电机状态: --");
    eggLabel = new QLabel("翻蛋状态: --");

    tempLabel = new QLabel("温度设定值:");
    humLabel = new QLabel("湿度设定值:");
    tempSpinBox = new QDoubleSpinBox;
    humSpinBox = new QDoubleSpinBox;
    tempSpinBox->setRange(0, 100);
    humSpinBox->setRange(0, 100);

    dayCounterLabel = new QLabel("当前孵蛋时长 -- ");
    QPushButton *startTimerButton = new QPushButton("开始计时");
    QPushButton *resetTimerButton = new QPushButton("重置计时");

    tipLabel = new QLabel("孵化提示：--");
    tipLabel->setWordWrap(true);        // 自动换行
    tipLabel->setMaximumWidth(200);     // 避免撑大窗口
    tipLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);

    useRecommendedCheckBox = new QCheckBox("使用推荐温湿度");
    settingSourceLabel = new QLabel("当前温湿度：--");

    eggTypeComboBox = new QComboBox;
    eggTypeComboBox->addItem("请选择蛋种");
    eggTypeComboBox->addItem("芦丁鸡蛋");
    eggTypeComboBox->addItem("鸡蛋");
    eggTypeComboBox->addItem("鹅蛋");

    autoFlipCheckBox = new QCheckBox("启用自动翻蛋");
    autoFlipIntervalSpinBox = new QSpinBox;
    autoFlipIntervalSpinBox->setRange(1, 24);
    autoFlipIntervalSpinBox->setSuffix(" 小时");
    autoFlipIntervalSpinBox->setValue(4);

    autoFlipAngleSpinBox = new QSpinBox;
    autoFlipAngleSpinBox->setRange(15, 360);
    autoFlipAngleSpinBox->setSuffix(" 度");
    autoFlipAngleSpinBox->setValue(45);

    // ------------ 布局部分 ------------

    // 顶部横向布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *topControlLayout = new QHBoxLayout;
    topControlLayout->addWidget(connectToIoTDA);
    topControlLayout->addWidget(disconnectToIoTDA);
    topControlLayout->addStretch();
    topControlLayout->addWidget(showLabel);
    mainLayout->addLayout(topControlLayout);

    // 左列：设置与控制
    QVBoxLayout *leftColumn = new QVBoxLayout;

    // 蛋种选择
    QGroupBox *eggTypeBox = new QGroupBox("孵化蛋种");
    QVBoxLayout *eggLayout = new QVBoxLayout;
    eggLayout->addWidget(eggTypeComboBox);
    eggLayout->addWidget(useRecommendedCheckBox);
    eggLayout->addWidget(settingSourceLabel);
    eggTypeBox->setLayout(eggLayout);
    leftColumn->addWidget(eggTypeBox);

    // 温湿度设定
    QGroupBox *tempHumBox = new QGroupBox("温湿度设置");
    QFormLayout *formLayout = new QFormLayout;
    formLayout->addRow("温度设定值：", tempSpinBox);
    formLayout->addRow("湿度设定值：", humSpinBox);
    tempHumBox->setLayout(formLayout);
    leftColumn->addWidget(tempHumBox);

    // 翻蛋设置
    QGroupBox *flipBox = new QGroupBox("翻蛋控制");
    QVBoxLayout *flipLayout = new QVBoxLayout;
    flipLayout->addWidget(autoFlipCheckBox);
    flipLayout->addWidget(new QLabel("翻蛋间隔："));
    flipLayout->addWidget(autoFlipIntervalSpinBox);
    flipLayout->addWidget(new QLabel("翻蛋角度："));
    flipLayout->addWidget(autoFlipAngleSpinBox);
    flipBox->setLayout(flipLayout);
    leftColumn->addWidget(flipBox);

    // 操作按钮区域
    QGroupBox *actionBox = new QGroupBox("操作");
    QVBoxLayout *actionLayout = new QVBoxLayout;
    actionLayout->addWidget(submitButton);
    actionLayout->addWidget(togglelightButton);
    actionLayout->addWidget(togglestepmotorButton);
    actionBox->setLayout(actionLayout);
    leftColumn->addWidget(actionBox);

    // 右列：状态与计时器
    QVBoxLayout *rightColumn = new QVBoxLayout;

    // 状态显示区域
    QGroupBox *statusBox = new QGroupBox("设备状态");
    QVBoxLayout *statusLayout = new QVBoxLayout;
    statusLayout->addWidget(temperatureLabel);
    statusLayout->addWidget(humidityLabel);
    statusLayout->addWidget(fanLabel);
    statusLayout->addWidget(heaterLabel);
    statusLayout->addWidget(humidifierLabel);
    statusLayout->addWidget(lightLabel);
    // statusLayout->addWidget(stepmotorLabel);
    statusLayout->addWidget(eggLabel);
    statusBox->setLayout(statusLayout);
    rightColumn->addWidget(statusBox);

    // 计时器区域
    QGroupBox *timerBox = new QGroupBox("孵化计时器");
    QVBoxLayout *timerLayout = new QVBoxLayout;
    timerLayout->addWidget(dayCounterLabel);
    QHBoxLayout *timerButtonLayout = new QHBoxLayout;
    timerButtonLayout->addWidget(startTimerButton);
    timerButtonLayout->addWidget(resetTimerButton);
    timerLayout->addLayout(timerButtonLayout);
    timerLayout->addWidget(tipLabel);
    timerBox->setLayout(timerLayout);
    rightColumn->addWidget(timerBox);

    // 整体左右布局合并
    QHBoxLayout *columnsLayout = new QHBoxLayout;
    columnsLayout->addLayout(leftColumn, 1);
    columnsLayout->addLayout(rightColumn, 1);
    mainLayout->addLayout(columnsLayout);

    // 设置主布局
    setLayout(mainLayout);

    myclient = new mymqttclient;

    connect(connectToIoTDA, &QPushButton::clicked, this, &Widget::clickConnectToIoTDA);
    connect(disconnectToIoTDA, &QPushButton::clicked, this, &Widget::clickDisConnectToIoTDA);
    //connect(subpushToIoTDA, &QPushButton::clicked, this, &Widget::clicksubpushToIoTDA);

    // // 新增：连接查询属性按钮和属性接收信号
    // connect(queryPropertiesBtn, &QPushButton::clicked, this, &Widget::clickQueryProperties);
    // connect(myclient, &mymqttclient::propertyReceived,
    //         this, &Widget::updateDeviceProperties);

    //新增：灯控制
    connect(togglelightButton, &QPushButton::clicked, this, &Widget::onTogglelightClicked);

    connect(togglestepmotorButton, &QPushButton::clicked, this, &Widget::onTogglestepmotorClicked);

    //新增，设置
    connect(submitButton, &QPushButton::clicked, this, &Widget::onSubmitTemperatureHumidity);

    //孵蛋时间记录
    QSettings settings("MyCompany", "MyApp");  // 可自定义
    if (settings.contains("start_time")) {
        startTime = settings.value("start_time").toDateTime();
        // 初始化lastFlipTime为startTime或读取
        if (settings.contains("last_flip_time")) {
            lastFlipTime = settings.value("last_flip_time").toDateTime();
        } else {
            lastFlipTime = startTime;
        }
    } else {
        lastFlipTime = QDateTime();
    }


    dayUpdateTimer = new QTimer(this);
    connect(dayUpdateTimer, &QTimer::timeout, this, &Widget::updateDayCounter);
    dayUpdateTimer->start(1000); // 每秒更新
    updateDayCounter();           // 启动时更新一次

    connect(startTimerButton, &QPushButton::clicked, this, &Widget::onStartTimerClicked);
    connect(resetTimerButton, &QPushButton::clicked, this, &Widget::onResetTimerClicked);

    connect(useRecommendedCheckBox, &QCheckBox::stateChanged, this, &Widget::onUseRecommendedChanged);

    connect(eggTypeComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Widget::onEggTypeChanged);


    autoFlipTimer = new QTimer(this);
    connect(autoFlipTimer, &QTimer::timeout, this, &Widget::onAutoFlipTimeout);

    // 启停控制
    connect(autoFlipCheckBox, &QCheckBox::stateChanged, this, [=](int state) {
        if (state == Qt::Checked) {
            int intervalHours = autoFlipIntervalSpinBox->value();
            autoFlipTimer->start(intervalHours * 10 * 1000);  // 小时 -> 毫秒
        } else {
            autoFlipTimer->stop();
        }
    });

    useRecommendedCheckBox->setChecked(true);           // 设置默认勾选
    eggTypeComboBox->setCurrentIndex(0);     // 设置默认选中项
    onEggTypeChanged();                      // 触发设置 currentEggType，并更新提示
    onUseRecommendedChanged(Qt::Checked);               // 手动触发逻辑，包括锁定spinbox和推荐赋值

    //改为自动查询属性
    queryTimer = new QTimer(this);
    connect(queryTimer, &QTimer::timeout, this, &Widget::clickQueryProperties);
    connect(myclient, &mymqttclient::propertyReceived,
            this, &Widget::updateDeviceProperties);

    queryTimer->start(5000);  // 每5000毫秒查询一次

    // 连接MQTT客户端的消息信号与槽函数


}

Widget::~Widget()
{
}

void Widget::clickConnectToIoTDA()
{
    resolveHostname(HOSTNAME);
    myclient->connectTOHuaWeiIOT(IoTDAIPAddress, 1883);
    showLabel->setText("已连接!");

}
void Widget::clickDisConnectToIoTDA()
{
    myclient->disConnectTOHuaWeiIOT();
    showLabel->setText("已断开!");
}
//这边是将设备消息进行上报
// void Widget::clicksubpushToIoTDA()
// {
//     QString content = inputLineEdit->text();
//     myclient->subPushTOHuaWeiIOT(content);
// }

//将主机名解析成IP地址
void Widget::resolveHostname(const QString &hostname)
{
    QHostInfo info = QHostInfo::fromName(hostname);
    foreach (const QHostAddress &address, info.addresses())
    {
        if (address.protocol() == QAbstractSocket::IPv4Protocol)
        {
            IoTDAIPAddress = address.toString();
            qDebug() << "IPv4 address:" << IoTDAIPAddress;
        } else if (address.protocol() == QAbstractSocket::IPv6Protocol)
        {
            qDebug() << "IPv6 address:" << address.toString();
        }
    }
}

// 新增：查询属性的槽函数
void Widget::clickQueryProperties()
{
    myclient->queryDeviceProperties();

}

// 新增：更新设备属性的槽函数
void Widget::updateDeviceProperties(double temperature, double humidity,bool fanState,bool heaterState,bool humidifierState,bool lightState)

{
    qDebug() << "更新温湿度：温度:" << temperature << "湿度:" << humidity<<"灯状态:" << lightState;
    temperatureLabel->setText(QString("温度: %1 °C").arg(temperature));
    humidityLabel->setText(QString("湿度: %1 %").arg(humidity));
    fanLabel->setText(QString("风扇状态: %1").arg(fanState ? "开启" : "关闭"));
    heaterLabel->setText(QString("加热器状态: %1").arg(heaterState ? "开启" : "关闭"));
    humidifierLabel->setText(QString("加湿器状态: %1").arg(humidifierState ? "开启" : "关闭"));
    lightLabel->setText(QString("灯状态: %1").arg(lightState ? "开启" : "关闭"));
    // stepmotorLabel->setText(QString("电机状态: %1").arg(stepmotorState ? "开启" : "停止"));

}

void Widget::onTogglelightClicked() {
    bool currentState = myclient->getCurrentlightState();
    bool newlightState = !currentState;

    qDebug() << "Current light State: " << currentState;  // 输出当前灯状态
    qDebug() << "New light State: " << newlightState;         // 输出新的灯状态

    myclient->updatelightState(newlightState);


    lightLabel->setText(QString("灯状态: %1").arg(newlightState ? "开启" : "关闭"));
}

void Widget::onTogglestepmotorClicked() {
    // bool currentState = myclient->getCurrentstepmotorState();
    // bool newstepmotorState = !currentState;

    int angle = autoFlipAngleSpinBox->value();


    // 手动翻蛋，重置自动翻蛋间隔计时
    lastFlipTime = QDateTime::currentDateTime();

    // qDebug() << "Current stepmotor State: " << currentState;  // 输出当前电机状态
    // qDebug() << "New stepmotor State: " << newstepmotorState;         // 输出新的电机状态

    // myclient->updatestepmotorState(newstepmotorState);
    myclient->updateStepMotorSteps(angle,1);


    // stepmotorLabel->setText(QString("电机状态: %1").arg(newstepmotorState ? "开启" : "停止"));
}

void Widget::onSubmitTemperatureHumidity()
{
    // 获取温湿度设定值
    double temp = tempSpinBox->value();
    double hum = humSpinBox->value();

    // 调用 mymqttclient 中的函数，更新温湿度限制
    myclient->updateTemperatureHumidityLimits(temp, hum);

    // 2. 获取翻蛋设置
    int intervalHours = autoFlipIntervalSpinBox->value();
    int angle = autoFlipAngleSpinBox->value();


    // 重启自动翻蛋计时器
    if (autoFlipCheckBox->isChecked()) {
        autoFlipTimer->stop();  // ← 新增，防止多次 start 累加触发
        autoFlipTimer->start(intervalHours * 10 * 1000);
        qDebug() << "应用设置，自动翻蛋触发";

    } else {
        autoFlipTimer->stop();
    }

    // 3. 更新提示标签
    if (autoFlipCheckBox->isChecked()){
        eggLabel->setText(
            QString("翻蛋设置为自动模式")
                .arg(intervalHours)
                .arg(angle)
            );
    }
    else{
        eggLabel->setText(
            QString("翻蛋设置为手动模式")
                .arg(intervalHours)
                .arg(angle)
            );
    }

    // 更新来源标签
    if (!useRecommendedCheckBox->isChecked()) {
        settingSourceLabel->setText("当前温湿度：用户自定义");
    }


}

void Widget::updateDayCounter()
{
    if (startTime.isValid()) {
        qint64 seconds = startTime.secsTo(QDateTime::currentDateTime());

        int days = seconds / (24 * 3600);
        int hours = (seconds % (24 * 3600)) / 3600;
        int minutes = (seconds % 3600) / 60;
        //int secs = seconds % 60;

        dayCounterLabel->setText(
            QString("当前已孵化 %1 天 %2 小时 %3 分")
                .arg(days)
                .arg(hours)
                .arg(minutes)

            );
        updateTodayHatchTip(days + 1);
    } else {
        dayCounterLabel->setText("计时未开始");
        tipLabel->setText("🎯 今日孵化提示：计时未开始");
    }
}


void Widget::onStartTimerClicked()
{
    startTime = QDateTime::currentDateTime();
    lastFlipTime = startTime;  // 初始化翻蛋时间也为现在
    flipDirectionToggle = true;
    QSettings settings("MyCompany", "MyApp");
    settings.setValue("start_time", startTime);
    settings.setValue("last_flip_time", lastFlipTime);
    updateDayCounter();
}

void Widget::onResetTimerClicked()
{
    startTime = QDateTime(); // 清空
    QSettings settings("MyCompany", "MyApp");
    settings.remove("start_time");
    settings.remove("last_flip_time");
    dayCounterLabel->setText("计时已重置");
    updateDayCounter();
}

void Widget::updateTodayHatchTip(int day)
{
    QString tip;


    double recTemp = 0.0;
    double recHum = 0.0;

    if (currentEggType == "芦丁鸡蛋") {
        if (day >= 1 && day <= 5) {
            tip = "初期阶段（芦丁鸡）：温度 37.8℃，湿度 55%。每天翻蛋至少 3 次。";
            recTemp = 37.8; recHum = 55;
        } else if (day >= 6 && day <= 10) {
            tip = "中期阶段：温度 37.7℃，湿度 50%。注意通风。";
            recTemp = 37.7; recHum = 50;
        } else if (day >= 11 && day <= 14) {
            tip = "后期阶段：温度 37.5℃，湿度 60%。继续翻蛋，防止粘壳。";
            recTemp = 37.5; recHum = 60;
        } else if (day >= 15 && day <= 17) {
            tip = "出壳准备：停止翻蛋，湿度提升到 70%。保持安静。";
            recTemp = 37.5; recHum = 70;
        }
    } else if (currentEggType == "鸡蛋") {
        if (day >= 1 && day <= 7) {
            tip = "鸡蛋前期：温度 38℃，湿度 60%。每天翻蛋至少 4 次。";
            recTemp = 38.0; recHum = 60;
        } else if (day >= 8 && day <= 14) {
            tip = "鸡蛋中期：温度 37.8℃，湿度 55%。加强通风。";
            recTemp = 37.8; recHum = 55;
        } else if (day >= 15 && day <= 21) {
            tip = "鸡蛋后期：停止翻蛋，湿度提升到 65%。准备出壳。";
            recTemp = 37.5; recHum = 65;
        }
    }
    else if (currentEggType == "鹅蛋") {
        if (day >= 1 && day <= 10) {
            tip = "初期阶段（鹅蛋）：温度 37.8℃，湿度 60%。每天翻蛋 4～6 次，注意水盘加湿。";
            recTemp = 37.8; recHum = 60;
        } else if (day >= 11 && day <= 20) {
            tip = "中期阶段：温度 37.6℃，湿度 55%。适度通风，持续翻蛋防止粘壳。";
            recTemp = 37.6; recHum = 55;
        } else if (day >= 21 && day <= 28) {
            tip = "后期阶段：温度 37.5℃，湿度 65%。保持稳定环境，翻蛋继续进行。";
            recTemp = 37.5; recHum = 65;
        } else if (day >= 29 && day <= 31) {
            tip = "出壳准备：温度 37.3℃，湿度 75%。停止翻蛋，适当喷水增湿。";
            recTemp = 37.3; recHum = 75;
        }
    }

    tipLabel->setText("🎯 今日孵化提示:\n" + tip);

    if (useRecommendedCheckBox->isChecked()){
        settingSourceLabel->setText("当前温湿度：来自系统推荐");
        // 自动设置温湿度 spinbox
        tempSpinBox->setValue(recTemp);
        humSpinBox->setValue(recHum);


    }
    else
        settingSourceLabel->setText("当前温湿度：用户自定义");
}

void Widget::onUseRecommendedChanged(int state)
{
    bool useRecommended = (state == Qt::Checked);

    // 锁定或解锁输入框
    tempSpinBox->setEnabled(!useRecommended);
    humSpinBox->setEnabled(!useRecommended);

    // 如果勾选推荐，就更新推荐值
    if (useRecommended) {
        if (eggTypeComboBox->currentIndex() == 0) {
            if (tipLabel->text().isEmpty()) {
                tipLabel->setText("🎯 当前勾选了推荐温湿度，但尚未选择蛋种。请先选择！");
                qDebug() << "tipLabel set from onUseRecommendedChanged";

            }
            settingSourceLabel->setText("当前温湿度：--");
            return;
        }


        if (startTime.isValid()) {
            updateDayCounter(); // 正常流程
        } else {
            updateTodayHatchTip(1); // fallback
        }
    }
}

void Widget::onEggTypeChanged() {
    currentEggType = eggTypeComboBox->currentText();
    // qDebug() << "Current comboBox ptr:" << eggTypeComboBox;
    // qDebug() << "Current text:" << eggTypeComboBox->currentText();
    if (currentEggType == "请选择蛋种") {
        tipLabel->setText("🎯 今日孵化提示：请选择孵化蛋种后才能获取推荐设置");
        qDebug() << "tipLabel set from onEggTypeChanged";
        tempSpinBox->setEnabled(true);
        humSpinBox->setEnabled(true);
        settingSourceLabel->setText("当前温湿度：用户自定义");
        return; // 不更新推荐内容
    }
    updateDayCounter(); // 切换蛋种后立即更新提示
}


void Widget::onAutoFlipTimeout()
{
    if (!lastFlipTime.isValid()) {
        lastFlipTime = QDateTime::currentDateTime();
        return;
    }

    QDateTime now = QDateTime::currentDateTime();
    int intervalHours = autoFlipIntervalSpinBox->value();

    qint64 elapsedSecs = lastFlipTime.secsTo(now);

    if (elapsedSecs < 10 ) {
        // 间隔未到，不执行翻蛋
        qDebug() << "自动翻蛋未触发: elapsedSecs=" << elapsedSecs;
        return;
    }

    qDebug() << "自动翻蛋触发: elapsedSecs=" << elapsedSecs;

    // 执行翻蛋动作
    int angle = autoFlipAngleSpinBox->value();
    myclient->updateStepMotorSteps(angle,1);

    lastFlipTime = now;

    // 持久化lastFlipTime
    QSettings settings("MyCompany", "MyApp");
    settings.setValue("last_flip_time", lastFlipTime);
}

