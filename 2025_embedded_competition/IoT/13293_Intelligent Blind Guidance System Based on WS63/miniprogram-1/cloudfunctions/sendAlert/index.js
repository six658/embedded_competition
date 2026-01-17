// cloudfunctions/sendAlert/index.js
const cloud = require('wx-server-sdk')
cloud.init({
  env: cloud.DYNAMIC_CURRENT_ENV // 使用当前云环境
})
const db = cloud.database()

exports.main = async (event, context) => {
  const { device_id, command } = event
  
  // 验证输入
  if (!device_id || !command) {
    return { code: 400, message: '缺少必要参数' }
  }
  
  try {
    // 将指令保存到数据库
    await db.collection('device_commands').add({
      data: {
        device_id: device_id,
        command: command, // 报警指令代码
        timestamp: Date.now(), // 当前时间戳
        status: 'pending' // 初始状态为"待处理"
      }
    })
    
    // 返回成功响应
    return {
      code: 200,
      message: '报警指令已发送',
      data: {
        device_id: device_id,
        command: command
      }
    }
  } catch (err) {
    console.error('发送报警指令失败', err)
    return {
      code: 500,
      message: '服务器错误: ' + err.message
    }
  }
}