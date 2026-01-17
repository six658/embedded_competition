# 管理员用户数据结构说明

## 基础字段

| 字段名 | 类型 | 必填 | 说明 |
|--------|------|------|------|
| `_id` | String | 是 | 用户唯一标识符 |
| `username` | String | 是 | 用户名，3-20个字符，只能包含字母、数字、下划线 |
| `password` | String | 是 | 加密后的密码（SHA256） |
| `role` | String | 是 | 用户角色，管理员固定为 "admin" |
| `nickname` | String | 否 | 用户昵称，默认为用户名 |
| `email` | String | 否 | 邮箱地址 |
| `avatar` | String | 否 | 头像URL |
| `status` | String | 是 | 账户状态："active"(激活) / "disabled"(禁用) |

## 时间字段

| 字段名 | 类型 | 说明 |
|--------|------|------|
| `register_date` | Number | 注册时间戳 |
| `register_ip` | String | 注册IP地址 |
| `last_login_date` | Number | 最后登录时间戳 |
| `last_login_ip` | String | 最后登录IP地址 |
| `updated_date` | Number | 最后更新时间戳 |

## 扩展字段（管理员专用）

| 字段名 | 类型 | 说明 |
|--------|------|------|
| `permissions` | Array | 权限列表 |
| `department` | String | 所属部门 |
| `phone` | String | 联系电话 |
| `created_by` | String | 创建者 |
| `description` | String | 用户描述 |

## 权限列表说明

管理员可拥有以下权限：

- `user_management`: 用户管理权限
- `data_management`: 数据管理权限
- `system_settings`: 系统设置权限
- `device_control`: 设备控制权限
- `report_export`: 报表导出权限

## 创建管理员用户

### 方法1：直接在数据库中插入

```javascript
// 在uniCloud控制台的数据库管理中执行
db.collection('uni-id-user').add({
  username: 'admin',
  password: 'e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855', // 对应明文密码
  role: 'admin',
  nickname: '系统管理员',
  email: 'admin@greenhouse.com',
  status: 'active',
  register_date: Date.now(),
  register_ip: '127.0.0.1',
  permissions: [
    'user_management',
    'data_management', 
    'system_settings',
    'device_control',
    'report_export'
  ]
});
```

### 方法2：使用JQL查询工具

在项目的 `uniCloud-aliyun/database/JQL查询.jql` 文件中添加：

```javascript
// 创建管理员用户
db.collection('uni-id-user').add({
  username: 'admin',
  password: 'a665a45920422f9d417e4867efdc4fb8a04a1f3fff1fa07e998e86f7f7a27ae3', // 对应明文密码 "hello"
  role: 'admin',
  nickname: '系统管理员',
  email: 'admin@example.com',
  status: 'active',
  register_date: Date.now(),
  register_ip: '127.0.0.1'
});
```

## 密码加密

系统使用SHA256加密密码，可以使用以下方式生成加密密码：

```javascript
const crypto = require('crypto');
function encryptPassword(password) {
  return crypto.createHash('sha256').update(password).digest('hex');
}

// 示例
console.log(encryptPassword('admin123')); // 生成加密后的密码
```

## 常用密码对应的加密值

| 明文密码 | SHA256加密值 |
|----------|-------------|
| admin | 8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918 |
| admin123 | 240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9 |
| 123456 | 8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92 |

## 注意事项

1. **安全性**：管理员账户应使用强密码
2. **权限控制**：根据实际需求分配权限
3. **定期维护**：定期检查和更新管理员账户信息
4. **备份**：重要管理员账户应有备份方案
5. **审计**：记录管理员操作日志

## 数据库集合名称

用户数据存储在 `user` 集合中，这是uniCloud的标准用户表。