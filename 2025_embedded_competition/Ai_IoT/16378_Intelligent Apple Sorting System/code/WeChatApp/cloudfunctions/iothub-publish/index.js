// const tencentcloud = require("tencentcloud-sdk-nodejs");

// const IotcloudClient = tencentcloud.iotcloud.v20210408.Client;
// const models = tencentcloud.iotcloud.v20210408.Models;

// const Credential = tencentcloud.common.Credential;
// const ClientProfile = tencentcloud.common.ClientProfile;
// const HttpProfile = tencentcloud.common.HttpProfile;

// // 云函数入口函数
// exports.main = async (event, context) => {
//   let cred = new Credential(event.SecretId, event.SecretKey);
//   let httpProfile = new HttpProfile();
//   httpProfile.endpoint = "iotcloud.tencentcloudapi.com";
//   let clientProfile = new ClientProfile();
//   clientProfile.httpProfile = httpProfile;
//   let client = new IotcloudClient(cred, "ap-guangzhou", clientProfile);
//   let req = new models.PublishMessageRequest();
//   req.Topic = event.Topic
//   req.DeviceName = event.DeviceName;
//   req.ProductId = event.ProductId;
//   req.Payload = event.Payload;

//   return new Promise((resolve, reject)=>{
//     client.PublishMessage(req, function (errMsg, response) {
//       if (errMsg) {
//         console.log(errMsg);
//         reject(errMsg)
//         return;
//       }
//       console.log(response.to_json_string());
//       resolve(response)
//     });
//   })
// }

const tencentcloud = require("tencentcloud-sdk-nodejs");

// 导入 IoT 物联网通信服务的 Client
const IotcloudClient = tencentcloud.iotcloud.v20210408.Client;


// 配置认证信息和客户端参数
const clientConfig = {
  credential: {
    secretId: "AKIDb3GG1XnnX2GEvLVO1rUryhAMJzQbWAYf",    // 从环境变量获取 SecretId
    secretKey: "sRjkUxA6lAIAl58uVszpOhjUyC9pFPIv",  // 从环境变量获取 SecretKey
  },
  region: "ap-guangzhou",  // 根据实际情况选择地域
  profile: {
    httpProfile: {
      endpoint: "iotcloud.tencentcloudapi.com",  // IoTcloud 服务的 endpoint
    },
  },
};

// 实例化客户端
const client = new IotcloudClient(clientConfig);

exports.main = async (event, context) => {

  payload = event.Payload;
  console.log(payload);

  // async function publishMessage(productId, deviceName, topic, payload) {
    const params = {
      ProductId: "TKAD2WCU3C",
      DeviceName: "Hi3861_MQTT",
      Topic: "TKAD2WCU3C/Hi3861_MQTT/data",
      Payload: JSON.stringify(payload), 
      Qos: 0,
    };
    
    // try {
    //   const response = await client.PublishMessage(params);
    //   console.log("消息发布成功:", response);
    //   return response;
    // } catch (error) {
    //   console.error("消息发布失败:", error);
    //   throw error;
    // }
  // }


    return new Promise((resolve, reject)=>{
    client.PublishMessage(params, function (errMsg, response) {
      if (errMsg) {
        console.log(errMsg);
        reject(errMsg)
        return;
      }
      console.log(response);
      resolve(response)
    });
  })

  
}


