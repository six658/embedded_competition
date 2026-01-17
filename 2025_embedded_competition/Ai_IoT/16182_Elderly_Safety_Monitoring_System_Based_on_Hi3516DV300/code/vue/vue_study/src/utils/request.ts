import axios from "axios";
import { ElMessage } from "element-plus";

const request = axios.create({
    baseURL: "http://106.14.104.38:8080",
    // baseURL: "http://127.0.0.1:8080",
    timeout: 5000,
})
// 39.99.236.16
//请求拦截器
request.interceptors.request.use(function (config) {
    return config;
})

//响应拦截器
request.interceptors.response.use((response) => {
    return response.data;
}, (error) => {
    let message = ''
    message = "错误"
    ElMessage.warning({
        message: message
    })
    console.log(error)
    return error;
})

export default request;
