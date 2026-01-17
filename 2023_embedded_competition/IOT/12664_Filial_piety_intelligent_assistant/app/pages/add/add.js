const tcp = getApp().globalData.socket;
import Toast from '@vant/weapp/toast/toast';
Page({
    data: {
      picker: ['1', '2', '3', '4', '5', '6'],
      date: '2024-01-01',
      formData: {
        name: '',
        dosage: '',
        box: '0',
        quantity: '',
        date: '2024-01-01',
        indication: '',
        remark: ''
      },
    },   
    handleInput(e) {
      const { field } = e.currentTarget.dataset;
      this.setData({
        [`formData.${field}`]: e.detail.value
      });
    },
  
    handlePickerChange(e) {
        const { field } = e.currentTarget.dataset;
        this.setData({
          [`formData.${field}`]: e.detail.value
        });
    },
  
    handleDateChange(e) {
      const { field } = e.currentTarget.dataset;
      this.setData({
        [`formData.${field}`]: e.detail.value
      });
    },
  
    handleTextareaInput(e) {
      const { field } = e.currentTarget.dataset;
      this.setData({
        [`formData.${field}`]: e.detail.value
      });
    },
    add() {
      tcp.write('medicine')
      const formData = this.data.formData; 
      const originalBoxValue = parseInt(formData.box); 
      const modifiedBoxValue = originalBoxValue + 1; 
      formData.box = modifiedBoxValue.toString();
      const formDataString = JSON.stringify(formData);
      console.log(formDataString)
      const array = encodeURIComponent(formDataString);
      setTimeout(function () {
        tcp.write(array)
      },500)
      this.setData({
        'formData.name': '',
        'formData.dosage': '',
        'formData.box': '0',
        'formData.quantity': '',
        'formData.date': '2024-01-01',
        'formData.indication': '',
        'formData.remark': ''
      });
      Toast.success('添加成功');
      setTimeout(function () {
        tcp.write('end')
      },1000)
    },
    onClickLeft() {
      wx.navigateTo({
          url:'/pages/index/index'
      });
    }
  });