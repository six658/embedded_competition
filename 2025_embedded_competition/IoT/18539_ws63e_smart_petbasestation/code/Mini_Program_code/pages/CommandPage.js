Page({
  data: {
    result: '请选择一个命令操作',
    ledStatus: false,
    pumpStatus: false,
    feedingFlash: false,
    autoFeed: true,
    guardianMode: false,       // 守护模式状态
    ledon: "ledon",
    ledoff: "ledoff",
    ledStateValue: "ledoff",
    showInput: false,
    maxInput: '',
    buzzerActive: false
  },

  onLoad() {
    console.log("命令页面加载成功");
  },

  onShow() {
    // 每次进入页面同步缓存中的守护模式状态
    const guardianMode = wx.getStorageSync('guardianMode') || false;
    this.setData({ guardianMode });
  },

  goBack() {
    wx.navigateBack();
  },

  turnOnLED() {
    this.sendStandardCommand("Sensor", "LED_State", { cmd: true });
    this.setData({ ledStatus: true, feedingFlash: true });
  },

  turnOffLED() {
    this.sendStandardCommand("Sensor", "LED_State", { cmd: false });
    this.setData({ ledStatus: false, feedingFlash: false });
  },

  turnOnRealLED() {
    this.sendStandardCommand("Sensor", "led", { led: this.data.ledon });
    this.setData({ ledStateValue: this.data.ledon });
  },

  turnOffRealLED() {
    this.sendStandardCommand("Sensor", "led", { led: this.data.ledoff });
    this.setData({ ledStateValue: this.data.ledoff });
  },

  sendPumpOn() {
    this.sendStandardCommand("Sensor", "pump", { pumpon: "pumpon" });
    this.setData({ pumpStatus: true });
  },

  sendPumpOff() {
    this.sendStandardCommand("Sensor", "pump", { pumpoff: "pumpoff" });
    this.setData({ pumpStatus: false });
  },

  feedOnce() {
    const that = this;
    this.sendStandardCommand("Sensor", "LED_State", { cmd: true });
    that.setData({ ledStatus: true, feedingFlash: true });
    setTimeout(() => {
      that.sendStandardCommand("Sensor", "LED_State", { cmd: false });
      that.setData({ ledStatus: false, feedingFlash: false });
    }, 2000);
  },

  setDailyAmount() {
    this.setData({
      showInput: true,
      maxInput: ''
    });
  },

  onInputMaxAmount(e) {
    this.setData({
      maxInput: e.detail.value
    });
  },

  confirmMaxAmount() {
    const value = this.data.maxInput.trim();
    if (!/^\d+$/.test(value)) {
      wx.showToast({
        title: '请输入有效数字',
        icon: 'none'
      });
      return;
    }
    const param = `max_${value}`;
    this.sendStandardCommand("Sensor", "max", { max: param });
    this.setData({
      showInput: false,
      result: `已设置每日进食上限为 ${value}g`
    });
  },

  setAutoFeedMode() {
    this.sendStandardCommand("Sensor", "pump", { mode_auto: "mode_auto" });
    this.setData({ autoFeed: true });
  },

  setManualFeedMode() {
    wx.setStorageSync('guardianMode', false);  // 手动模式关闭守护模式缓存
    this.sendStandardCommand("Sensor", "pump", { mode_manual: "mode_manual" });
    this.sendStandardCommand("Sensor", "pump", { pumpoff: "pumpoff" });
    this.sendStandardCommand("Sensor", "LED_State", { cmd: false });
    this.setData({
      autoFeed: false,
      pumpStatus: false,
      ledStatus: false,
      feedingFlash: false,
      guardianMode: false // 同步状态
    });
  },

  toggleGuardian() {
    const newState = !this.data.guardianMode;
    this.setData({ guardianMode: newState });
    wx.setStorageSync('guardianMode', newState); // 本地保存
    this.setData({
      result: newState ? '守护模式已开启' : '守护模式已关闭'
    });
  },

  turnOnBuzzer() {
    this.sendStandardCommand("Sensor", "buzzer", { buzzer: "buzzeron" });
    this.setData({ buzzerActive: true });
  },

  turnOffBuzzer() {
    this.sendStandardCommand("Sensor", "buzzer", { buzzer: "buzzeroff" });
    this.setData({ buzzerActive: false });
  },

  sendStandardCommand(service_id, command_name, paras) {
    console.log("开始下发命令...");
    const that = this;
    const token = wx.getStorageSync('token');

    wx.request({
      url: 'https://ba2ba719dd.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8b5804922f9742f990084aeae2da166f/devices/68172fd384adf27cda554cfa_147852369/commands',
      data: JSON.stringify({
        service_id: service_id,
        command_name: command_name,
        paras: paras
      }),
      method: 'POST',
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': token
      },
      success(res) {
        console.log(`${command_name} 命令下发成功`);
        that.setData({
          result: `${command_name} 命令下发成功`
        });
      },
      fail() {
        console.log(`${command_name} 命令下发失败`);
        that.setData({
          result: `${command_name} 命令失败，请检查 token`
        });
      },
      complete() {
        console.log(`${command_name} 命令下发完成`);
      }
    });
  }
});
