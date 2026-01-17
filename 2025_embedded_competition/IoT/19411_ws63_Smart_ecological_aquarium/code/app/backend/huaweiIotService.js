import core from '@huaweicloud/huaweicloud-sdk-core';
import iotda from "@huaweicloud/huaweicloud-sdk-iotda";
import 'dotenv/config.js';

// 从环境变量中读取凭证和配置
// 认证用的ak和sk直接写到代码中有很大的安全风险，建议在配置文件或者环境变量中密文存放，使用时解密，确保安全；
// 本示例以ak和sk保存在环境变量中为例，运行本示例前请先在本地环境中设置环境变量HUAWEICLOUD_SDK_AK和HUAWEICLOUD_SDK_SK。
const ak = process.env.HUAWEI_IOT_AK;
const sk = process.env.HUAWEI_IOT_SK;
// endpoint：请在控制台的"总览"界面的"平台接入地址"中查看"应用侧"的https接入地址。
const rawEndpoint = process.env.HUAWEI_IOT_APP_ENDPOINT;
// 自动添加 https:// 协议前缀
const endpoint = rawEndpoint && !rawEndpoint.startsWith('http') ? `https://${rawEndpoint}` : rawEndpoint;
const project_id = process.env.HUAWEI_IOT_PROJECT_ID;
// region_id: 如果是上海一，请填写"cn-east-3"；如果是北京四，请填写"cn-north-4";如果是华南广州，请填写"cn-south-1"
const region_id = process.env.HUAWEI_IOT_REGION_ID;

// 配置跳过服务端证书验证（可选）
process.env.NODE_TLS_REJECT_UNAUTHORIZED = "0"

// 创建认证
    const credentials = new core.BasicCredentials()
                     .withAk(ak)
                     .withSk(sk)
                     // 标准版/企业版需要使用衍生算法，基础版请删除配置"withDerivedPredicate"
                     .withDerivedPredicate(core.BasicCredentials.getDefaultDerivedPredicate)
                     .withProjectId(project_id)

// 创建IoTDAClient实例并初始化
    const client = iotda.IoTDAClient.newBuilder()
        .withCredential(credentials)
                            .withEndpoint(endpoint)
                            .withRegion(new core.Region(region_id, endpoint))
        .build();
    
// 获取设备影子数据
async function getDeviceShadow(deviceId) {
    try {
        if (!client) throw new Error("华为云客户端未初始化。");
        if (!deviceId) throw new Error("未提供设备ID。");

        const request = new iotda.ShowDeviceShadowRequest();
        request.deviceId = deviceId;
        
        console.log(`正在请求设备 '${deviceId}' 的影子数据...`);
        const result = await client.showDeviceShadow(request);
        console.log("成功获取设备影子数据。");
        return result;
    } catch (ex) {
        console.error("获取设备影子数据时发生异常:", JSON.stringify(ex, null, 2));
        throw ex;
    }
}

async function sendCommandToDevice(deviceId, serviceId, commandName, params) {
    try {
        if (!client) throw new Error("华为云客户端未初始化。");
        if (!deviceId) throw new Error("未提供设备ID。");

        const request = new iotda.CreateCommandRequest();
        request.deviceId = deviceId;
        request.body = {
            service_id: serviceId,
            command_name: commandName,
            paras: params,
        };

        console.log(`正在向设备 '${deviceId}' 发送命令: ${commandName} with params: ${JSON.stringify(params)}`);
        const result = await client.createCommand(request);
        console.log("成功发送命令。");
        return result;
    } catch (ex) {
        console.error("发送命令时发生异常:", JSON.stringify(ex, null, 2));
        throw ex;
    }
}

export { getDeviceShadow, sendCommandToDevice };