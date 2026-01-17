import { getDeviceShadow } from './src/services/huaweiIotService.js';

async function main() {
    console.log("--- 开始独立测试华为云设备影子服务 ---");

    const deviceId = process.env.HUAWEI_IOT_DEVICE_ID;

    if (!deviceId) {
        console.error("错误：请确保 .env 文件中已设置 HUAWEI_IOT_DEVICE_ID");
        return;
    }

    try {
        console.log(`正在为设备 '${deviceId}' 请求影子数据...`);
        const shadowData = await getDeviceShadow(deviceId);
        
        console.log("\n✅ 成功获取设备影子！✅\n");
        console.log("收到的数据:");
        console.log(JSON.stringify(shadowData, null, 2));

    } catch (error) {
        console.error("\n❌ 测试失败 ❌\n");
        console.error("捕获到错误:", error.message);
        if (error.error_code || error.error_msg) {
             console.error("详细信息:", {
                errorCode: error.error_code,
                errorMsg: error.error_msg,
                requestId: error.request_id,
            });
        }
    } finally {
        console.log("\n--- 测试结束 ---");
    }
}

main(); 