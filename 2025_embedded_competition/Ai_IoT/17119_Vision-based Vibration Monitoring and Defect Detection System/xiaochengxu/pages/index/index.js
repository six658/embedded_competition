const app = getApp();

Page({
  data: {
    temperature: '',
    amp: '',
    current: '',
    tempData: [],
    ampData: [],
    currentData: [],
    maxPoints: 20,
    canvasWidth: 350,
    canvasHeight: 120
  },

  // 工具函数：安全推入并维持长度
  pushWithLimit(arr, value, max) {
    arr.push(value);
    if (arr.length > max) arr.shift();
  },

  // 通用折线绘制
  _drawLine(canvasId, data, color, label) {
    const w = this.data.canvasWidth, h = this.data.canvasHeight;
    const ctx = wx.createCanvasContext(canvasId, this);
    ctx.clearRect(0, 0, w, h);
    if (!data.length) return ctx.draw();

    // 坐标轴
    ctx.setStrokeStyle('#888');
    ctx.setLineWidth(1);
    ctx.beginPath();
    ctx.moveTo(30, 10);
    ctx.lineTo(30, h - 20);
    ctx.lineTo(w - 10, h - 20);
    ctx.stroke();

    let max = Math.max(...data), min = Math.min(...data);
    if (max === min) { max += 1; min -= 1; }
    const stepX = (w - 45) / (this.data.maxPoints - 1);
    const yRange = max - min;

    // 折线
    ctx.setStrokeStyle(color);
    ctx.setLineWidth(2);
    ctx.beginPath();
    data.forEach((v, i) => {
      let x = 30 + i * stepX;
      let y = h - 20 - ((v - min) / yRange) * (h - 40);
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    });
    ctx.stroke();

    // 数据点
    ctx.setFillStyle(color);
    data.forEach((v, i) => {
      let x = 30 + i * stepX;
      let y = h - 20 - ((v - min) / yRange) * (h - 40);
      ctx.beginPath();
      ctx.arc(x, y, 3, 0, 2 * Math.PI);
      ctx.fill();
    });

    // 横坐标标签
    ctx.setFontSize(10);
    ctx.setFillStyle('#bbb');
    data.forEach((v, i) => {
      let x = 30 + i * stepX;
      ctx.fillText(i + 1, x - 4, h - 5);
    });

    // 纵坐标标签
    ctx.setFillStyle('#aaa');
    ctx.fillText(max.toFixed(1), 2, 20);
    ctx.fillText(min.toFixed(1), 2, h - 25);

    // 标题
    ctx.setFontSize(12);
    ctx.setFillStyle(color);
    ctx.fillText(label, w - 50, 22);
    ctx.draw();
  },

  drawTempLine() {
    this._drawLine('tempLine', this.data.tempData, '#FF7F50', '温度');
  },
  drawAmpLine() {
    this._drawLine('ampLine', this.data.ampData, '#1E90FF', '振幅');
  },
  drawCurrentLine() {
    this._drawLine('currentLine', this.data.currentData, '#32CD32', '电流');
  },

  refreshDevice() {
    wx.request({
      url: 'https://23b1cdcc2d.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/dc954c119af146d29aeb62bfea7f83ae/devices/6853e8b932771f177b43b1f0_Modest_3861/shadow',
      method: 'GET',
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': 'MIINtgYJKoZIhvcNAQcCoIINpzCCDaMCAQExDTALBglghkgBZQMEAgEwggvIBgkqhkiG9w0BBwGgggu5BIILtXsidG9rZW4iOnsiZXhwaXJlc19hdCI6IjIwMjUtMDctMTBUMDE6MTM6MTcuMDI5MDAwWiIsIm1ldGhvZHMiOlsicGFzc3dvcmQiXSwiZG9tYWluIjp7Im5hbWUiOiJoaWRfLTBtY3d0cWdjbTNnMTNkIiwiaWQiOiJiZGM0MDI5ZGIwNzY0MjA1OTNiNGJkOTFmMGRmZGNkZiJ9LCJyb2xlcyI6W3sibmFtZSI6InRlX2FkbWluIiwiaWQiOiIwIn0seyJuYW1lIjoic2VjdV9hZG1pbiIsImlkIjoiMCJ9LHsibmFtZSI6InRlX2FnZW5jeSIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2NzYnNfcmVwX2FjY2VsZXJhdGlvbiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2Vjc19kaXNrQWNjIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZHNzX21vbnRoIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfb2JzX2RlZXBfYXJjaGl2ZSIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2FfY24tc291dGgtNGMiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9kZWNfbW9udGhfdXNlciIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2Nicl9zZWxsb3V0IiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZWNzX29sZF9yZW91cmNlIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZXZzX1JveWFsdHkiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF93ZWxpbmticmlkZ2VfZW5kcG9pbnRfYnV5IiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfY2JyX2ZpbGUiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9kbXMtcm9ja2V0bXE1LWJhc2ljIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZG1zLWthZmthMyIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX29ic19kZWNfbW9udGgiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9jc2JzX3Jlc3RvcmUiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9jYnJfdm13YXJlIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfaWRtZV9tYm1fZm91bmRhdGlvbiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2Vjc19jNmEiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9tdWx0aV9iaW5kIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfc21uX2NhbGxub3RpZnkiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9hX2FwLXNvdXRoZWFzdC0zZCIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2NzYnNfcHJvZ3Jlc3NiYXIiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9jZXNfcmVzb3VyY2Vncm91cF90YWciLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9lY3Nfb2ZmbGluZV9hYzciLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9ldnNfcmV0eXBlIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfa29vbWFwIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZXZzX2Vzc2QyIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZG1zLWFtcXAtYmFzaWMiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9ldnNfcG9vbF9jYSIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2FfY24tc291dGh3ZXN0LTJiIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfaHdjcGgiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9lY3Nfb2ZmbGluZV9kaXNrXzQiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9od2RldiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX3Ntbl93ZWxpbmtyZWQiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9odl92ZW5kb3IiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9hX2NuLW5vcnRoLTRlIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfYV9jbi1ub3J0aC00ZCIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2Vjc19oZWNzX3giLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9jYnJfZmlsZXNfYmFja3VwIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZWNzX2FjNyIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2VwcyIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2NzYnNfcmVzdG9yZV9hbGwiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9hX2NuLW5vcnRoLTRmIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfb3BfZ2F0ZWRfcm91bmR0YWJsZSIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2V2c19leHQiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9wZnNfZGVlcF9hcmNoaXZlIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfYV9hcC1zb3V0aGVhc3QtMWUiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9hX3J1LW1vc2Nvdy0xYiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2FfYXAtc291dGhlYXN0LTFkIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfYXBwc3RhZ2UiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9hX2FwLXNvdXRoZWFzdC0xZiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX3Ntbl9hcHBsaWNhdGlvbiIsImlkIjoiMCJ9LHsibmFtZSI6Im9wX2dhdGVkX2V2c19jb2xkIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfcmRzX2NhIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZWNzX2dwdV9nNXIiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9vcF9nYXRlZF9tZXNzYWdlb3ZlcjVnIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfZWNzX3JpIiwiaWQiOiIwIn0seyJuYW1lIjoib3BfZ2F0ZWRfYV9ydS1ub3J0aHdlc3QtMmMiLCJpZCI6IjAifSx7Im5hbWUiOiJvcF9nYXRlZF9pZWZfcGxhdGludW0iLCJpZCI6IjAifV0sImlzc3VlZF9hdCI6IjIwMjUtMDctMDlUMDE6MTM6MTcuMDI5MDAwWiIsInVzZXIiOnsiZG9tYWluIjp7Im5hbWUiOiJoaWRfLTBtY3d0cWdjbTNnMTNkIiwiaWQiOiJiZGM0MDI5ZGIwNzY0MjA1OTNiNGJkOTFmMGRmZGNkZiJ9LCJuYW1lIjoicXpjMDkyNyIsInBhc3N3b3JkX2V4cGlyZXNfYXQiOiIiLCJpZCI6IjY2YzIyYTkxNDI1NjQxN2RiNzAxMWQyOTk4MGYzZWFjIn19fTGCAcEwggG9AgEBMIGXMIGJMQswCQYDVQQGEwJDTjESMBAGA1UECAwJR3VhbmdEb25nMREwDwYDVQQHDAhTaGVuWmhlbjEuMCwGA1UECgwlSHVhd2VpIFNvZnR3YXJlIFRlY2hub2xvZ2llcyBDby4sIEx0ZDEOMAwGA1UECwwFQ2xvdWQxEzARBgNVBAMMCmNhLmlhbS5wa2kCCQDcsytdEGFqEDALBglghkgBZQMEAgEwDQYJKoZIhvcNAQEBBQAEggEAl-hwbHiH0b04VuFwJogu33eWCCqyweHInAKUpyrhhPg1qcVI5zMu0CQxDpw5tdXO7m9fNuKB6dphPWgWq75TqDumfzeDDA0tyEY1GQORvP03lVpxArVvK9ql8aKSvSkOOnAbGHBeFu72VZKq5qKIsOiMeJcBVNEN5ja2Kqz3nR13Zprb3XsP8-ULPQpUKOnqRJDHeuHflUF-Ny9bkBBovF7vwu+WaUgZhcCuKp8gFpcyIDLPtLo5lb314+sUeuXKwy6x2T1dqyaPBTgTkzdXgO2J4ZYU7M9n6cGJNeTGkir9xiJEjfhw4Ri5ZskagWl5mjpMF2Ig8hamR2x0UvtRew=='
      },
      success: (res) => {


        let properties = res.data.shadow?.[0]?.reported?.properties || {};

        // 打印单项，调试路径
        console.log("温度：", properties.temperature);
        console.log("振幅：", properties.amplitude);
        console.log("电流：", properties.electric);

        let temp = Number(properties.temperature);
        let amp = Number(properties.amplitude);
        let current = Number(properties.electric);

        let tempData = this.data.tempData.slice();
        let ampData = this.data.ampData.slice();
        let currentData = this.data.currentData.slice();

        if (!isNaN(temp)) this.pushWithLimit(tempData, temp, this.data.maxPoints);
        if (!isNaN(amp)) this.pushWithLimit(ampData, amp, this.data.maxPoints);
        if (!isNaN(current)) this.pushWithLimit(currentData, current, this.data.maxPoints);

        this.setData({
          temperature: properties.temperature || '--',
          amp: properties.amplitude || '--',
          current: properties.electric || '--',
          tempData,
          ampData,
          currentData
        }, () => {
          this.drawTempLine();
          this.drawAmpLine();
          this.drawCurrentLine();
        });
      },
      fail: (err) => {
        wx.showToast({ title: '设备数据获取失败', icon: 'none' });
        console.error('请求失败', err);
      }
    });
  },

  onShow() {
    this.refreshDevice(); // 首次进入立即拉取
    this.timer = setInterval(() => {
      this.refreshDevice();
    }, 3000);
  },
  onHide() {
    clearInterval(this.timer);
  },
  onUnload() {
    clearInterval(this.timer);
  }
});