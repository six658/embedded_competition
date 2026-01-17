const express = require('express');
const Room = require('../models/Room');
const { authenticate } = require('../middleware/auth');
const router = express.Router();

// 获取房间列表
router.get('/', authenticate, async (req, res) => {
  const rooms = await Room.find();
  res.json(rooms);
});

// 创建房间
router.post('/', authenticate, async (req, res) => {
  const room = await Room.create(req.body);
  res.status(201).json(room);
});

// 获取房间详情
router.get('/:id', authenticate, async (req, res) => {
  const room = await Room.findById(req.params.id);
  if (!room) return res.status(404).json({ message: '房间不存在' });
  res.json(room);
});

// 更新房间
router.put('/:id', authenticate, async (req, res) => {
  const room = await Room.findByIdAndUpdate(req.params.id, req.body, { new: true });
  if (!room) return res.status(404).json({ message: '房间不存在' });
  res.json(room);
});

// 删除房间
router.delete('/:id', authenticate, async (req, res) => {
  const room = await Room.findByIdAndDelete(req.params.id);
  if (!room) return res.status(404).json({ message: '房间不存在' });
  res.json({ message: '房间已删除' });
});

// 房间统计
router.get('/stats/overview', authenticate, async (req, res) => {
  const total = await Room.countDocuments();
  res.json({ total });
});

module.exports = router; 