Page({
  data: {
    url: ''
  },
  onLoad(options) {
    // 接收传参并解码
    this.setData({
      url: decodeURIComponent(options.url)
    });
  }
});
