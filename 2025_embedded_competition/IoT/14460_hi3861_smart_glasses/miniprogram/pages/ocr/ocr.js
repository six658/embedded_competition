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
      iconPath: '/images/marker.png',
      width: 30,
      height: 30
    }],
    displayText: ''    // 解析结果文本
  },

  // UDP Socket实例
  udpSocket: null,

  onLoad() {
    this.initUDP();
  },

  // 初始化UDP连接
  initUDP() {
    this.udpSocket = wx.createUDPSocket();
    this.udpSocket.bind();

    // 监听数据接收
    this.udpSocket.onMessage((res) => {
      const rawData = this.decodeGBK(res.message);
      this.parseHi3861Data(rawData);
    });

    // 错误处理
    this.udpSocket.onError((err) => {
      console.error('UDP错误:', err);
      wx.showToast({ title: '通信故障', icon: 'none' });
    });
  },

  // 解析Hi3861数据包
  parseHi3861Data(rawData) {
    try {
      // 示例数据："4807.038,0,01131.000,0,\n"
      const dataArr = rawData.trim().split(',');
      if (dataArr.length !== 5) throw new Error('数据格式错误');

      // 1. 解析纬度
      const latStr = dataArr[0];
      const latDeg = parseFloat(latStr.substring(0, 2));
      const latMin = parseFloat(latStr.substring(2));
      let latitude = latDeg + latMin / 60;
      if (dataArr[1] === '1') latitude = -latitude; // 南纬

      // 2. 解析经度
      const lonStr = dataArr[2];
      const lonDeg = parseFloat(lonStr.substring(0, 3));
      const lonMin = parseFloat(lonStr.substring(3));
      let longitude = lonDeg + lonMin / 60;
      if (dataArr[3] === '1') longitude = -longitude; // 西经

      // 更新数据
      this.setData({
        rawData: rawData,
        latitude: latitude,
        longitude: longitude,
        markers: [{
          latitude,
          longitude,
          iconPath: '/images/marker.png',
          width: 30,
          height: 30
        }],
        displayText: `纬度：${latitude.toFixed(6)}°\n经度：${longitude.toFixed(6)}°`
      });

    } catch (err) {
      console.error('解析失败:', err);
      wx.showToast({ title: '数据解析错误', icon: 'none' });
    }
  },

  // GBK解码（根据硬件编码调整）
  decodeGBK(buffer) {
    const decoder = new TextDecoder('gbk');
    return decoder.decode(new Uint8Array(buffer));
  },

  onUnload() {
    this.udpSocket.close();
  }
});