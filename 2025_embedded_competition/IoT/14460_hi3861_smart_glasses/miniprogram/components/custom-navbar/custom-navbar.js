// components/test/custom-navbar.js
Component({
  properties: {
    backgroundColor: { type: String, value: "#ffffff" },
    initialActive: { type: Number, value: 0 }
  },

  data: {
    activeIndex: 0,
    navList: [
      {
        text: "首页",
        icon: "icon-home",
        pagePath: "/pages/index/index",
        isTab: true
      },
      {
        text: "识别",
        icon: "icon-scan",
        pagePath: "/pages/ocr/ocr",
        isTab: false
      },
      {
        text: "地图",
        icon: "icon-map",
        pagePath: "/pages/map/map",
        isTab: false
      },
      {
        text: "设置",
        icon: "icon-setting",
        pagePath: "/pages/setting/setting",
        isTab: true
      }
    ]
  },

  methods: {
    // 关键方法定义
    handleNavClick(e) {
      const { path, istab, index } = e.currentTarget.dataset;
      this.setData({ activeIndex: index });
      
      if (istab === 'true') {
        wx.switchTab({ url: path });
      } else {
        wx.navigateTo({ url: path });
      }
    }
  },

  lifetimes: {
    attached() {
      this.setData({ activeIndex: this.properties.initialActive });
    }
  }
});