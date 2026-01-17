import User from '../models/User.js';
import jwt from 'jsonwebtoken';

const generateToken = (id) => {
  return jwt.sign({ id }, process.env.JWT_SECRET, {
    expiresIn: '30d',
  });
};

const registerUser = async (req, res) => {
  const { username, password } = req.body;

  try {
    const userExists = await User.findOne({ username });

    if (userExists) {
      return res.status(400).json({ message: '用户名已存在' });
    }

    const user = await User.create({
      username,
      password,
    });

    if (user) {
      res.status(201).json({
        code: 0,
        message: '注册成功',
      });
    } else {
      res.status(400).json({ message: '无效的用户数据' });
    }
  } catch (error) {
    console.error('注册失败:', error);
    res.status(500).json({ message: '服务器错误' });
  }
};

const loginUser = async (req, res) => {
  const { username, password } = req.body;

  try {
    const user = await User.findOne({ username });

    if (user && (await user.matchPassword(password))) {
      res.json({
        code: 0,
        message: '登录成功',
        data: {
          token: generateToken(user._id),
          userId: user._id,
          username: user.username,
        },
      });
    } else {
      res.status(401).json({ message: '无效的用户名或密码' });
    }
  } catch (error) {
    // 直接将错误信息返回给前端，用于调试
    res.status(500).json({ 
      message: '登录时发生服务器错误', 
      error: {
        name: error.name,
        message: error.message,
        stack: error.stack
      } 
    });
  }
};

const deleteAllUsers = async (req, res) => {
  try {
    await User.deleteMany({});
    res.status(200).json({ message: '所有用户已成功删除' });
  } catch (error) {
    console.error('删除用户失败:', error);
    res.status(500).json({ message: '服务器错误' });
  }
};

export { registerUser, loginUser, deleteAllUsers };
