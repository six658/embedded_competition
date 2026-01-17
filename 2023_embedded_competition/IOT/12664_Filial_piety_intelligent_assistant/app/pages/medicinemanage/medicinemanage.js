const app = getApp()
var medicine=[]
Page({

    /**
     * 页面的初始数据
     */
    data: {
        medicine:[]
    },
    

    /**
     * 生命周期函数--监听页面加载
     */
    onLoad(options) {
        if(app.globalData.medicine_data)
            {  //据绑定在刚开始只是和内存建立联系，并没有真正的和后台的数据挂上钩，必须在之前加个if判断，确保有值以后再开始计算length
                let sum = app.globalData.medicine_data.length
                for(let i = 3 ;i<sum;i+=6)
                {
                    let str = app.globalData.medicine_data[i];
                    medicine.push(str);
                }     
            }
        this.setData({
            medicine:this.data.medicine.concat(medicine)
        }) 
    },

    /**
     * 生命周期函数--监听页面初次渲染完成
     */
    onReady() {

    },

    /**
     * 生命周期函数--监听页面显示
     */
    onShow() {

    },

    /**
     * 生命周期函数--监听页面隐藏
     */
    onHide() {

    },

    /**
     * 生命周期函数--监听页面卸载
     */
    onUnload() {

    },

    onClickLeft(){
        wx.navigateBack()
    },
    add(){
        wx.navigateTo({
          url: '/pages/add/add',
        })
    }
})