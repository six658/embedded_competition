// 云函数入口文件
const cloud = require('wx-server-sdk')
cloud.init({ env: cloud.DYNAMIC_CURRENT_ENV })
exports.main = async(event, context) => {
  try {
    const result = await cloud.openapi.subscribeMessage.send({
      touser: event.openid, //要推送给那个用户
      page: 'pages/home/home', //要跳转到那个小程序页面
      data: {//推送的内容
        thing1: {
          value: '鱼缸内部出现问题'
        },
        name4: {
          value: '请及时更换水质，查看有无死鱼并清理'
        },
        time2: {
          value: '2025-03-08-01-07-09'
        }
      },
      templateId: 'ZLFLoTuMIYB1-SGLPna6bRTDEN-qmUKkbofFs60GLrg' //模板id
    })
    console.log(result)
    return result
  } catch (err) {
    console.log(err)
    return err
  }
}