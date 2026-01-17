// pages/gps/gps.js
// pages/gps/gps.js
Page({
  data: {
    rawData: '',       // 原始数据包
    latitude: 39.90923,// 纬度（默认北京）
    longitude: 116.397428,// 经度
    markers: [{
      id: 0,
      latitude: 39.90923,
      longitude: 116.397428,
      iconPath: '',
      width: 30,
      height: 30
    }],
    displayText: '',   // 解析结果文本
    targetIP: '192.168.1.100', // 目标设备IP
    targetPort: 8888,         // 目标端口
    connected: false          // 连接状态
  },

  // UDP Socket实例
  udpSocket: null,

  onLoad() {
    this.initUDP();
  },

  // 初始化UDP连接
  initUDP() {
    try {
      this.udpSocket = wx.createUDPSocket();
      this.udpSocket.bind(8000);
      
      
      this.udpSocket.onMessage((res) => {
        this.setData({ connected: true });
        
        try {
          
          let rawData;
          try {
            rawData = this.decodeGBK(res.message);
          } catch (e) {
            rawData = this.decodeUTF8(res.message);
          }
          
          this.parseHi3861Data(rawData);
        } catch (err) {
          console.error('数据处理错误:', err);
          this.setData({
            rawData: '无效数据',
            displayText: `数据处理错误: ${err.message}`
          });
        }
      });

      
      this.udpSocket.onError((err) => {
        console.error('UDP通信错误:', err);
        wx.showToast({ title: `通信故障: ${err.errMsg}`, icon: 'none' });
        this.setData({ connected: false });
      });
      
     
      this.udpSocket.onClose(() => {
        console.log('UDP连接已关闭');
        this.setData({ connected: false });
      });
      
    } catch (initErr) {
      console.error('UDP初始化失败:', initErr);
      wx.showToast({ 
        title: `UDP初始化失败: ${initErr.message}`, 
        icon: 'none',
        duration: 5000
      });
    }
  },

  // 解析Hi3861数据包
  parseHi3861Data(rawData) {
    try {
      // 示例数据格式: "48,7,0,38,N,11,31,E"
      const dataArr = rawData.split(',');
      
      // 验证数据格式
      if (dataArr.length < 8) {
        throw new Error(`数据字段不足 (${dataArr.length}/8) 数据: ${rawData}`);
      }
      
      // 1. 解析纬度
      const latDeg = parseFloat(dataArr[0]) || 0;         // 纬度度数
      const latMinInt = parseFloat(dataArr[1]) || 0;      // 纬度分整数部分
      const latMinFracHigh = parseFloat(dataArr[2]) || 0; // 纬度分小数十位
      const latMinFracLow = parseFloat(dataArr[3]) || 0;  // 纬度分小数个位
      const latDir = dataArr[4];                          // 纬度方向
      
      // 组合纬度分的小数部分 (十位 + 个位)
      const latMinFraction = (latMinFracHigh * 10 + latMinFracLow) / 1000;
      const latitude = latDeg + (latMinInt + latMinFraction) / 60;
      const finalLatitude = (latDir === 'S') ? -latitude : latitude;
      
      // 2. 解析经度
      const lonDeg = parseFloat(dataArr[5]) || 0;         // 经度度数
      const lonMinInt = parseFloat(dataArr[6]) || 0;      // 经度分整数部分
      const lonDir = dataArr[7];                          // 经度方向
      
      // 经度分没有小数部分
      const longitude = lonDeg + lonMinInt / 60;
      const finalLongitude = (lonDir === 'W') ? -longitude : longitude;
      
      // 3. 更新数据
      this.setData({
        rawData: rawData,
        latitude: finalLatitude,
        longitude: finalLongitude,
        markers: [{
          id: Date.now(),
          latitude: finalLatitude,
          longitude: finalLongitude,
          iconPath: '',
          width: 30,
          height: 30,
          callout: {
            content: `纬度: ${finalLatitude.toFixed(6)}\n经度: ${finalLongitude.toFixed(6)}`,
            color: '#6A1B9A',
            borderRadius: 4,
            padding: 5,
            display: 'ALWAYS'
          }
        }],
        displayText: `纬度: ${finalLatitude.toFixed(6)}° (${latDir})\n` +
                     `经度: ${finalLongitude.toFixed(6)}° (${lonDir})\n` +
                     `原始数据: ${rawData}`
      });

      // 4. 更新地图位置
      this.mapCtx = this.mapCtx || wx.createMapContext('map');
      this.mapCtx.moveToLocation({
        latitude: finalLatitude,
        longitude: finalLongitude
      });
      
    } catch (err) {
      console.error('解析失败:', err);
      wx.showToast({ 
        title: `解析错误: ${err.message}`,
        icon: 'none',
        duration: 3000
      });
      
      this.setData({
        displayText: `解析错误: ${err.message}\n原始数据: ${rawData}`
      });
    }
  },

  // GBK解码
  decodeGBK(buffer) {
    try {
      // 尝试使用TextDecoder
      if (typeof TextDecoder !== 'undefined') {
        return new TextDecoder('gbk').decode(new Uint8Array(buffer));
      }
      
      // 回退方案：简单处理ASCII字符
      const uintArray = new Uint8Array(buffer);
      let str = '';
      for (let i = 0; i < uintArray.length; i++) {
        str += String.fromCharCode(uintArray[i]);
      }
      return str;
    } catch (e) {
      console.warn('GBK解码失败，使用原始二进制:', e);
      return buffer;
    }
  },
  
  // UTF-8解码
  decodeUTF8(buffer) {
    try {
      // 尝试使用TextDecoder
      if (typeof TextDecoder !== 'undefined') {
        return new TextDecoder('utf-8').decode(new Uint8Array(buffer));
      }
      
      // 回退方案：简单处理ASCII字符
      const uintArray = new Uint8Array(buffer);
      let str = '';
      for (let i = 0; i < uintArray.length; i++) {
        str += String.fromCharCode(uintArray[i]);
      }
      return str;
    } catch (e) {
      console.warn('UTF-8解码失败，使用原始二进制:', e);
      return buffer;
    }
  },

  // 手动重连
  reconnect() {
    if (this.udpSocket) {
      this.udpSocket.close();
    }
    this.initUDP();
    wx.showToast({ title: '重新连接中...', icon: 'loading' });
  },

  // 更新设备地址
  updateDeviceAddress(e) {
    this.setData({
      targetIP: e.detail.value.ip,
      targetPort: parseInt(e.detail.value.port)
    });
    this.reconnect();
  },

  onUnload() {
    if (this.udpSocket) {
      this.udpSocket.close();
    }
  }
});