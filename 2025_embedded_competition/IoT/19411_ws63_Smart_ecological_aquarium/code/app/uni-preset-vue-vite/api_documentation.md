 ### **后端API接口文档**

#### **总览**

*   **基础URL**: https://dkxttiafkrkz.sealoshzh.site/
*   **认证**: `设备控制`部分的所有接口都需要在请求头(Header)中传递JWT Token: `Authorization: Bearer <token>`。

---

### **1. 用户认证**

#### **1.1 用户注册**

-   **URL**: `/auth/register`
-   **方法**: `POST`
-   **认证**: `不需要`
-   **请求体 (Request Body)**:
    ```json
    {
      "username": "example_user",
      "password": "password123"
    }
    ```
-   **响应 (Responses)**:

    *   **`201 CREATED` (注册成功)**
        ```json
        {
          "code": 0,
          "message": "注册成功"
        }
        ```
    *   **`400 BAD REQUEST` (用户名已存在)**
        ```json
        {
          "message": "用户名已存在"
        }
        ```
    *   **`400 BAD REQUEST` (无效的用户数据)**
        > 当用户名或密码为空时，此响应目前在代码中不会触发，但作为一种可能的错误情况保留。
        ```json
        {
          "message": "无效的用户数据"
        }
        ```
    *   **`500 INTERNAL SERVER ERROR` (服务器内部错误)**
        ```json
        {
          "message": "服务器错误"
        }
        ```

#### **1.2 用户登录**

-   **URL**: `/auth/login`
-   **方法**: `POST`
-   **认证**: `不需要`
-   **请求体 (Request Body)**:
    ```json
    {
      "username": "example_user",
      "password": "password123"
    }
    ```
-   **响应 (Responses)**:

    *   **`200 OK` (登录成功)**
        ```json
        {
          "code": 0,
          "message": "登录成功",
          "data": {
            "token": "一个长长的JWT Token字符串...",
            "userId": "用户的唯一MongoDB ObjectId",
            "username": "example_user"
          }
        }
        ```
    *   **`401 UNAUTHORIZED` (用户名或密码无效)**
        ```json
        {
          "message": "无效的用户名或密码"
        }
        ```
    *   **`500 INTERNAL SERVER ERROR` (服务器内部错误)**
        ```json
        {
          "message": "服务器错误"
        }
        ```

---

### **2. 设备控制**

#### **2.1 获取设备属性**

-   **URL**: `/devices/properties`
-   **方法**: `GET`
-   **认证**: `需要 (Bearer Token)`
-   **响应 (Responses)**:

    *   **`200 OK` (获取成功)**
        > `data` 字段中的内容会根据华为云物联网平台返回的实际设备数据而变化。
        ```json
        {
          "code": 0,
          "message": "获取成功",
          "data": {
            "isOnline": true,
            "properties": {
              "temperature": 25.5,
              "humidity": 60.1
            }
          }
        }
        ```
    *   **`401 UNAUTHORIZED` (Token验证失败或未提供)**
        ```json
        {
          "message": "未授权，token 验证失败"
        }
        ```
        *或*
        ```json
        {
          "message": "未授权，没有提供 token"
        }
        ```
    *   **`500 INTERNAL SERVER ERROR` (获取设备属性失败)**
        ```json
        {
          "message": "获取设备属性失败",
          "error": "来自华为云SDK的具体错误信息..."
        }
        ```

#### **2.2 发送设备命令**

-   **URL**: `/devices/commands`
-   **方法**: `POST`
-   **认证**: `需要 (Bearer Token)`
-   **请求体 (Request Body)**:
    *示例: 打开灯*
    ```json
    {
      "serviceId": "hi3863",
      "commandName": "light",
      "payload": {
        "status": "ON"
      }
    }
    ```
-   **响应 (Responses)**:
    *   **`200 OK` (命令已成功下发)**
        ```json
        {
          "code": 0,
          "message": "命令已成功下发"
        }
        ```
    *   **`400 BAD REQUEST` (请求参数不完整)**
        ```json
        {
          "message": "请求参数不完整"
        }
        ```
    *   **`401 UNAUTHORIZED` (Token验证失败或未提供)**
        ```json
        {
          "message": "未授权，token 验证失败"
        }
        ```
    *   **`500 INTERNAL SERVER ERROR` (命令下发失败)**
        ```json
        {
          "message": "命令下发失败",
          "error": "来自华为云SDK的具体错误信息..."
        }
        ```
