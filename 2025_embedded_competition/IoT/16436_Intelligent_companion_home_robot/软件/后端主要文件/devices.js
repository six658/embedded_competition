const express = require('express');
const Device = require('../models/Device');
const DeviceGroup = require('../models/DeviceGroup');
const Scene = require('../models/Scene');
const deviceDiscovery = require('../services/deviceDiscovery');
const { authenticate } = require('../middleware/auth');
const router = express.Router();
const huaweiIot = require('../services/huaweiIotService');
const config = require('../config/huawei-dds');
const { registerDeviceBySdk } = require('../services/huaweiIotService');
const { registerDevice } = require('../services/huaweiIotService');

// 获取设备列表
router.get('/', authenticate, async (req, res) => {
  try {
    const { page = 1, limit = 10, type, room, status, search } = req.query;
    const query = {};

    // 过滤条件
    if (type) query.type = type;
    if (room) query.room = room;
    if (status) query.status = status;
    if (search) {
      query.$or = [
        { name: { $regex: search, $options: 'i' } },
        { model: { $regex: search, $options: 'i' } },
        { manufacturer: { $regex: search, $options: 'i' } }
      ];
    }

    const skip = (page - 1) * limit;
    const devices = await Device.find(query)
      .populate('room', 'name type')
      .populate('groups', 'name')
      .skip(skip)
      .limit(parseInt(limit))
      .sort({ createdAt: -1 });

    const total = await Device.countDocuments(query);

    res.json({
      success: true,
      data: {
        devices,
        pagination: {
          current: parseInt(page),
          pages: Math.ceil(total / limit),
          total
        }
      }
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 创建设备
router.post('/', authenticate, async (req, res) => {
  try {
    const deviceData = {
      ...req.body,
      deviceId: req.body.deviceId || `${req.body.type}_${Date.now()}`
    };

    const device = await Device.create(deviceData);
    await device.populate('room', 'name type');
    
    res.status(201).json({
      success: true,
      message: '设备创建成功',
      data: device
    });
  } catch (error) {
    res.status(400).json({ success: false, message: error.message });
  }
});

// 获取设备详情
router.get('/:id', authenticate, async (req, res) => {
  try {
    const device = await Device.findById(req.params.id)
      .populate('room', 'name type')
      .populate('groups', 'name description')
      .populate('scenes', 'name type');
    
    if (!device) {
      return res.status(404).json({ success: false, message: '设备不存在' });
    }
    
    res.json({
      success: true,
      data: device
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 更新设备
router.put('/:id', authenticate, async (req, res) => {
  try {
    const device = await Device.findByIdAndUpdate(
      req.params.id, 
      req.body, 
      { new: true }
    ).populate('room', 'name type');
    
    if (!device) {
      return res.status(404).json({ success: false, message: '设备不存在' });
    }
    
    res.json({
      success: true,
      message: '设备更新成功',
      data: device
    });
  } catch (error) {
    res.status(400).json({ success: false, message: error.message });
  }
});

// 删除设备
router.delete('/:id', authenticate, async (req, res) => {
  try {
    const device = await Device.findByIdAndDelete(req.params.id);
    if (!device) {
      return res.status(404).json({ success: false, message: '设备不存在' });
    }
    
    res.json({
      success: true,
      message: '设备已删除'
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 控制设备
router.post('/:id/control', authenticate, async (req, res) => {
  try {
    const { action, value } = req.body;
    const device = await Device.findById(req.params.id);
    
    if (!device) {
      return res.status(404).json({ success: false, message: '设备不存在' });
    }

    // 更新设备状态
    if (action === 'power') {
      device.currentState.power = value;
    } else if (action === 'brightness') {
      device.currentState.brightness = value;
    } else if (action === 'color') {
      device.currentState.color = value;
    } else if (action === 'lock') {
      device.currentState.locked = value;
    }

    await device.save();

    // TODO: 调用实际的设备控制接口
    // await deviceControlService.control(device.deviceId, action, value);

    res.json({
      success: true,
      message: '设备控制指令已发送',
      data: device.currentState
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 设备发现
router.post('/discover', authenticate, async (req, res) => {
  try {
    const { ipRange, timeout } = req.body;
    const devices = await deviceDiscovery.scanNetwork({ ipRange, timeout });
    
    res.json({
      success: true,
      message: '设备发现完成',
      data: devices
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 获取已发现的设备
router.get('/discover/list', authenticate, (req, res) => {
  const devices = deviceDiscovery.getDiscoveredDevices();
  res.json({
    success: true,
    data: devices
  });
});

// 验证设备连接
router.post('/:id/verify', authenticate, async (req, res) => {
  try {
    const result = await deviceDiscovery.verifyDeviceConnection(req.params.id);
    res.json({
      success: true,
      data: result
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 检查固件更新
router.post('/:id/firmware/check', authenticate, async (req, res) => {
  try {
    const result = await deviceDiscovery.checkFirmwareUpdate(req.params.id);
    res.json({
      success: true,
      data: result
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 升级固件
router.post('/:id/firmware/upgrade', authenticate, async (req, res) => {
  try {
    const { firmwareUrl } = req.body;
    const result = await deviceDiscovery.upgradeFirmware(req.params.id, firmwareUrl);
    res.json({
      success: true,
      data: result
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 设备分组相关
// 获取设备分组列表
router.get('/groups', authenticate, async (req, res) => {
  try {
    const groups = await DeviceGroup.find({
      $or: [
        { 'permissions.owner': req.user.id },
        { 'permissions.members': req.user.id },
        { 'permissions.isPublic': true }
      ]
    }).populate('devices', 'name type status');
    
    res.json({
      success: true,
      data: groups
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 创建设备分组
router.post('/groups', authenticate, async (req, res) => {
  try {
    const groupData = {
      ...req.body,
      permissions: {
        owner: req.user.id,
        members: req.body.members || [],
        isPublic: req.body.isPublic || false
      }
    };
    
    const group = await DeviceGroup.create(groupData);
    await group.populate('devices', 'name type status');
    
    res.status(201).json({
      success: true,
      message: '设备分组创建成功',
      data: group
    });
  } catch (error) {
    res.status(400).json({ success: false, message: error.message });
  }
});

// 添加设备到分组
router.post('/groups/:groupId/devices', authenticate, async (req, res) => {
  try {
    const { deviceIds } = req.body;
    const group = await DeviceGroup.findById(req.params.groupId);
    
    if (!group) {
      return res.status(404).json({ success: false, message: '分组不存在' });
    }
    
    // 检查权限
    if (group.permissions.owner.toString() !== req.user.id) {
      return res.status(403).json({ success: false, message: '无权限操作此分组' });
    }
    
    group.devices.push(...deviceIds);
    await group.save();
    await group.populate('devices', 'name type status');
    
    res.json({
      success: true,
      message: '设备已添加到分组',
      data: group
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 场景相关
// 获取场景列表
router.get('/scenes', authenticate, async (req, res) => {
  try {
    const scenes = await Scene.find({
      $or: [
        { 'permissions.owner': req.user.id },
        { 'permissions.members': req.user.id },
        { 'permissions.isPublic': true }
      ]
    }).populate('actions.device', 'name type');
    
    res.json({
      success: true,
      data: scenes
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 创建场景
router.post('/scenes', authenticate, async (req, res) => {
  try {
    const sceneData = {
      ...req.body,
      permissions: {
        owner: req.user.id,
        members: req.body.members || [],
        isPublic: req.body.isPublic || false
      }
    };
    
    const scene = await Scene.create(sceneData);
    await scene.populate('actions.device', 'name type');
    
    res.status(201).json({
      success: true,
      message: '场景创建成功',
      data: scene
    });
  } catch (error) {
    res.status(400).json({ success: false, message: error.message });
  }
});

// 执行场景
router.post('/scenes/:id/execute', authenticate, async (req, res) => {
  try {
    const scene = await Scene.findById(req.params.id);
    if (!scene) {
      return res.status(404).json({ success: false, message: '场景不存在' });
    }
    
    await scene.execute(req.user.id);
    
    res.json({
      success: true,
      message: '场景执行成功'
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 设备统计
router.get('/stats/overview', authenticate, async (req, res) => {
  try {
    const total = await Device.countDocuments();
    const online = await Device.countDocuments({ status: 'online' });
    const offline = await Device.countDocuments({ status: 'offline' });
    const error = await Device.countDocuments({ status: 'error' });

    // 按类型统计
    const byType = await Device.aggregate([
      { $group: { _id: '$type', count: { $sum: 1 } } },
      { $sort: { count: -1 } }
    ]);

    res.json({
      success: true,
      data: {
        overview: { total, online, offline, error },
        byType
      }
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 通过MAC地址查找设备
router.post('/discover/mac', authenticate, async (req, res) => {
  try {
    const { macAddress } = req.body;
    
    if (!macAddress) {
      return res.status(400).json({ 
        success: false, 
        message: 'MAC地址不能为空' 
      });
    }
    
    const device = await deviceDiscovery.findDeviceByMAC(macAddress);
    
    if (!device) {
      return res.status(404).json({ 
        success: false, 
        message: `未找到MAC地址为 ${macAddress} 的设备` 
      });
    }
    
    res.json({
      success: true,
      message: '设备查找成功',
      data: device
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 通过MAC地址添加设备
router.post('/add/mac', authenticate, async (req, res) => {
  try {
    const { macAddress, ...deviceInfo } = req.body;
    
    if (!macAddress) {
      return res.status(400).json({ 
        success: false, 
        message: 'MAC地址不能为空' 
      });
    }
    
    const device = await deviceDiscovery.addDeviceByMAC(macAddress, deviceInfo);
    
    res.status(201).json({
      success: true,
      message: '设备添加成功',
      data: device
    });
  } catch (error) {
    res.status(400).json({ success: false, message: error.message });
  }
});

// 注册摄像头并推送给前端
router.post('/register/camera', authenticate, async (req, res) => {
  try {
    const { ipAddress, macAddress, model, name, manufacturer } = req.body;

    if (!ipAddress || !macAddress || !model) {
      return res.status(400).json({ success: false, message: '缺少必要参数' });
    }

    // 组装设备数据
    const deviceData = {
      name: name || `摄像头_${macAddress.slice(-6)}`,
      type: 'camera',
      model,
      manufacturer: manufacturer || 'Espressif',
      deviceId: `esp32_${macAddress.replace(/:/g, '')}`,
      network: {
        ipAddress,
        macAddress,
        port: 80,
        protocol: 'http'
      },
      capabilities: ['video', 'capture'],
      status: 'online'
    };

    // 保存到数据库
    const device = await Device.create(deviceData);

    // 获取io实例并推送
    const io = req.app.get('io');
    if (io) {
      io.emit('device:added', device);
    }

    res.status(201).json({
      success: true,
      message: '摄像头注册并推送成功',
      data: device
    });
  } catch (error) {
    res.status(500).json({ success: false, message: error.message });
  }
});

// 注册设备到华为云IoTDA（签名+axios直调REST API）
router.post('/register', async (req, res) => {
  try {
    const result = await registerDevice(req.body);
    res.json({ success: true, data: result });
  } catch (err) {
    res.status(500).json({ success: false, message: err.message });
  }
});

// 查询设备属性（如温湿度）
router.get('/:id/properties', async (req, res) => {
  try {
    const data = await huaweiIot.getDeviceShadow(config.endpoint, config.projectId, req.params.id);
    res.json({ code: 0, data });
  } catch (err) {
    res.status(500).json({ code: 1, message: err.message });
  }
});

// 下发命令到设备
router.post('/:id/command', async (req, res) => {
  try {
    const data = await huaweiIot.sendCommand(config.endpoint, config.projectId, req.params.id, req.body);
    res.json({ code: 0, data });
  } catch (err) {
    res.status(500).json({ code: 1, message: err.message });
  }
});

// 查询设备在线状态
router.get('/:id/status', async (req, res) => {
  try {
    const status = await huaweiIot.getDeviceStatus(config.endpoint, config.projectId, req.params.id);
    res.json({ code: 0, status });
  } catch (err) {
    res.status(500).json({ code: 1, message: err.message });
  }
});

module.exports = router; 