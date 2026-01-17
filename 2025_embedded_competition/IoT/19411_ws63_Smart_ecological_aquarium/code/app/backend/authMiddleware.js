import jwt from 'jsonwebtoken';
import User from '../models/User.js';
import 'dotenv/config';

const protect = async (req, res, next) => {
  let token;

  if (
    req.headers.authorization &&
    req.headers.authorization.startsWith('Bearer')
  ) {
    try {
      // 获取 token
      token = req.headers.authorization.split(' ')[1];

      // 验证 token
      const decoded = jwt.verify(token, process.env.JWT_SECRET);

      // 获取用户信息，并附加到请求对象上
      req.user = await User.findById(decoded.id).select('-password');

      return next(); // 成功后必须 return next() 以终止函数
    } catch (error) {
      console.error('Token 验证失败:', error.message);
      return res.status(401).json({ message: '未授权，token 验证失败' });
    }
  }

  // 如果代码执行到这里，说明上面的 if 条件不满足，即没有 token
    console.error('认证失败：请求头中缺少 Bearer Token。');
  return res.status(401).json({ message: '未授权，没有提供 token' });
};

export { protect };
