//网络工具
import { SERVER_CODE_SUCCESS } from './Api';
import http from '@ohos.net.http';
//http get 请求
export function httpRequestGet(url:string,params:any){
  let httpRequest = http.createHttp()
  let responseResult = httpRequest.request(url,{
    method:http.RequestMethod.GET,  //请求的方式
    readTimeout:1000,    //读超时的时间
    connectTimeout:1000,   //连接超时的时间
    header:{ //请求头
      'Content-Type':"application/json"
    }
  })

  let receive_code
  let receive_msg
  let receive_data

  //处理数据，并且返回对应的数据
  return responseResult.then((value)=>{
    if (value.responseCode === 200) {  //表示请求成功了
      let result = `${value.result}`//接收到了返回的数据
      console.error("返回的数据是result--->>>"+result)
      let resultJson = JSON.parse(result)
      console.error("解析后的数据是resultJson--->>>"+resultJson)
      // console.error("code--->>>"+resultJson.code)
      // console.error("msg--->>>"+resultJson.msg)

      //判断API中的code
      if (resultJson.code === SERVER_CODE_SUCCESS) {

        receive_data = resultJson.data //赋值
        console.error("msg--->>>"+resultJson.msg)
        receive_msg = resultJson.msg
        receive_code = resultJson.code
      }
      console.error("code--->>>"+resultJson.code)


    }else{
      //HTTP请求失败
      receive_code = value.responseCode
      console.error("code--->>>"+receive_code)

    }

    //返回结果
    return receive_data

  }).catch(()=>{
    return"异常"
  })

}