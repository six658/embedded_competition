// 1. 初始化云函数 SDK
const cloud = require('wx-server-sdk')
cloud.init({
  env: cloud.DYNAMIC_CURRENT_ENV // 使用当前云环境
})
const db = cloud.database() // 获取数据库引用

// 2. 主函数入口
exports.main = async (event, context) => {
  // 3. 从event参数中获取设备上传的数据 (event.device_id, event.lat, event.lng, event.timestamp)
  const { device_id, lat, lng, timestamp } = event

  // 4. 简单的数据校验 (确保必要字段存在)
  if (!device_id || lat === undefined || lng === undefined || !timestamp) {
    return { code: 400, message: '缺少必要参数！' }
  }

  try {
    // 5. 将位置数据写入数据库集合 "device_locations"
    const result = await db.collection('device_locations').add({
      data: {
        device_id: device_id,
        latitude: lat, // 纬度
        longitude: lng, // 经度
        timestamp: timestamp, // 时间戳
        status: 'online' // 默认状态在线
      }
    })

    // 6. 返回成功信息
    return {
      code: 200,
      message: '位置上传成功！',
      data: result._id // 返回插入记录的ID (可选)
    }
  } catch (err) {
    // 7. 捕获并返回错误信息
    console.error(err)
    return {
      code: 500,
      message: '服务器内部错误：' + err.message
    }
  }
}