import promptAction from '@ohos.promptAction';
import { httpRequestGet } from './NetUtil';
import { ARK_SPORTS_URL } from './Api';
import { BASE_URL } from './Api';
import prompt from '@ohos.prompt';
//训练列表
export async function  getSportData(p:number,callback){
  console.error("调用了--->>>")
  prompt.showToast({message:"调用了--->>>"}) //土司
  promptAction.showToast({
    message: '更新了',
    duration: 2000
  });

  let url = `${BASE_URL}/${ARK_SPORTS_URL}` //拼接URL

  let sportData = await httpRequestGet(url,"占位") //请求并赋值

  callback.onSuccess({sportData})  //callBack


}