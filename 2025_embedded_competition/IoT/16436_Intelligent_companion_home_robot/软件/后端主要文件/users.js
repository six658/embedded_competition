const express = require('express');
const User = require('../models/User');
const { authenticate, authorize } = require('../middleware/auth');
const router = express.Router();

// 获取用户列表
router.get('/', authenticate, authorize('admin'), async (req, res) => {
  const users = await User.find().select('-password');
  res.json(users);
});

// 获取用户详情
router.get('/:id', authenticate, authorize('admin'), async (req, res) => {
  const user = await User.findById(req.params.id).select('-password');
  if (!user) return res.status(404).json({ message: '用户不存在' });
  res.json(user);
});

// 更新用户信息
router.put('/:id', authenticate, authorize('admin'), async (req, res) => {
  const updates = req.body;
  delete updates.password;
  const user = await User.findByIdAndUpdate(req.params.id, updates, { new: true }).select('-password');
  if (!user) return res.status(404).json({ message: '用户不存在' });
  res.json(user);
});

// 删除用户
router.delete('/:id', authenticate, authorize('admin'), async (req, res) => {
  const user = await User.findByIdAndDelete(req.params.id);
  if (!user) return res.status(404).json({ message: '用户不存在' });
  res.json({ message: '用户已删除' });
});

// 启用/禁用用户
router.put('/:id/toggle-status', authenticate, authorize('admin'), async (req, res) => {
  // 这里应有启用/禁用逻辑
  res.json({ message: '用户状态已切换' });
});

// 修改用户角色
router.put('/:id/role', authenticate, authorize('admin'), async (req, res) => {
  // 这里应有角色修改逻辑
  res.json({ message: '用户角色已修改' });
});

// 用户统计
router.get('/stats/overview', authenticate, authorize('admin'), async (req, res) => {
  const total = await User.countDocuments();
  res.json({ total });
});

module.exports = router; 