const formatTime = date => {
  const year = date.getFullYear()
  const month = date.getMonth() + 1
  const day = date.getDate()
  const hour = date.getHours()
  const minute = date.getMinutes()
  const second = date.getSeconds()

  return `${[year, month, day].map(formatNumber).join('/')} ${[hour, minute, second].map(formatNumber).join(':')}`
}

const formatNumber = n => {
  n = n.toString()
  return n[1] ? n : `0${n}`
}

const API_BASE = 'http://10.151.21.52:9999' // 注意这里不要加 /api

function requestStream(options) {
  return new Promise((resolve, reject) => {
    const task = wx.request({
      url: API_BASE + options.url,
      method: options.method || 'GET',
      data: options.data,
      responseType: 'text',
      enableChunked: true, // 关键：启用分块
      success(res) {
        if (res.statusCode !== 200) {
          reject(new Error(`请求失败: ${res.statusCode}`))
          return
        }
        resolve(res)
      },
      fail(err) {
        reject(err)
      }
    })
    if (options.getTask) options.getTask(task)
  })
}

class SSEProcessor {
  constructor() {
    this.dataBuffer = ''
    this.eventHandlers = {}
  }
  on(event, handler) {
    this.eventHandlers[event] = handler
  }
  processChunk(chunk) {
    this.dataBuffer += chunk
    const lines = this.dataBuffer.split('\n\n')
    this.dataBuffer = lines.pop() || ''
    lines.forEach(line => {
      if (line.startsWith('data:')) {
        try {
          const data = JSON.parse(line.substring(5).trim())
          if (this.eventHandlers.message) {
            this.eventHandlers.message(data)
          }
        } catch (e) {
          console.error('SSE数据解析失败:', e)
        }
      }
    })
  }
}

module.exports = {
  formatTime,
  requestStream,
  SSEProcessor
}
