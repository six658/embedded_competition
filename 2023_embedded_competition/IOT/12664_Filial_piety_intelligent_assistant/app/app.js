// app.js
var recorder_flag=0;
var heartrate_flag=0;
var medicine_flag=0;
var ox_flag=0;
var date1;var date2;
var month1;var month2;
var day1;var day2;
var time1;var time2;
var number1;var number2;
var extractedDate1; var extractedDate2;//将月和日合成为字符串
var checktime1 = '';var checktime2 = '';
App({
    globalData:{
        socket:null,
        ox_ydata:[97, 97, 98, 98, 97, 97],
        heart_rate_ydata:[78, 66, 80, 75, 86, 70],
        xdata:['07-17 早', '07-17 中', '07-17 晚', '07-18 早', '07-18 中', '07-18 晚'],
        receive_cnt:0,
        dateString:'',
        medicine_data:[]  ,
        help_flag :false
    },
    onLaunch:function(){
        const socket = wx.createTCPSocket();
        socket.connect({address:'192.168.165.111',port:5000})
        setTimeout(function () {
            socket.write('app:12345')
        },500)
        clearTimeout()
        socket.onMessage(this.onSocketMessage)
        this.globalData.socket = socket; 
    },

    onSocketMessage:function(msg){
        const fs = wx.getFileSystemManager();
        let that = this 
        let buffer = new ArrayBuffer
        let check_buffer = new String
        let filename = `${wx.env.USER_DATA_PATH}/receive${that.globalData.receive_cnt}.wav`
        check_buffer=decodeArrayBufferToString(msg.message)
        console.log(check_buffer)
        if(check_buffer == 'recorder')
        {
           fs.writeFile({
                        filePath:filename,
                        data:'',
                    })
            recorder_flag=1
        }
        else if(check_buffer == 'help')
        {
            that.globalData.help_flag = true
        }
        else if(check_buffer == 'heartrate')
        {
            heartrate_flag=1
        }
        else if(check_buffer == 'ox')
        {
            ox_flag=1
        }
        else if(check_buffer == 'end')
        {
            if(recorder_flag==1)
            {
                recorder_flag=0;
                this.globalData.receive_cnt++
            }
            heartrate_flag=0;
            ox_flag=0;
            medicine_flag=0;
        }
        else if(recorder_flag==1 && check_buffer[0]=='2')
        {
            this.globalData.dateString=check_buffer
        }
        else if(check_buffer=='medicine')
        {
            medicine_flag=1
        }
        else
        {
            buffer = msg.message
            if(recorder_flag==1)
            {
                fs.appendFile({  //直接将接收的数据追加到文件上
                filePath:filename,
                data:buffer,
                })
                buffer = buffer.slice(0, 0); //需要对buffer清0，否则会有重音   
            }
            if(heartrate_flag==1)
            {
                console.log('111')
                date1 = check_buffer.match(/\d{4}-(\d{2})-(\d{2})/);
                month1 = date1[1];
                day1 = date1[2];
                extractedDate1 = month1+ '-' + day1;
                time1 = check_buffer.match(/\d{2}:\d{2}:\d{2}/)[0].split(':')[0];
                number1 = check_buffer.match(/;(\d+)/)[1];
                checktime1 = check_time(time1)
                extractedDate1 = extractedDate1 + checktime1
                //将接收到数据更新到折线图的data中
                let interger = parseInt(number1)
                this.globalData.heart_rate_ydata.shift();
                this.globalData.heart_rate_ydata.push(interger);
                this.globalData.xdata.shift();
                this.globalData.xdata.push(extractedDate1);
            }
            if(ox_flag==1)
            {
                date2 = check_buffer.match(/\d{4}-(\d{2})-(\d{2})/);
                month2 = date2[1];
                day2 = date2[2];
                extractedDate2 = month2+ '-' + day2;
                time2 = check_buffer.match(/\d{2}:\d{2}:\d{2}/)[0].split(':')[0];
                number2 = check_buffer.match(/;(\d+)/)[1];
                checktime2 = check_time(time2)
                extractedDate2 = extractedDate2 + checktime2


                //将接收到数据更新到折线图的data中
                let interger = parseInt(number2)
                this.globalData.ox_ydata.shift();
                this.globalData.ox_ydata.push(interger);
            }
            if(medicine_flag==1)
            {
                this.globalData.medicine_data=this.globalData.
                medicine_data.concat(get_data(buffer));
            }

        }       
    },
})
function decodeArrayBufferToString(arrayBuffer) {
    let unit8Arr = new Uint8Array(arrayBuffer);
    let encodedString = String.fromCharCode.apply(null, unit8Arr);
    return encodedString;
  }

function check_time(number2) {
    let str = ''
    let interger = parseInt(number2)
    if(interger<12 && interger>=6)
    str = ' 早'
    if(interger<18 && interger>=12)
    str = ' 中'
    if(interger<24 && interger>=18)
    str = ' 晚'
    return str
}
function get_data(arraybuffer) {
    let test = decodeArrayBufferToString(arraybuffer)
    let decodestr = decodeURIComponent(test)
    console.log(decodestr)
    let arrstr = JSON.stringify(decodestr)
    let extractedArray = arrstr.match(/\d+|'([^']+)'/g)
    let arr = extractedArray.map(function (item) {
        return item.replace(/'/g, '');
    })
    return arr
}