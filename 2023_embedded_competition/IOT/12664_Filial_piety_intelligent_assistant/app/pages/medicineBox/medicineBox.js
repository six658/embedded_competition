import Toast from '@vant/weapp/toast/toast';
const tcp = getApp().globalData.socket;
const app = getApp()
const value = ['1','2','3','4','5','6','7','8','9','10'];
var medicine=[];
Page({
    /**
     * 页面的初始数据
     */
    data: {
        activeNames: [],
        showPopup: false, 
        showPopup_time1:false,  //弹出popup作为选择器的容器
        showPopup_time2:false,
        showPopup_time3:false,
        pickerValue: [], 
        selectedData: [],
        showReminderTime1: false,   //是否显示时间内容
        showReminderTime2: false,
        showReminderTime3: false,
        reminderTime1: '',  //提醒时间
        reminderTime2: '',
        reminderTime3: '',
        columns: [   //药品选择器中的数据
            {
              values: medicine,
              className: 'column1',
            },
            {
              values: value,
              className: 'column2',
            },
          ],
        medicineData: [] ,
        reminderTimes: '',
    },

    onLoad(options) {
        this.hello()
        tcp.write('medicine_show')
        app.globalData.medicine_data = []
        const that = this
        setTimeout(function() {
            that.setData({
              medicineData: app.globalData.medicine_data,
            });
            if(app.globalData.medicine_data)
            {  //据绑定在刚开始只是和内存建立联系，并没有真正的和后台的数据挂上钩，必须在之前加个if判断，确保有值以后再开始计算length
                let sum = app.globalData.medicine_data.length
                for(let i = 3 ;i<sum;i+=6)
                {
                    let str = app.globalData.medicine_data[i];
                    medicine.push(str);
                }     
            }
            wx.hideToast();    
          }, 2000);
    },
    hello(){  
        wx.showToast({
            title: '加载中',
            icon: 'loading',
            duration: 3000
          });
    },
    onChange(event){
        this.setData({
            activeNames: event.detail,
          });    
    },
    onAdd() {
        this.setData({
            'columns[0].values':medicine,
            showPopup: true,
        });
      },
    onCancel() {
        this.setData({
            showPopup: false,
            showPopup_time1:false,
            showPopup_time2:false,
            showPopup_time3:false
        });
      },
    onConfirm(event) {
        const { value } = event.detail;
        console.log('选择的值：', value);
        const newData = [...this.data.selectedData, {
            title: value[0],
            value: value[1],
          }];
        this.setData({
        selectedData: newData,
        showPopup: false // 确认选择后将 showPopup 设置为 false，隐藏 Popup 组件
        });
      },
    onDelete() {
        const selectedData = this.data.selectedData.slice(); // 复制 selectedData 数组
        selectedData.pop(); // 移除最后一个元素
        this.setData({
          selectedData: selectedData // 更新 selectedData 数组
        });
      },
    showReminderTimePicker1(event) {
          this.setData({
            selectedDateTime: this.data.reminderTime1,
            showPopup_time1: true
          });
      },
    setReminderTime1(event) {
          this.setData({
            reminderTime1: event.detail,
            showPopup_time1: false
          });
        },

    showReminderTimePicker2(event) {
            this.setData({
              selectedDateTime: this.data.reminderTime2,
              showPopup_time2: true
            });
        },
    setReminderTime2(event) {
            this.setData({
              reminderTime2: event.detail,
              showPopup_time2: false
            });
          },

    showReminderTimePicker3(event) {
            this.setData({
              selectedDateTime: this.data.reminderTime3,
              showPopup_time3: true
            });
        },
    setReminderTime3(event) {
            this.setData({
              reminderTime3: event.detail,
              showPopup_time3: false
            });
          },

    clean(){
            this.setData({
                reminderTime1: '',
                reminderTime2: '',
                reminderTime3: '',
                pickerValue: [], 
                selectedData: [],
            })
        },
    yes(){
            tcp.write("remind")
            this.setData({
                reminderTimes: [this.data.reminderTime1+','+this.data.reminderTime2+','+this.data.reminderTime3],
              });
            Toast.success('设置成功');
            const packagedData = {
                selectedData: this.data.selectedData,
                reminderTime1: this.data.reminderTime1,
                reminderTime2: this.data.reminderTime2,
                reminderTime3: this.data.reminderTime3
              };
              const packagedDataJson = JSON.stringify(packagedData);
              const array = encodeURIComponent(packagedDataJson);
              console.log(packagedDataJson);
              setTimeout(function () {
                tcp.write(array)
              },500)
              setTimeout(function () {
                tcp.write('end')
              },1000)
              this.setData({
                reminderTime1:[],
                reminderTime2:[],
                reminderTime3:[],
              });
        },
    onClickLeft(){
        wx.navigateBack()
    },
    medicinemanage(){
        wx.navigateTo({
          url: '/pages/medicinemanage/medicinemanage',
        })
    },
    setdata(){
        let that = this
        that.setData({
            medicineData: app.globalData.medicine_data,
          });
          console.log(this.medicineData)
    },
})
