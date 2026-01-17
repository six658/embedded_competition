// packageComponent/pages/sports12/sports12.js
const app = getApp();
const udp = app.globalData.udpSocket;

Page({
  data: {
    inputIp: '172.20.10.6',
    inputPort: '5566',
    sendMsgbuff: 'Sports:12',
    sendMsgbuff2: 'Number:',
    count: '0',
    countNum: '60',
    percentage: '0',
    messageBuff: '',
    message: '错误统计：\n',
    extraLines: ['错误统计：'], // 移到 data 中
    receiveFlag: false, // 移到 data 中
    sendMsgFlag: false  // 移到 data 中
  },

  // ... 其他方法保持不变 ...

  onLoad(options) {
    this.setData({ theme: wx.getSystemInfoSync().theme || 'light' });

    if (wx.onThemeChange) {
      wx.onThemeChange(({ theme }) => {
        this.setData({ theme });
      });
    }

    // 使用箭头函数保持 this 指向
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
  
  // 新增消息处理方法
  processMessage(msg) {
    // 处理消息的核心逻辑
    if (msg === 'RS') {
      this.setData({
        receiveFlag: true,
        sendMsgFlag: true
      });
    } else if (this.isNumeric(msg)) {
      this.setData({
        count: msg,
        percentage: (+msg) / (+this.data.countNum)
      });
    } else {
      const newLines = [...this.data.extraLines, msg];
      this.setData({
        extraLines: newLines,
        message: newLines.join('\n')
      });
    }
  },

  SendMsg() {
    this.setData({ receiveFlag: false });
    
    // 在消息中添加页面标识
    const messageWithId = this.data.sendMsgbuff;
    
    udp.send({
      address: this.data.inputIp,
      port: this.data.inputPort,
      message: messageWithId,
    });

    // 清除已有定时器
    if (this._timeout) clearTimeout(this._timeout);
    
    this._timeout = setTimeout(() => {
      if (!this.data.receiveFlag) {
        wx.showToast({ title: '发送失败' });
      }
    }, 300);
  },
  
  // 修改为使用 this.data 中的状态
  isNumeric(str) {
    if (typeof str !== 'string') return false;
    // 匹配整数/小数/负数
    return /^-?\d+(?:\.\d+)?$/.test(str.trim());
  },

  onUnload() {
    // 清理页面专属状态
    this.setData({ receiveFlag: false, sendMsgFlag: false });

    if (udp) {
      udp.offMessage(this._msgCallback);
      udp.offListening(this._listeningCallback);
    }
  }
});