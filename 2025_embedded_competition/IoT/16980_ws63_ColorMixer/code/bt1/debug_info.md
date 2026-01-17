# SLE RGB客户端调试信息

## 问题描述
同样的代码昨天显示"写入正常"，今天传输RGB就显示"写入失败"。

## 问题原因分析

### 1. 缺少写入确认回调函数
**问题**: 在 `sle_rgb_client_stub.c` 中，SSAP回调注册函数缺少了 `write_cfm_cb` 回调函数。

**影响**: 当客户端发送START_RGB命令时，无法收到写入确认，导致显示"写入失败"。

**修复**: 已添加 `sle_write_cfm_cbk` 回调函数并注册到SSAP回调中。

### 2. MAC地址匹配问题
**问题**: 客户端硬编码的目标MAC地址可能与服务器端实际MAC地址不匹配。

**原因**: 服务器端会优先从NV存储读取MAC地址，如果NV存储中有不同的地址，客户端就无法找到服务器。

**解决方案**: 
- 添加了调试信息，显示扫描到的设备MAC地址和目标MAC地址
- 如果MAC地址不匹配，需要更新客户端中的 `g_target_mac` 数组

## 修复内容

### 1. 添加写入确认回调函数
```c
static void sle_write_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_write_result_t *write_result, errcode_t status)
{
    (void)conn_id;
    (void)write_result;
    printf("[SLE RGB] 写入确认 - 客户端:%d, 状态:%d\r\n", client_id, status);
    if (status == 0) {
        printf("[SLE RGB] 命令发送成功，等待RGB数据...\r\n");
    } else {
        printf("[SLE RGB] 命令发送失败，错误码: %d\r\n", status);
    }
}
```

### 2. 注册回调函数
在 `sle_ssapc_cbk_register()` 函数中添加：
```c
g_ssapc_cbk.write_cfm_cb = sle_write_cfm_cbk;
```

### 3. 增强调试信息
在扫描回调中添加MAC地址对比信息，帮助诊断连接问题。

## 测试步骤

1. **编译并烧录修复后的代码**
2. **观察串口输出**，查看以下信息：
   - 扫描到的设备MAC地址
   - 目标MAC地址
   - 是否找到匹配的设备
   - 写入确认状态

3. **如果MAC地址不匹配**，需要：
   - 查看服务器端启动时的MAC地址输出
   - 更新客户端中的 `g_target_mac` 数组

## 预期输出示例

### 正常情况：
```
[SLE RGB] 发现设备: 11:22:33:44:55:66
[SLE RGB] 目标MAC地址: 11:22:33:44:55:66
[SLE RGB] ✅ 找到目标RGB服务端，停止扫描并准备连接
[SLE RGB] 写入确认 - 客户端:0, 状态:0
[SLE RGB] 命令发送成功，等待RGB数据...
```

### MAC地址不匹配：
```
[SLE RGB] 发现设备: AA:BB:CC:DD:EE:FF
[SLE RGB] 目标MAC地址: 11:22:33:44:55:66
[SLE RGB] ⚠️ 设备MAC地址不匹配，继续扫描...
```

## 注意事项

1. 确保服务器端和客户端都正常运行
2. 检查NV存储中是否有自定义的MAC地址
3. 如果问题持续，可以尝试清除NV存储或使用固定的MAC地址 