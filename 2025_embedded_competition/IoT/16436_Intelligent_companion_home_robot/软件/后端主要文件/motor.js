const express = require('express');
const motorControl = require('../services/motorControl');
const motorDeviceManager = require('../services/motorDeviceManager');
const { authenticate } = require('../middleware/auth');
const router = express.Router();

// 注册电机设备
router.post('/register', authenticate, async (req, res) => {
  try {
    const deviceData = req.body;
    
    if (!deviceData.name || !deviceData.settings?.motorConfig?.pins) {
      return res.status(400).json({
        success: false,
        message: '缺少必要参数: name 和 motorConfig.pins'
      });
    }

    const device = await motorDeviceManager.registerMotorDevice(deviceData);
    
    res.status(201).json({
      success: true,
      message: '电机设备注册成功',
      data: device
    });
  } catch (error) {
    res.status(400).json({
      success: false,
      message: error.message
    });
  }
});

// 获取所有电机设备
router.get('/devices', authenticate, async (req, res) => {
  try {
    const devices = await motorDeviceManager.getMotorDevices();
    
    res.json({
      success: true,
      data: devices
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取电机设备详情
router.get('/devices/:deviceId', authenticate, async (req, res) => {
  try {
    const { deviceId } = req.params;
    const device = await motorDeviceManager.getMotorDevice(deviceId);
    
    if (!device) {
      return res.status(404).json({
        success: false,
        message: '电机设备不存在'
      });
    }
    
    res.json({
      success: true,
      data: device
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 控制电机设备
router.post('/devices/:deviceId/control', authenticate, async (req, res) => {
  try {
    const { deviceId } = req.params;
    const controlData = req.body;
    
    const device = await motorDeviceManager.controlMotorDevice(deviceId, controlData);
    
    res.json({
      success: true,
      message: '电机控制成功',
      data: device
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 更新电机设备
router.put('/devices/:deviceId', authenticate, async (req, res) => {
  try {
    const { deviceId } = req.params;
    const updateData = req.body;
    
    const device = await motorDeviceManager.updateMotorDevice(deviceId, updateData);
    
    res.json({
      success: true,
      message: '电机设备更新成功',
      data: device
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 删除电机设备
router.delete('/devices/:deviceId', authenticate, async (req, res) => {
  try {
    const { deviceId } = req.params;
    
    await motorDeviceManager.deleteMotorDevice(deviceId);
    
    res.json({
      success: true,
      message: '电机设备删除成功'
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取电机设备状态
router.get('/devices/:deviceId/status', authenticate, async (req, res) => {
  try {
    const { deviceId } = req.params;
    const status = await motorDeviceManager.getMotorDeviceStatus(deviceId);
    
    if (!status) {
      return res.status(404).json({
        success: false,
        message: '电机设备不存在'
      });
    }
    
    res.json({
      success: true,
      data: status
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取所有电机设备状态
router.get('/devices/status/all', authenticate, async (req, res) => {
  try {
    const statusList = await motorDeviceManager.getAllMotorDeviceStatus();
    
    res.json({
      success: true,
      data: statusList
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 初始化电机 (直接硬件控制，不通过设备管理)
router.post('/initialize', authenticate, async (req, res) => {
  try {
    const { motorId, config } = req.body;
    
    if (!motorId || !config) {
      return res.status(400).json({
        success: false,
        message: '缺少必要参数: motorId 和 config'
      });
    }

    // 验证配置
    const requiredPins = ['in1', 'in2', 'in3', 'in4', 'enA', 'enB'];
    for (const pin of requiredPins) {
      if (!config.pins || !config.pins[pin]) {
        return res.status(400).json({
          success: false,
          message: `缺少引脚配置: ${pin}`
        });
      }
    }

    const success = motorControl.initializeMotor(motorId, config);
    
    if (success) {
      res.json({
        success: true,
        message: '电机初始化成功',
        data: { motorId, config }
      });
    } else {
      res.status(500).json({
        success: false,
        message: '电机初始化失败'
      });
    }
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 控制电机A
router.post('/:motorId/motorA', authenticate, async (req, res) => {
  try {
    const { motorId } = req.params;
    const { direction, speed = 100 } = req.body;
    
    if (!direction) {
      return res.status(400).json({
        success: false,
        message: '缺少方向参数'
      });
    }

    if (!['forward', 'backward', 'stop'].includes(direction)) {
      return res.status(400).json({
        success: false,
        message: '无效的方向，支持: forward, backward, stop'
      });
    }

    motorControl.controlMotorA(motorId, direction, speed);
    
    res.json({
      success: true,
      message: '电机A控制成功',
      data: { motorId, motor: 'A', direction, speed }
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 控制电机B
router.post('/:motorId/motorB', authenticate, async (req, res) => {
  try {
    const { motorId } = req.params;
    const { direction, speed = 100 } = req.body;
    
    if (!direction) {
      return res.status(400).json({
        success: false,
        message: '缺少方向参数'
      });
    }

    if (!['forward', 'backward', 'stop'].includes(direction)) {
      return res.status(400).json({
        success: false,
        message: '无效的方向，支持: forward, backward, stop'
      });
    }

    motorControl.controlMotorB(motorId, direction, speed);
    
    res.json({
      success: true,
      message: '电机B控制成功',
      data: { motorId, motor: 'B', direction, speed }
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 同时控制两个电机
router.post('/:motorId/both', authenticate, async (req, res) => {
  try {
    const { motorId } = req.params;
    const { motorA, motorB } = req.body;
    
    if (!motorA && !motorB) {
      return res.status(400).json({
        success: false,
        message: '至少需要指定一个电机的控制参数'
      });
    }

    motorControl.controlBothMotors(motorId, motorA, motorB);
    
    res.json({
      success: true,
      message: '双电机控制成功',
      data: { motorId, motorA, motorB }
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 预设动作控制
router.post('/:motorId/preset/:action', authenticate, async (req, res) => {
  try {
    const { motorId, action } = req.params;
    const { speed = 100 } = req.body;
    
    if (!motorControl.presetActions[action]) {
      return res.status(400).json({
        success: false,
        message: `无效的预设动作，支持: ${Object.keys(motorControl.presetActions).join(', ')}`
      });
    }

    motorControl.presetActions[action](motorId, speed);
    
    res.json({
      success: true,
      message: `预设动作 ${action} 执行成功`,
      data: { motorId, action, speed }
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取电机状态
router.get('/:motorId/status', authenticate, async (req, res) => {
  try {
    const { motorId } = req.params;
    const status = motorControl.getMotorStatus(motorId);
    
    if (!status) {
      return res.status(404).json({
        success: false,
        message: '电机未找到或未初始化'
      });
    }
    
    res.json({
      success: true,
      data: status
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取所有电机状态
router.get('/status/all', authenticate, async (req, res) => {
  try {
    const status = motorControl.getAllMotorStatus();
    
    res.json({
      success: true,
      data: status
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 停止所有电机
router.post('/stop/all', authenticate, async (req, res) => {
  try {
    const success = motorControl.stopAllMotors();
    
    if (success) {
      res.json({
        success: true,
        message: '所有电机已停止'
      });
    } else {
      res.status(500).json({
        success: false,
        message: '停止电机失败'
      });
    }
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 停止指定电机
router.post('/:motorId/stop', authenticate, async (req, res) => {
  try {
    const { motorId } = req.params;
    
    motorControl.controlBothMotors(motorId, 
      { direction: 'stop', speed: 0 }, 
      { direction: 'stop', speed: 0 }
    );
    
    res.json({
      success: true,
      message: `电机 ${motorId} 已停止`
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取支持的预设动作
router.get('/preset/actions', authenticate, async (req, res) => {
  try {
    const actions = Object.keys(motorControl.presetActions).map(action => ({
      name: action,
      description: getActionDescription(action)
    }));
    
    res.json({
      success: true,
      data: actions
    });
  } catch (error) {
    res.status(500).json({
      success: false,
      message: error.message
    });
  }
});

// 获取动作描述
function getActionDescription(action) {
  const descriptions = {
    forward: '前进 - 两个电机同时向前',
    backward: '后退 - 两个电机同时向后',
    turnLeft: '左转 - 左电机后退，右电机前进',
    turnRight: '右转 - 左电机前进，右电机后退',
    stop: '停止 - 两个电机停止'
  };
  return descriptions[action] || '未知动作';
}

module.exports = router; 