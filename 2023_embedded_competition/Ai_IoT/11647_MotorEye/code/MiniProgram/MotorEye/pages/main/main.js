var app = getApp()
Page({
  data: {
      inter: '', 
      warning_dir :0,
      all_off:0,
      left_in:0,
      left_45_in:0,
      right_45_in:0,
      right_in:0,
      right_out:0,
      middle_out :0,
      left_out :0,
      all_on:0,
    },

  /**
   * 清除方向信息 （仅在逻辑层）
  */
  clear_all_dir :function(){
    this.setData({
      all_off:0,
      left_in:0,
      left_45_in:0,
      right_45_in:0,
      right_in:0,
      right_out:0,
      middle_out :0,
      left_out :0,
      all_on:0,
    })
  },

    /**
   * 启动定时器
   */
  startInter : function(){
    var that = this;
    that.data.inter= setInterval(
        function () {
            // TODO 你需要无限循环执行的任务
      wx.cloud.callFunction({
        name: 'iothub-shadow-query',
        data: {
          ProductId: app.globalData.productId,
          DeviceName: app.globalData.deviceName,
          SecretId: app.globalData.secretId,
          SecretKey: app.globalData.secretKey,
        },
        success: res => {
          //JSON转译回来 成为deviceData
          let deviceData = JSON.parse(res.result.Data)
          console.log("result:", deviceData)
          app.globalData.warning_state = deviceData.payload.state.reported.App_direction
          that.data.warning_dir = deviceData.payload.state.reported.App_direction
          //test!!!
          that.clear_all_dir()
          switch (that.data.warning_dir) {
            case 1:
              that.setData({
                all_off : 1,
              });
              break;
            case 2:
              that.setData({
                left_in : 1,
              });
              break;
            case 3:
              that.setData({
                left_45_in : 1,
              });
              break;
            case 4:
                that.setData({
                  right_45_in : 1,
                });
                break;
            case 5:
                that.setData({
                  right_in : 1,
                  });            
                break;
          
            case 6:
                  that.setData({
                    left_out : 1,
                    });            
                  break;

            case 7:
                  that.setData({
                      middle_out : 1,
                      });            
                    break;

            case 8:
                      that.setData({
                        right_out : 1,
                        });            
                      break;
            case 9:
                        that.setData({
                          all_on : 1,
                          });            
                        break;
            default:
              console.log("加载方向失败");
          }

          console.log(that.data.all_off)
        },
        fail: err => {
          wx.showToast({
            icon: 'none',
            title: 'Subscribe失败，获取云端数据失败',
          })
          console.error('[云函数] [iotexplorer] 调用失败：', err)
        }
      })
        }, 300);
  },

  onLoad:function(){
    this.startInter();
 },
 
  /**
   * 生命周期函数--监听页面卸载
   */
  onUnload: function () {
    clearInterval(this.data.inter)
  },
})