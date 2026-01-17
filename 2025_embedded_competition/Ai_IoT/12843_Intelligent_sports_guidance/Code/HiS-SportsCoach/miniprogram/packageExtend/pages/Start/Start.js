// packageExtend/pages/Start/Start.js
const app = getApp();
const udp = app.globalData.udpSocket;

Page({
  data: {
    inputIp: '172.20.10.6',
    inputPort: '5566',
    count: '0',
    countNum: '0',
    percentage: '0',
    message: '错误统计：\n',
    extraLines: ['错误统计：'],
    receiveFlag: false,
    sendMsgFlag: false,
    currentSportIndex: 0, // 当前正在进行的运动索引
    isTraining: false,    // 训练是否正在进行
    trainingCompleted: false, // 所有训练是否完成
    selectedValues: []    // 存储运动数据
  },

  onLoad(options) {
    this.setData({ theme: wx.getSystemInfoSync().theme || 'light' });

    if (wx.onThemeChange) {
      wx.onThemeChange(({ theme }) => {
        this.setData({ theme });
      });
    }

    if (options.data) {
      const selectedValues = JSON.parse(decodeURIComponent(options.data));
      console.log('接收到的数据:', selectedValues);
      
      // 添加运动类型索引（根据array中的位置）
      const sportTypes = ['无','侧平举', '站姿上举', '深蹲', '俯卧撑', '仰卧起坐', '臀桥', '开合跳', '高抬腿', '登山跑', '箭步跳', '波比跳', '马步蹲', '平板支撑', '侧平板支撑'];
      
      const processedValues = selectedValues.map(item => {
        const sportIndex = sportTypes.indexOf(item.value);
        return {
          ...item,
          sportIndex: sportIndex > 0 ? sportIndex : 1 // 确保有有效的索引
        };
      });
      
      this.setData({ 
        selectedValues: processedValues,
        countNum: processedValues.length > 0 ? processedValues[0].sliderValue : 100
      });
    }

    this._msgCallback = (res) => {
      console.log('收到消息', res);
      const unit8Arr = new Uint8Array(res.message);
      const encodedString = String.fromCharCode.apply(null, unit8Arr);
      const decodedString = decodeURIComponent(escape(encodedString));
      
      this.processMessage(decodedString);
    };

    this._listeningCallback = (res) => {
      console.log('UDP监听状态', res);
    };

    udp.onMessage(this._msgCallback);
    udp.onListening(this._listeningCallback);
  },
  
  // 开始训练
  startTraining() {
    if (this.data.selectedValues.length === 0) {
      wx.showToast({
        title: '没有可训练的项目',
        icon: 'none'
      });
      return;
    }
    
    this.setData({
      isTraining: true,
      currentSportIndex: 0,
      count: '0',
      percentage: 0,
      trainingCompleted: false
    });
    
    // 发送第一个运动的指令
    this.sendCurrentSportCommands();
  },
  
  // 发送当前运动的指令
  sendCurrentSportCommands() {
    if (this.data.currentSportIndex >= this.data.selectedValues.length) {
      this.setData({ trainingCompleted: true });
      wx.showToast({
        title: '所有训练已完成!',
        icon: 'success'
      });
      return;
    }
    
    const currentSport = this.data.selectedValues[this.data.currentSportIndex];
    
    // 根据索引位数决定格式
    let sportCommand;
    if (currentSport.sportIndex < 10) {
      // 一位数索引：添加空格
      sportCommand = `Sports: ${currentSport.sportIndex}`;
    } else {
      // 两位数索引：直接连接
      sportCommand = `Sports:${currentSport.sportIndex}`;
    }

    // 发送运动类型指令
    this.sendCommand(sportCommand);
    
    // 延迟后发送强度指令
    setTimeout(() => {
      this.sendCommand(`Number:${currentSport.sliderValue}`);
      this.setData({
        countNum: currentSport.sliderValue
      });
    }, 200);
  },
  
  // 发送单个指令
  sendCommand(cmd) {
    udp.send({
      address: this.data.inputIp,
      port: this.data.inputPort,
      message: cmd,
    });
  },
  
  // 处理接收到的消息
  processMessage(msg) {
    // 处理消息的核心逻辑
    if (msg === 'RS') {
      this.setData({
        receiveFlag: true,
        sendMsgFlag: true
      });
    } else if (this.isNumeric(msg)) {
      const currentCount = parseInt(msg);
      const currentMax = parseInt(this.data.countNum);
      const percentage = currentCount / currentMax;
      
      this.setData({
        count: msg,
        percentage: percentage
      });
      
      // 如果进度完成，切换到下一个运动
      if (percentage >= 1) {
        this.nextSport();
      }
    } else {
      const newLines = [...this.data.extraLines, `${msg}`];
      this.setData({
        extraLines: newLines,
        message: newLines.join('\n')
      });
    }
  },
  
  // 切换到下一个运动
  nextSport() {
    // 延迟1秒后切换到下一个运动
    setTimeout(() => {
      const nextIndex = this.data.currentSportIndex + 1;
      
      this.setData({
        currentSportIndex: nextIndex,
        count: '0',
        percentage: 0
      });
      
      // 发送下一个运动的指令
      this.sendCurrentSportCommands();
    }, 1000);
  },
  
  // 检查是否为数字
  isNumeric(str) {
    if (typeof str !== 'string') return false;
    return /^-?\d+(?:\.\d+)?$/.test(str.trim());
  },

  onUnload() {
    this.setData({ 
      receiveFlag: false, 
      sendMsgFlag: false,
      isTraining: false
    });

    if (udp) {
      udp.offMessage(this._msgCallback);
      udp.offListening(this._listeningCallback);
    }
  }
});