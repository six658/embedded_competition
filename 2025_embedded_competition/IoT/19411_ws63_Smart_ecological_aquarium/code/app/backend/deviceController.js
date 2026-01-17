import { exec } from 'child_process';
import path from 'path';
import { fileURLToPath } from 'url';
import * as huaweiIotService from '../services/huaweiIotService.js';
import { getDeviceShadow as getShadowFromService, sendCommandToDevice } from '../services/huaweiIotService.js';

// Helper to get __dirname in ES modules
const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

const getDeviceShadow = async (req, res, next) => {
    try {
        // deviceId 现在从环境变量中获取，不再通过中间件注入
        const deviceId = process.env.HUAWEI_IOT_DEVICE_ID;
        if (!deviceId) {
            throw new Error('环境变量 HUAWEI_IOT_DEVICE_ID 未设置。');
        }
        
        // 调用重构后的服务函数，不再需要传递 client
        const shadow = await getShadowFromService(deviceId);
        
        console.log('**************************************************');
        console.log('*** [DIAGNOSTIC] RAW SHADOW DATA FROM HUAWEI CLOUD ***');
        console.log('**************************************************');
        console.log(JSON.stringify(shadow, null, 2));
        console.log('**************************************************');

        if (shadow.error_code) {
            throw new Error(`华为云平台返回错误: ${shadow.error_msg} (错误码: ${shadow.error_code})`);
        }

        // --- 数据转换逻辑 ---
        // 提取上报的属性数据，如果不存在则使用空对象
        const reportedProperties = shadow?.shadow?.[0]?.reported?.properties ?? {};

        // 定义一个转换函数来处理空气质量
        const getAirQualityStatus = (qualityValue) => {
            if (qualityValue === 'normal') {
                return '正常';
            }
            if (qualityValue === 'harmful') {
                return '有害';
            }
            // 如果值不是预期的 "normal" 或 "harmful"，返回一个默认的未知状态
            // 同时在后端打印日志，以便调试
            if (qualityValue) {
                console.warn(`[Data Transform] Unexpected air quality value received: "${qualityValue}"`);
            }
            return '未知';
        };
        
        // 准备发送给前端的最终数据
        const frontendData = {
            temperature: reportedProperties.temperature,
            humidity: reportedProperties.humidity,
            light_intensity: reportedProperties.light_intensity,
            soil_moisture: reportedProperties.soil_moisture, // 假设设备上报的字段名为 'soil_moisture'
            air: getAirQualityStatus(reportedProperties.air), // 将 air_quality 改为 air，并直接使用转换后的状态
            
            // 保留原始的影子数据，便于前端需要时进行访问或调试
            _rawShadow: shadow
        };

        res.json({
            code: 0,
            message: '获取设备影子成功',
            data: frontendData
        });
    } catch (error) {
        // 直接将错误传递给全局错误处理器
        next(error);
    }
};

const sendCommand = async (req, res, next) => {
    try {
        const deviceId = process.env.HUAWEI_IOT_DEVICE_ID;
        if (!deviceId) {
            throw new Error('环境变量 HUAWEI_IOT_DEVICE_ID 未设置。');
        }

        const { command, value } = req.body;
        const validCommands = ['atomize', 'light', 'oxygen', 'fan'];

        // 验证命令
        if (!command || !validCommands.includes(command)) {
            return res.status(400).json({ 
                code: 400,
                message: `无效的命令. 有效命令为: ${validCommands.join(', ')}` 
            });
        }
        // 验证值
        if (typeof value !== 'boolean') {
            return res.status(400).json({ 
                code: 400,
                message: '命令的值必须是布尔类型 (true/false).' 
            });
        }
        
        // 根据截图，服务ID为'hi3863'
        const serviceId = 'hi3863'; 
        // 构造下发给设备的参数，key 必须与产品模型中定义的参数名称完全一致
        const params = { "开关": value };

        console.log(`正在向华为云发送命令: serviceId='${serviceId}', command='${command}', params=${JSON.stringify(params)}`);
        const result = await sendCommandToDevice(deviceId, serviceId, command, params);

        res.status(200).json({
            code: 0,
            message: `命令 '${command}' 已成功发送。`,
            data: result
        });

    } catch (error) {
        next(error);
    }
};


export {
    getDeviceShadow,
    sendCommand,
};
