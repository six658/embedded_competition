const cloud = require('wx-server-sdk')
cloud.init({ env: cloud.DYNAMIC_CURRENT_ENV })

exports.main = async (event, context) => {
  const db = cloud.database()
  const { type, username, password, sessionData } = event
  
  const generateRandomInfo = () => {
    return Math.random().toString(36).substring(2, 10)
  }

  try {
    if (type === 'login') {
      const res = await db.collection('users')
        .where({ username })
        .get()
      
      if (res.data.length === 0) {
        return { code: 404, message: '用户不存在' }
      }
      
      if (res.data[0].password !== password) {
        return { code: 401, message: '密码错误' }
      }
      
      return { 
        code: 200, 
        data: { 
          randomInfo: res.data[0].randomInfo 
        } 
      }
      
    } else if (type === 'register') {
      const checkExist = await db.collection('users')
        .where({ username })
        .count()
      
      if (checkExist.total > 0) {
        return { code: 409, message: '用户名已存在' }
      }
      
      const randomInfo = generateRandomInfo()
      
      await db.collection('users').add({
        data: {
          username,
          password,
          randomInfo,
          createTime: db.serverDate()
        }
      })
      
      return { code: 200, message: '注册成功' }
      
    } else if (type === 'saveSession') {
      // 保存会话数据到data集合
      await db.collection('data').add({
        data: {
          ...sessionData,
          saveTime: db.serverDate()
        }
      });
      
      return { code: 200, message: '会话保存成功' };
      
    } else if (type === 'getSessions') {
      // 获取当前用户的所有会话
      const res = await db.collection('data')
        .where({ username })
        .orderBy('loginTime', 'desc')
        .get();
      
      return { 
        code: 200, 
        data: res.data 
      };
      
    }
    // 在现有的云函数中添加新分支
// 修改 getSessionDetail 部分
else if (type === 'getSessionDetail') {
    // 获取指定会话的详情 - 使用 where 条件查询 sessionId 字段
    const { sessionId } = event;
    const res = await db.collection('data')
      .where({
        sessionId: sessionId  // 使用 sessionId 字段查询
      })
      .get();
    
    if (res.data.length === 0) {
      return { code: 404, message: '会话不存在' };
    }
    
    // 返回找到的第一条记录
    return { 
      code: 200, 
      data: res.data[0] 
    };
  }
  // 在云函数中添加删除功能分支
else if (type === 'deleteSessions') {
    const { sessionIds } = event;
    
    try {
      // 批量删除会话记录
      const db = cloud.database();
      const _ = db.command;
      
      const res = await db.collection('data')
        .where({
          sessionId: _.in(sessionIds)
        })
        .remove();
      
      return { 
        code: 200, 
        message: `成功删除 ${res.deleted} 条会话记录` 
      };
    } catch (err) {
      return { code: 500, message: '删除失败: ' + err.message };
    }
  }
  } catch (err) {
    return { code: 500, message: '服务器错误: ' + err.message }
  }
}