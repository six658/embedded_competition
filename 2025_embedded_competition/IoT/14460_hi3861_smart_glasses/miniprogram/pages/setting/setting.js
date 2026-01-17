// pages/udp-control/udp-control.js
Page({
  data: {
    targetIP: "192.168.1.100",
    targetPort: 8888,
    connected: false,
    lastResponse: ""
  },

  onIPInput(e) {
    this.setData({ targetIP: e.detail.value });
  },

  onPortInput(e) {
    this.setData({ targetPort: e.detail.value ? parseInt(e.detail.value) : 8888 });
  },

  
});