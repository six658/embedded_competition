import {ElNotification} from "element-plus";

export const getTimeElNotification=()=>{
    let hour = new Date().getHours()
    let title=""
    if(hour<=11&&hour>=6)
        title="早上好"
    else if(hour<=14&&hour>11)
        title="中午好"
    else if(hour<=18&&hour>14)
        title="下午好"
    else
        title="晚上好"
    ElNotification.success({
        title:title,
        message:"登录成功"
    })
}