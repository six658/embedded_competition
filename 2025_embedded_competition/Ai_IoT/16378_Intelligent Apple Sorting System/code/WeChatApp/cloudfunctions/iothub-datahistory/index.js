const tencentcloud = require("tencentcloud-sdk-nodejs");

// 云函数入口函数
exports.main = async (event, context) => {
  try {
    // 1. 从事件参数获取配置信息
    const {
      secretId,
      secretKey,
      productId,
      deviceName,
      fieldName,
      startTime,
      endTime,
      limit = 20,
      offset = 0,
      order = "DESC"
    } = event;

    // 2. 初始化client配置 - 使用IotexplorerClient而非IotcloudClient
    const IotexplorerClient = tencentcloud.iotexplorer.v20190423.Client;
    const clientConfig = {
      credential: {
        secretId: "AKIDb3GG1XnnX2GEvLVO1rUryhAMJzQbWAYf",    // 从环境变量获取 SecretId
        secretKey: "sRjkUxA6lAIAl58uVszpOhjUyC9pFPIv",  // 从环境变量获取 SecretKey
      },
      region: "ap-guangzhou",
      profile: {
        httpProfile: {
          endpoint: "iotexplorer.tencentcloudapi.com"
        }
      }
    };

    // 3. 创建client实例
    const client = new IotexplorerClient(clientConfig);

    // 4. 准备请求参数
    const params = {
      ProductId: "TKAD2WCU3C",
      DeviceName: "Hi3861_MQTT",
      FieldName: "BadAppleCount",
      MinTime: 1751717000000,
      MaxTime: 1751717915000,
      // Limit: limit,
      // Offset: offset,
      // Order: order
    };

    // 5. 调用DescribeDeviceDataHistory接口
    const data = await client.DescribeDeviceDataHistory(params);
    
    return {
      statusCode: 200,
      message: "查询成功",
      data: data
    };
  } catch (error) {
    console.error("调用API失败:", error);
    return {
      statusCode: 500,
      message: "查询失败",
      error: error.message || "未知错误"
    };
  }
};  