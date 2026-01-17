Page({
  data: {
    ph: 0,
    turbidity: 0,
    status: '',
    message: '',
    history: [],
    tooltip: { show: false, x: 0, y: 0, text: '' },
    currentChart: '', // 当前操作的图id，方便定位tooltip
    time:null
  },

  gettoken: function () {
    console.log("开始获取。。。");//打印完整消息
    var that = this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    wx.request({
        url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
        data: '{"auth":{"identity":{"methods":["password"],"password":{"user":{"name":"tyt060330","password":"272761qa","domain":{"name":"hid_gxhtbd67nsx30mn"}}}},"scope":{"project":{"name":"cn-north-4"}}}}',
        method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: { 'content-type': 'application/json' }, // 请求的 header 
        success: function (res) {// success
            // success
            var token = '';
            token = JSON.stringify(res.header['X-Subject-Token']);//解析消息头token
            token = token.replaceAll("\"", "");
            wx.setStorageSync('token', token);//把token写到缓存中,以便可以随时随地调用
        },
        fail: function () {
            // fail
            console.log("获取token失败");//打印完整消息
        },
        complete: function () {
            // complete
            console.log("获取token完成");//打印完整消息
        }
    });
},
sendDataToDatabase: function ( ph, turbidity, time) {
  wx.request({
      url: 'http://127.0.0.1:3000/saveData',
      method: 'POST',
      header: {
          'content-type': 'application/json'
      },
      data: {
          // temperature: temperature,
          PH: ph,
          turbidity: turbidity,
          time: time
      },
      success: function (res) {
          console.log('Data sent to database successfully:', res.data);
      },
      fail: function (err) {
          console.error('Error sending data to database:', err);
      }
  });
},
getshadow: function () {
  console.log("开始获取影子");//打印完整消息
  var that = this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
  var token = wx.getStorageSync('token');//读缓存中保存的token
  wx.request({
      url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/shadow',
      data: '',
      method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
      header: { 'content-type': 'application/json', 'X-Auth-Token': token }, //请求的header 
      success: function (res) {// success
          var shadow = JSON.stringify(res.data.shadow[0].reported.properties);
          console.log('设备影子数据：' + shadow);
          // var temperature = JSON.stringify(res.data.shadow[0].reported.properties.temperature);
          var ph = res.data.shadow[0].reported.properties.PH;
          var turbidity = res.data.shadow[0].reported.properties.turbidity;
          var eventTimeStr = res.data.shadow[0].reported.event_time;

          // 将时间戳转换为日期对象
          var formattedEventTime = eventTimeStr.replace(/(\d{4})(\d{2})(\d{2})T(\d{2})(\d{2})(\d{2})Z/, '$1-$2-$3T$4:$5:$6Z');
          var date = new Date(formattedEventTime);
          // 格式化日期时间
          var formattedTime = date.getFullYear() + '-' +
              String(date.getMonth() + 1).padStart(2, '0') + '-' +
              String(date.getDate()).padStart(2, '0') + ' ' +
              String(date.getHours()).padStart(2, '0') + ':' +
              String(date.getMinutes()).padStart(2, '0') + ':' +
              String(date.getSeconds()).padStart(2, '0');
          // console.log('温度=' + temperature + '℃');
          console.log('PH=' + ph);
          console.log('浑浊度=' + turbidity + 'NTU');
          console.log('时间=' + formattedTime);
          console.log('event_time='+res.data.shadow[0].reported.event_time);

          // 验证并转换数据
          var validPH = parseFloat(ph);
          var validTurbidity = parseFloat(turbidity);

          if (isNaN(validPH)) {
              validPH = 0; // 或者其他默认值
          }
          if (isNaN(validTurbidity)) {
              validTurbidity = 0; // 或者其他默认值
          }

          that.setData({
            ph: validPH,
            turbidity: validTurbidity,
            time: formattedTime
        });
        that.sendDataToDatabase(validPH, validTurbidity, formattedTime);
      },
      fail: function () {
          // fail
          console.log("获取影子失败");//打印完整消息
      },
      complete: function () {
          // complete
          console.log("获取影子完成");//打印完整消息
      }
  });
},

startRealTimeFetch: function () {
  //每隔一段时间2秒获取影子数据的函数
  setInterval(() => {
      this.getshadow();
      this.getPredict();
  }, 5000);
},

  onLoad() {
    this.getPredict()
    this.getshadow()
    this.startRealTimeFetch()
  },

  getPredict() {
    const that = this
    wx.request({
      url: 'http://192.168.43.158:5000/predict',
      method: 'GET',
      success(res) {
        if (res.data.message) {
          that.setData({ message: res.data.message })
        } else {
          const { ph, turbidity, status } = res.data
          let history = that.data.history
          history.push({ ph, turbidity, status })
          if (history.length > 30) history.shift()
          that.setData({
            ph,
            turbidity,
            status,
            message: '',
            history
          }, () => {
            that.drawAllCharts()
          })
        }
      }
    })
  },

  drawAllCharts() {
    this.drawChart('chart', 'pH 折线图', item => item.ph, '#000', false)
    this.drawChart('curveChart', 'pH 曲线图', item => item.ph, '#0077ff', true)
    this.drawDualAxisChart()
    this.drawAreaChart()
  },

  drawChart(canvasId, title, valueFn, color, smooth = false) {
    const data = this.data.history
    const max = 10, min = 5
    const width = 300, height = 300
    const stepX = width / (data.length + 1)

    wx.createSelectorQuery()
      .select(`#${canvasId}`)
      .fields({ node: true, size: true })
      .exec(res => {
        const canvas = res[0].node
        const ctx = canvas.getContext('2d')
        const dpr = wx.getWindowInfo().pixelRatio
        canvas.width = res[0].width * dpr
        canvas.height = res[0].height * dpr
        ctx.scale(dpr, dpr)
        ctx.clearRect(0, 0, width, height)

        // title
        ctx.fillStyle = '#333'
        ctx.font = '12px Arial'
        ctx.fillText(title, 10, 15)

        // y轴刻度
        for (let i = 0; i <= 5; i++) {
          const y = height - (i / 5) * height
          const val = (min + i).toFixed(1)
          ctx.fillText(val, 0, y)
        }

        ctx.beginPath()
        ctx.lineWidth = 2
        ctx.strokeStyle = color

        if (smooth) {
          for (let i = 0; i < data.length - 1; i++) {
            const x0 = stepX * (i + 1)
            const y0 = height - (valueFn(data[i]) - min) / (max - min) * height
            const x1 = stepX * (i + 2)
            const y1 = height - (valueFn(data[i + 1]) - min) / (max - min) * height
            const cx = (x0 + x1) / 2
            const cy = (y0 + y1) / 2
            if (i === 0) ctx.moveTo(x0, y0)
            ctx.quadraticCurveTo(x0, y0, cx, cy)
          }
        } else {
          const startY = height - (valueFn(data[0]) - min) / (max - min) * height
          ctx.moveTo(stepX, startY)
          data.forEach((item, i) => {
            const x = stepX * (i + 1)
            const y = height - (valueFn(item) - min) / (max - min) * height
            ctx.lineTo(x, y)
          })
        }

        ctx.stroke()

        // 异常点红色标记
        data.forEach((item, i) => {
          if (item.status === '异常') {
            const x = stepX * (i + 1)
            const y = height - (valueFn(item) - min) / (max - min) * height
            ctx.beginPath()
            ctx.arc(x, y, 5, 0, 2 * Math.PI)
            ctx.fillStyle = 'red'
            ctx.fill()
          }
        })
      })
  },

  drawDualAxisChart() {
    const data = this.data.history
    const width = 300, height = 300
    const stepX = width / (data.length + 1)
    const maxPH = 10, minPH = 5, maxTurbidity = 100

    wx.createSelectorQuery()
      .select('#dualAxisChart')
      .fields({ node: true, size: true })
      .exec(res => {
        const canvas = res[0].node
        const ctx = canvas.getContext('2d')
        const dpr = wx.getWindowInfo().pixelRatio
        canvas.width = res[0].width * dpr
        canvas.height = res[0].height * dpr
        ctx.scale(dpr, dpr)
        ctx.clearRect(0, 0, width, height)

        ctx.fillStyle = 'blue'
        ctx.font = '12px Arial'
        ctx.fillText('pH（蓝）', 10, 15)
        ctx.fillStyle = 'red'
        ctx.fillText('浊度（红）', 220, 15)

        for (let i = 0; i <= 5; i++) {
          ctx.fillStyle = '#000'
          ctx.fillText((minPH + i).toFixed(1), 0, height - (i / 5) * height)
          ctx.fillText((i * 20).toFixed(0), 260, (i / 5) * height)
        }

        ctx.beginPath()
        ctx.strokeStyle = 'blue'
        data.forEach((item, i) => {
          const x = stepX * (i + 1)
          const y = height - (item.ph - minPH) / (maxPH - minPH) * height
          if (i === 0) ctx.moveTo(x, y)
          else ctx.lineTo(x, y)
        })
        ctx.stroke()

        ctx.beginPath()
        ctx.strokeStyle = 'red'
        data.forEach((item, i) => {
          const x = stepX * (i + 1)
          const y = (1 - item.turbidity / maxTurbidity) * height
          if (i === 0) ctx.moveTo(x, y)
          else ctx.lineTo(x, y)
        })
        ctx.stroke()

        // 标红异常点
        data.forEach((item, i) => {
          if (item.status === '异常') {
            const x = stepX * (i + 1)
            // pH点
            const yPh = height - (item.ph - minPH) / (maxPH - minPH) * height
            ctx.beginPath()
            ctx.arc(x, yPh, 5, 0, 2 * Math.PI)
            ctx.fillStyle = 'red'
            ctx.fill()
            // 浊度点
            const yTurb = (1 - item.turbidity / maxTurbidity) * height
            ctx.beginPath()
            ctx.arc(x, yTurb, 5, 0, 2 * Math.PI)
            ctx.fillStyle = 'red'
            ctx.fill()
          }
        })
      })
  },

  drawAreaChart() {
    const data = this.data.history
    const width = 300, height = 300
    const maxTurbidity = 100
    const stepX = width / (data.length + 1)

    wx.createSelectorQuery()
      .select('#areaChart')
      .fields({ node: true, size: true })
      .exec(res => {
        const canvas = res[0].node
        const ctx = canvas.getContext('2d')
        const dpr = wx.getWindowInfo().pixelRatio
        canvas.width = res[0].width * dpr
        canvas.height = res[0].height * dpr
        ctx.scale(dpr, dpr)
        ctx.clearRect(0, 0, width, height)

        ctx.fillStyle = '#333'
        ctx.font = '12px Arial'
        ctx.fillText('浊度面积图', 10, 15)

        ctx.beginPath()
        ctx.moveTo(stepX, height)
        data.forEach((item, i) => {
          const x = stepX * (i + 1)
          const y = height - (item.turbidity / maxTurbidity) * height
          ctx.lineTo(x, y)
        })
        ctx.lineTo(stepX * data.length, height)
        ctx.closePath()

        ctx.fillStyle = 'rgba(255, 128, 0, 0.4)'
        ctx.fill()
        ctx.strokeStyle = 'orange'
        ctx.lineWidth = 2
        ctx.stroke()

        // 标红异常点
        data.forEach((item, i) => {
          if (item.status === '异常') {
            const x = stepX * (i + 1)
            const y = height - (item.turbidity / maxTurbidity) * height
            ctx.beginPath()
            ctx.arc(x, y, 5, 0, 2 * Math.PI)
            ctx.fillStyle = 'red'
            ctx.fill()
          }
        })
      })
  },

  // 所有 canvas 绑定这个触摸事件，判断触摸的是哪一个图，用chartId传参区分
  handleTouch(e) {
    const canvasId = e.currentTarget.id
    const x = e.touches[0].x
    const width = 300
    const data = this.data.history
    const stepX = width / (data.length + 1)
    const index = Math.round(x / stepX) - 1
    const item = data[index]
    if (!item) {
      this.setData({ tooltip: { show: false } })
      return
    }

    this.setData({
      tooltip: {
        show: true,
        x: x - 60,
        y: e.touches[0].y - 70,
        text: `第${index + 1}点\npH: ${item.ph}\n浊度: ${item.turbidity}`
      }
    })
  }
})