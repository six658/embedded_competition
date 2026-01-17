import express from 'express';
import { registerUser, loginUser, deleteAllUsers } from '../controllers/authController.js';

const router = express.Router();

// @desc    注册新用户
// @route   POST /api/auth/register
router.post('/register', registerUser);

// @desc    用户登录
// @route   POST /api/auth/login
router.post('/login', loginUser);

// @desc    【临时】删除所有用户
// @route   GET /api/auth/clear-all-users
router.get('/clear-all-users', deleteAllUsers);

export default router;
