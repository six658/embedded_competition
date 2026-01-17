import express from 'express';
import dotenv from 'dotenv';
import cors from 'cors';
import mongoose from 'mongoose';
import authRoutes from './src/routes/authRoutes.js';
import deviceRoutes from './src/routes/deviceRoutes.js';
import { protect } from './src/middleware/authMiddleware.js';

// 初始化
dotenv.config();
const app = express();
const PORT = process.env.PORT || 3000;

// 中间件
app.use(cors());
app.use(express.json());

// 路由
app.use('/api/auth', authRoutes);
app.use('/api/device', protect, deviceRoutes);

// 简单的根路由，用于测试服务器是否在线
app.get('/', (req, res) => {
  res.send('智能生态缸后端服务正在运行...');
});

// 全局错误处理器
app.use((err, req, res, next) => {
    console.error("全局错误处理器捕获到错误:", err.stack);
    if (!res.headersSent) {
        res.status(500).json({ message: err.message || '服务器发生未知错误' });
    }
});

// 启动函数
async function startServer() {
    try {
        console.log('正在连接到 MongoDB...');
        await mongoose.connect(process.env.MONGO_URI);
        console.log('✅ MongoDB 连接成功');

app.listen(PORT, () => {
            console.log(`🚀 服务器正在 http://localhost:${PORT} 上运行`);
});

    } catch (error) {
        console.error('❌ 启动失败:', error);
        process.exit(1);
    }
}

startServer(); 