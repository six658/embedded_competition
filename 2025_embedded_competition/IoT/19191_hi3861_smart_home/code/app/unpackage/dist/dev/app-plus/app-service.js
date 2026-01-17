if (typeof Promise !== "undefined" && !Promise.prototype.finally) {
  Promise.prototype.finally = function(callback) {
    const promise = this.constructor;
    return this.then(
      (value) => promise.resolve(callback()).then(() => value),
      (reason) => promise.resolve(callback()).then(() => {
        throw reason;
      })
    );
  };
}
;
if (typeof uni !== "undefined" && uni && uni.requireGlobal) {
  const global = uni.requireGlobal();
  ArrayBuffer = global.ArrayBuffer;
  Int8Array = global.Int8Array;
  Uint8Array = global.Uint8Array;
  Uint8ClampedArray = global.Uint8ClampedArray;
  Int16Array = global.Int16Array;
  Uint16Array = global.Uint16Array;
  Int32Array = global.Int32Array;
  Uint32Array = global.Uint32Array;
  Float32Array = global.Float32Array;
  Float64Array = global.Float64Array;
  BigInt64Array = global.BigInt64Array;
  BigUint64Array = global.BigUint64Array;
}
;
if (uni.restoreGlobal) {
  uni.restoreGlobal(Vue, weex, plus, setTimeout, clearTimeout, setInterval, clearInterval);
}
(function(vue) {
  "use strict";
  function formatAppLog(type, filename, ...args) {
    if (uni.__log__) {
      uni.__log__(type, filename, ...args);
    } else {
      console[type].apply(console, [...args, filename]);
    }
  }
  function request(url, method, data = {}, headers = {}, timeout = 1e3) {
    return new Promise((resolve, reject) => {
      uni.request({
        url,
        method,
        data,
        header: {
          ...headers,
          "Content-Type": "application/json",
          "Cache-Control": "no-cache",
          "Pragma": "no-cache"
        },
        timeout,
        success: (res) => {
          if (res.statusCode >= 200 && res.statusCode < 300) {
            resolve(res);
          } else if (res.statusCode === 401) {
            reject(new Error("认证失效，请重新登录"));
          } else {
            reject(new Error(`请求失败，状态码: ${res.statusCode}`));
          }
        },
        fail: (err) => {
          if (err.errMsg.includes("timeout")) {
            reject(new Error("请求超时，请检查网络连接"));
          } else if (err.errMsg.includes("request:fail")) {
            reject(new Error("网络连接失败，请检查网络设置"));
          } else {
            reject(err);
          }
        }
      });
    });
  }
  const _export_sfc = (sfc, props) => {
    const target = sfc.__vccOpts || sfc;
    for (const [key, val] of props) {
      target[key] = val;
    }
    return target;
  };
  const HUAWEI_CLOUD_CONFIG = {
    project_name: "cn-north-4",
    project_id: "685ca2a1d582f200183528ae",
    domain_name: "hid_v_mj7d26dp7gmqm",
    username: "wxl",
    password: "ngh20231430203",
    iam_endpoint: "https://iam.cn-north-4.myhuaweicloud.com",
    iotdm_endpoint: "https://8ff3458960.st1.iotda-app.cn-north-4.myhuaweicloud.com",
    device_id: "685ca2a1d582f200183528ae_hi3861_led"
  };
  const _sfc_main$1 = {
    data() {
      return {
        // 环境配置
        isProduction: false,
        baseUrl: "http://localhost:8080/api",
        // 连接状态
        connectionStatus: "disconnected",
        // disconnected/connecting/connected/error
        connectionStatusText: "连接中...",
        reconnectAttempts: 0,
        maxReconnectAttempts: 5,
        latency: 0,
        lastPingTime: 0,
        animationTimers: {},
        // 用于存储动画定时器
        // 监控数据
        temperature: "暂无数据",
        humidity: "暂无数据",
        light: "暂无数据",
        cy: "未知",
        updateTime: "未获取到数据",
        isLoading: true,
        isRefreshing: false,
        // 设备状态
        kongtvalue: "未知",
        kongtTemp: 26,
        fengsvalue: "未知",
        duojivalue: "未知",
        socketvalueKitchen: "未知",
        shuihvalue: "未知",
        beepvalue: "未知",
        lightvalueIndexLiving: 0,
        lightvalueIndexBedroom: 0,
        waterTemp: 50,
        // 步态识别状态
        gaitStatus: {
          id1: "",
          id2: "",
          id3: ""
        },
        // 儿童检测报警
        showChildAlert: false,
        lastChildAlertTime: 0,
        // 陌生人检测报警
        showStrangerAlert: false,
        lastStrangerAlertTime: 0,
        // 自动应用预设
        autoApplyPreset: true,
        lastManualControlTime: 0,
        manualControlTimeout: 3e5,
        // 场景预设
        presets: {
          id1: {
            kongt: "开启",
            fengs: "关闭",
            livingLed: "关闭",
            bedroomLed: "冷光"
          },
          id2: {
            kongt: "关闭",
            shuih: "开启",
            livingLed: "暖光",
            bedroomLed: "关闭"
          }
        },
        // 历史记录
        historyRecords: [],
        activeHistoryTab: "all",
        // 当前标签页
        currentTab: "monitor",
        // 华为云相关
        token: null,
        lastTokenTime: 0,
        tokenExpireTime: 36e5,
        refreshInterval: 5e3,
        refreshTimer: null,
        fastCheckTimer: null,
        socket: null,
        // 设备加载状态
        deviceLoading: {
          kongt: false,
          fengs: false,
          duoji: false,
          relay: false,
          ledd: false,
          leddd: false,
          shuih: false,
          beep: false
        },
        // LED模式
        lightvalues: ["关闭", "冷光", "暖光", "白光"],
        // 设备URL映射
        deviceUrls: {
          kongt: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands",
          leddd: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands",
          ledd: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands",
          fengs: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands",
          duoji: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands",
          relay: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands",
          shuih: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_ledd/commands",
          beep: "https://4fca647850.st1.iotda-app.cn-north-4.myhuaweicloud.com:443/v5/iot/0c55e01637a44287afa2fb69420d47ed/devices/685ca2a1d582f200183528ae_hi3861_led/commands"
        }
      };
    },
    computed: {
      filteredHistory() {
        if (this.activeHistoryTab === "all")
          return this.historyRecords;
        return this.historyRecords.filter((item) => item.type === this.activeHistoryTab);
      },
      isManualControlActive() {
        return Date.now() - this.lastManualControlTime < this.manualControlTimeout;
      }
    },
    onLoad() {
      this.initData();
    },
    onShow() {
      this.setupRealTimeUpdates();
    },
    onHide() {
      this.stopRefreshTimer();
    },
    onUnload() {
      this.stopRefreshTimer();
      Object.values(this.animationTimers).forEach((timer) => {
        clearTimeout(timer);
      });
    },
    methods: {
      // 数值动画效果 - 修改为兼容APP的版本
      animateValue(type, oldValue, newValue) {
        if (this.animationTimers[type]) {
          clearTimeout(this.animationTimers[type]);
        }
        if (oldValue === "暂无数据" || oldValue === "获取失败") {
          this[`${type}`] = newValue;
          return;
        }
        if (type === "temperature" || type === "humidity" || type === "light") {
          const duration = 1e3;
          const startTime = Date.now();
          const startValue = parseFloat(oldValue);
          const endValue = parseFloat(newValue);
          const animate = () => {
            const now = Date.now();
            const progress = Math.min((now - startTime) / duration, 1);
            const easeOutQuad = progress * (2 - progress);
            const currentValue = startValue + (endValue - startValue) * easeOutQuad;
            this[`${type}`] = type === "light" ? Math.round(currentValue).toLocaleString() : currentValue.toFixed(1);
            if (progress < 1) {
              this.animationTimers[type] = setTimeout(animate, 16);
            }
          };
          animate();
        } else {
          this[`${type}`] = newValue;
        }
      },
      // 其他方法保持不变...
      // ...（保持原有的所有其他方法不变）
      // 初始化数据
      async initData() {
        this.isLoading = true;
        this.updateConnectionStatus("connecting", "正在初始化...");
        try {
          const tokenInfo = await this.getTokenFromStorage();
          if (tokenInfo && this.isTokenValid(tokenInfo)) {
            this.token = tokenInfo.token;
            this.lastTokenTime = tokenInfo.timestamp;
          } else {
            await this.getNewToken();
          }
          await this.getDeviceProperties();
          this.setupRealTimeUpdates();
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:567", "初始化数据失败:", error);
          this.updateConnectionStatus("disconnected", "连接失败: " + error.message);
          this.temperature = "获取失败";
          this.humidity = "获取失败";
          this.light = "获取失败";
          setTimeout(() => this.initData(), 5e3);
        } finally {
          this.isLoading = false;
        }
      },
      // 设置实时更新
      setupRealTimeUpdates() {
        this.stopRefreshTimer();
        if (this.isProduction && typeof WebSocket !== "undefined") {
          this.startWebSocketConnection();
        } else {
          this.startPollingRefresh();
        }
        this.startBackgroundCheck();
      },
      // 启动WebSocket连接
      startWebSocketConnection() {
        if (this.socket)
          return;
        this.updateConnectionStatus("connecting", "正在建立实时连接...");
        try {
          const wsUrl = this.baseUrl.replace("http", "ws") + "/realtime";
          this.socket = new WebSocket(wsUrl);
          this.socket.onopen = () => {
            formatAppLog("log", "at pages/index/index.vue:605", "WebSocket连接已建立");
            this.reconnectAttempts = 0;
            this.updateConnectionStatus("connected", "实时连接已建立");
            this.socket.send(JSON.stringify({
              type: "auth",
              token: this.token
            }));
            this.startHeartbeat();
          };
          this.socket.onmessage = (event) => {
            const data = JSON.parse(event.data);
            if (data.type === "update") {
              this.handleDeviceUpdate(data.payload);
            } else if (data.type === "ping") {
              this.socket.send(JSON.stringify({ type: "pong" }));
            } else if (data.type === "pong") {
              this.latency = Date.now() - this.lastPingTime;
            }
          };
          this.socket.onclose = () => {
            formatAppLog("log", "at pages/index/index.vue:631", "WebSocket连接关闭");
            this.updateConnectionStatus("disconnected", "连接断开，尝试重连...");
            this.socket = null;
            if (this.reconnectAttempts < this.maxReconnectAttempts) {
              this.reconnectAttempts++;
              setTimeout(() => this.startWebSocketConnection(), 2e3 * this.reconnectAttempts);
            } else {
              this.updateConnectionStatus("disconnected", "连接失败，切换到轮询模式");
              this.startPollingRefresh();
            }
          };
          this.socket.onerror = (error) => {
            formatAppLog("error", "at pages/index/index.vue:645", "WebSocket错误:", error);
            this.updateConnectionStatus("error", "连接错误: " + error.message);
            this.socket.close();
          };
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:651", "建立WebSocket连接失败:", error);
          this.updateConnectionStatus("error", "无法建立实时连接");
          this.startPollingRefresh();
        }
      },
      // 启动心跳检测
      startHeartbeat() {
        if (this.heartbeatTimer)
          clearInterval(this.heartbeatTimer);
        this.heartbeatTimer = setInterval(() => {
          if (this.socket && this.socket.readyState === WebSocket.OPEN) {
            this.lastPingTime = Date.now();
            this.socket.send(JSON.stringify({ type: "ping" }));
          }
        }, 1e4);
      },
      // 启动轮询刷新
      startPollingRefresh() {
        this.stopRefreshTimer();
        this.updateConnectionStatus("connected", "使用轮询模式更新数据");
        this.refreshTimer = setInterval(() => {
          this.getDeviceProperties();
        }, this.refreshInterval);
      },
      // 启动后台检查
      startBackgroundCheck() {
        this.fastCheckTimer = setInterval(() => {
          this.checkConnection();
        }, 2e3);
      },
      // 检查连接状态
      checkConnection() {
        if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
          this.getNewToken();
        }
        if (this.isProduction && this.socket === null && this.reconnectAttempts < this.maxReconnectAttempts) {
          this.startWebSocketConnection();
        }
      },
      // 手动刷新
      manualRefresh() {
        if (this.isRefreshing)
          return;
        this.isRefreshing = true;
        this.getDeviceProperties().finally(() => {
          setTimeout(() => {
            this.isRefreshing = false;
          }, 1e3);
        });
      },
      // 更新连接状态
      updateConnectionStatus(status, text) {
        this.connectionStatus = status;
        this.connectionStatusText = text || {
          disconnected: "连接断开",
          connecting: "连接中...",
          connected: "已连接",
          error: "连接错误"
        }[status];
      },
      // 停止所有刷新
      stopRefreshTimer() {
        if (this.refreshTimer) {
          clearInterval(this.refreshTimer);
          this.refreshTimer = null;
        }
        if (this.fastCheckTimer) {
          clearInterval(this.fastCheckTimer);
          this.fastCheckTimer = null;
        }
        if (this.heartbeatTimer) {
          clearInterval(this.heartbeatTimer);
          this.heartbeatTimer = null;
        }
        if (this.socket) {
          this.socket.close();
          this.socket = null;
        }
      },
      // 从本地存储获取Token
      getTokenFromStorage() {
        return new Promise((resolve) => {
          uni.getStorage({
            key: "huaweiCloudToken",
            success: (res) => resolve(res.data),
            fail: () => resolve(null)
          });
        });
      },
      // 保存Token到本地存储
      saveTokenToStorage(token) {
        const tokenInfo = {
          token,
          timestamp: Date.now()
        };
        uni.setStorage({
          key: "huaweiCloudToken",
          data: tokenInfo
        });
        this.lastTokenTime = Date.now();
        return tokenInfo;
      },
      // 检查Token是否有效
      isTokenValid(tokenInfo) {
        if (!tokenInfo)
          return false;
        return Date.now() - tokenInfo.timestamp < this.tokenExpireTime;
      },
      // 获取新Token
      async getNewToken() {
        const authPayload = {
          "auth": {
            "identity": {
              "methods": ["password"],
              "password": {
                "user": {
                  "name": HUAWEI_CLOUD_CONFIG.username,
                  "password": HUAWEI_CLOUD_CONFIG.password,
                  "domain": {
                    "name": HUAWEI_CLOUD_CONFIG.domain_name
                  }
                }
              }
            },
            "scope": {
              "project": {
                "name": HUAWEI_CLOUD_CONFIG.project_name
              }
            }
          }
        };
        try {
          const res = await request(`${HUAWEI_CLOUD_CONFIG.iam_endpoint}/v3/auth/tokens`, "POST", authPayload);
          const token = res.header["X-Subject-Token"];
          if (!token)
            throw new Error("获取Token失败");
          this.token = token;
          this.saveTokenToStorage(token);
          this.updateConnectionStatus("connected", "认证成功");
          return token;
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:810", "获取Token失败:", error);
          this.updateConnectionStatus("error", "认证失败: " + error.message);
          throw error;
        }
      },
      // 获取设备属性
      async getDeviceProperties() {
        if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
          await this.getNewToken();
        }
        const propertiesUrl = `${HUAWEI_CLOUD_CONFIG.iotdm_endpoint}/v5/iot/${HUAWEI_CLOUD_CONFIG.project_id}/devices/${HUAWEI_CLOUD_CONFIG.device_id}/shadow`;
        try {
          const res = await request(propertiesUrl, "GET", { service_id: "test1" }, {
            "X-Auth-Token": this.token
          });
          const shuxing = res.data.shadow[0].reported.properties;
          if (!shuxing)
            throw new Error("未包含设备属性数据");
          this.handleDeviceUpdate(shuxing);
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:835", "获取设备属性失败:", error);
          if (error.message.includes("401")) {
            uni.removeStorage({ key: "huaweiCloudToken" });
            this.token = null;
            this.lastTokenTime = 0;
            this.updateConnectionStatus("disconnected", "认证失效，正在重新登录...");
            this.getNewToken();
          } else {
            this.updateConnectionStatus("error", "数据更新失败: " + error.message);
          }
        }
      },
      // 处理设备更新
      handleDeviceUpdate(shuxing) {
        var _a, _b, _c, _d, _e, _f, _g, _h;
        this.animateValue("temperature", this.temperature, shuxing.temperature);
        this.animateValue("humidity", this.humidity, shuxing.humidity);
        this.animateValue("light", this.light, shuxing.light);
        this.updatePersonStatus(shuxing.cy);
        this.kongtvalue = ((_a = shuxing.kongt) == null ? void 0 : _a.value) ? "开启" : "关闭";
        this.fengsvalue = ((_b = shuxing.fengs) == null ? void 0 : _b.value) ? "开启" : "关闭";
        this.duojivalue = ((_c = shuxing.duoji) == null ? void 0 : _c.value) ? "开启" : "关闭";
        this.socketvalueKitchen = ((_d = shuxing.relay) == null ? void 0 : _d.value) ? "开启" : "关闭";
        this.shuihvalue = ((_e = shuxing.shuih) == null ? void 0 : _e.value) ? "开启" : "关闭";
        this.beepvalue = ((_f = shuxing.beep) == null ? void 0 : _f.value) ? "开启" : "关闭";
        this.lightvalueIndexLiving = ((_g = shuxing.leddd) == null ? void 0 : _g.value) !== void 0 ? parseInt(shuxing.leddd.value) : 0;
        this.lightvalueIndexBedroom = ((_h = shuxing.ledd) == null ? void 0 : _h.value) !== void 0 ? parseInt(shuxing.ledd.value) : 0;
        this.updateTime = (/* @__PURE__ */ new Date()).toLocaleString();
        this.addHistoryRecord("环境传感器", "数据更新", "成功", "sensor");
        this.updateConnectionStatus("connected", "数据已更新");
      },
      // 更新人员身份和步态识别状态
      updatePersonStatus(cy) {
        this.cy = cy || "未知";
        if (cy === 1) {
          this.gaitStatus = { id1: "ID1", id2: "", id3: "" };
          if (this.autoApplyPreset && !this.isManualControlActive) {
            this.applyPreset("id1");
          }
        } else if (cy === 2) {
          this.gaitStatus = { id1: "", id2: "ID2", id3: "" };
          if (this.autoApplyPreset && !this.isManualControlActive) {
            this.applyPreset("id2");
          }
        } else if (cy === 3) {
          this.gaitStatus = { id1: "", id2: "", id3: "儿童" };
          this.handleChildDetection();
        } else if (cy === 0) {
          this.gaitStatus = { id1: "", id2: "", id3: "" };
          this.handleStrangerDetection();
        } else {
          this.gaitStatus = { id1: "", id2: "", id3: "" };
        }
      },
      // 处理儿童检测
      async handleChildDetection() {
        const now = Date.now();
        if (now - this.lastChildAlertTime < 3e4)
          return;
        this.lastChildAlertTime = now;
        this.showChildAlert = true;
        this.addHistoryRecord("安全系统", "检测到儿童进入厨房", "警告", "alert");
        try {
          this.deviceLoading.beep = true;
          await this.sendDeviceCommandAsync("beep", { value: "ON" });
          this.addHistoryRecord("蜂鸣器", "触发报警", "成功", "alert");
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:917", "触发蜂鸣器失败:", error);
          this.addHistoryRecord("蜂鸣器", "触发报警失败", "失败", "alert");
        } finally {
          this.deviceLoading.beep = false;
        }
        try {
          this.deviceLoading.duoji = true;
          await this.sendDeviceCommandAsync("duoji", { value: "OFF" });
          this.duojivalue = "关闭";
          this.addHistoryRecord("燃气", "自动关闭(儿童保护)", "成功", "alert");
          this.deviceLoading.relay = true;
          await this.sendDeviceCommandAsync("relay", { value: "OFF" });
          this.socketvalueKitchen = "关闭";
          this.addHistoryRecord("厨房插座", "自动关闭(儿童保护)", "成功", "alert");
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:935", "关闭厨房设备失败:", error);
          this.addHistoryRecord("安全系统", "关闭厨房设备失败", "失败", "alert");
        } finally {
          this.deviceLoading.duoji = false;
          this.deviceLoading.relay = false;
        }
      },
      // 处理陌生人检测
      handleStrangerDetection() {
        const now = Date.now();
        if (now - this.lastStrangerAlertTime < 3e4)
          return;
        this.lastStrangerAlertTime = now;
        this.showStrangerAlert = true;
        this.addHistoryRecord("安全系统", "检测到陌生人", "警告", "alert");
      },
      // 发送蜂鸣器控制命令
      sendBeepCommand(command) {
        this.beepvalue = command === "ON" ? "开启" : "关闭";
        this.lastManualControlTime = Date.now();
        const historyId = this.addHistoryRecord("蜂鸣器", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.beep = true;
        this.sendDeviceCommandAsync("beep", { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:967", "发送蜂鸣器命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.beep = false;
        });
      },
      // 处理陌生人报警弹窗
      async handleStrangerAlert(shouldAlarm) {
        this.showStrangerAlert = false;
        if (shouldAlarm) {
          const historyId = this.addHistoryRecord("安全系统", "检测到陌生人触发报警", "处理中", "alert");
          try {
            this.deviceLoading.beep = true;
            await this.sendDeviceCommandAsync("beep", { value: "ON" });
            this.updateHistoryRecord(historyId, "成功");
            setTimeout(async () => {
              try {
                await this.sendDeviceCommandAsync("beep", { value: "OFF" });
                this.addHistoryRecord("蜂鸣器", "自动关闭报警", "成功", "alert");
              } catch (error) {
                formatAppLog("error", "at pages/index/index.vue:993", "关闭蜂鸣器失败:", error);
                this.addHistoryRecord("蜂鸣器", "自动关闭报警失败", "失败", "alert");
              } finally {
                this.deviceLoading.beep = false;
              }
            }, 5e3);
            uni.showToast({
              title: "已触发报警",
              icon: "success"
            });
          } catch (error) {
            formatAppLog("error", "at pages/index/index.vue:1005", "触发蜂鸣器失败:", error);
            this.updateHistoryRecord(historyId, "失败");
            uni.showToast({
              title: "报警失败",
              icon: "none"
            });
          } finally {
            this.deviceLoading.beep = false;
          }
        } else {
          this.addHistoryRecord("安全系统", "检测到陌生人未报警", "已忽略", "alert");
        }
      },
      // 处理报警弹窗确认按钮
      async handleAlertConfirm() {
        try {
          this.deviceLoading.beep = true;
          await this.sendDeviceCommandAsync("beep", { value: "OFF" });
          this.addHistoryRecord("蜂鸣器", "关闭报警", "成功", "alert");
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:1026", "关闭蜂鸣器失败:", error);
          this.addHistoryRecord("蜂鸣器", "关闭报警失败", "失败", "alert");
        } finally {
          this.deviceLoading.beep = false;
          this.showChildAlert = false;
        }
      },
      // 应用预设
      async applyPreset(presetId) {
        if (this.isManualControlActive) {
          uni.showToast({
            title: "手动控制中，预设不生效",
            icon: "none"
          });
          return;
        }
        const preset = this.presets[presetId];
        if (!preset)
          return;
        const historyId = this.addHistoryRecord("场景预设", `应用${presetId}预设`, "处理中", "preset", presetId);
        try {
          if (presetId === "id1") {
            await Promise.all([
              this.sendkongtCommand("ON"),
              this.sendFengsCommand("OFF"),
              this.setLightvalue("living", 0),
              this.setLightvalue("bedroom", 1)
            ]);
            this.kongtTemp = 26;
          } else if (presetId === "id2") {
            await Promise.all([
              this.sendkongtCommand("OFF"),
              this.sendshuihCommand("ON"),
              this.setLightvalue("living", 2),
              this.setLightvalue("bedroom", 0)
            ]);
          }
          this.updateHistoryRecord(historyId, "成功");
          uni.showToast({
            title: `预设${presetId}应用成功`,
            icon: "success"
          });
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:1073", "应用预设失败:", error);
          this.updateHistoryRecord(historyId, "失败");
          uni.showToast({
            title: `预设应用失败`,
            icon: "none"
          });
        }
      },
      // 切换自动应用预设
      toggleAutoApply(e) {
        this.autoApplyPreset = e.detail.value;
        uni.showToast({
          title: this.autoApplyPreset ? "已开启自动应用" : "已关闭自动应用",
          icon: "none"
        });
      },
      // 发送空调控制命令
      sendkongtCommand(command) {
        this.kongtvalue = command === "ON" ? "开启" : "关闭";
        this.lastManualControlTime = Date.now();
        const historyId = this.addHistoryRecord("空调", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.kongt = true;
        this.sendDeviceCommandAsync("kongt", { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1105", "发送空调命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.kongt = false;
        });
      },
      // 增加空调温度
      increasekongtTemp() {
        if (this.kongtTemp < 30) {
          this.kongtTemp += 1;
          this.lastManualControlTime = Date.now();
          if (this.kongtvalue === "开启") {
            this.sendkongtCommand("ON");
          }
        }
      },
      // 降低空调温度
      decreasekongtTemp() {
        if (this.kongtTemp > 16) {
          this.kongtTemp -= 1;
          this.lastManualControlTime = Date.now();
          if (this.kongtvalue === "开启") {
            this.sendkongtCommand("ON");
          }
        }
      },
      // 发送风扇控制命令
      sendFengsCommand(command) {
        this.fengsvalue = command === "ON" ? "开启" : "关闭";
        this.lastManualControlTime = Date.now();
        const historyId = this.addHistoryRecord("风扇", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.fengs = true;
        this.sendDeviceCommandAsync("fengs", { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1149", "发送风扇命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.fengs = false;
        });
      },
      // 发送燃气控制命令
      sendduojiCommand(command) {
        this.duojivalue = command === "ON" ? "开启" : "关闭";
        this.lastManualControlTime = Date.now();
        const historyId = this.addHistoryRecord("燃气", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.duoji = true;
        this.sendDeviceCommandAsync("duoji", { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1171", "发送燃气命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.duoji = false;
        });
      },
      // 发送插座控制命令
      sendSocketCommand(area, command) {
        const device = area === "kitchen" ? "relay" : "socketLiving";
        this.lastManualControlTime = Date.now();
        this.socketvalueKitchen = command === "ON" ? "开启" : "关闭";
        const historyId = this.addHistoryRecord("厨房插座", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.relay = true;
        this.sendDeviceCommandAsync(device, { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1195", "发送插座命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.relay = false;
        });
      },
      // 设置烧水温度
      sendshuihCommand(command) {
        this.shuihvalue = command === "ON" ? "开启" : "关闭";
        this.lastManualControlTime = Date.now();
        const historyId = this.addHistoryRecord("烧水壶", `${command === "ON" ? "开启" : "关闭"}`, "已发送", "control");
        this.deviceLoading.shuih = true;
        this.sendDeviceCommandAsync("shuih", { value: command }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1217", "发送烧水壶命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading.shuih = false;
        });
      },
      // 设置灯光模式
      setLightvalue(area, index) {
        if (area === "living") {
          this.lightvalueIndexLiving = index;
        } else {
          this.lightvalueIndexBedroom = index;
        }
        this.lastManualControlTime = Date.now();
        const modeNames = ["关闭", "冷光", "暖光", "白光"];
        const historyId = this.addHistoryRecord(
          area === "living" ? "客厅LED灯" : "卧室LED灯",
          `切换为${modeNames[index]}`,
          "已发送",
          "control"
        );
        const device = area === "living" ? "leddd" : "ledd";
        this.deviceLoading[device] = true;
        this.sendDeviceCommandAsync(device, { value: index }).then(() => {
          this.updateHistoryRecord(historyId, "成功");
        }).catch((error) => {
          formatAppLog("error", "at pages/index/index.vue:1251", "发送灯光命令失败:", error);
          this.updateHistoryRecord(historyId, "失败");
        }).finally(() => {
          this.deviceLoading[device] = false;
        });
      },
      // 异步发送设备命令
      async sendDeviceCommandAsync(device, params) {
        if (!this.token || !this.isTokenValid({ token: this.token, timestamp: this.lastTokenTime })) {
          await this.getNewToken();
        }
        try {
          const commandUrl = this.deviceUrls[device] || `${HUAWEI_CLOUD_CONFIG.iotdm_endpoint}/v5/iot/${HUAWEI_CLOUD_CONFIG.project_id}/devices/${HUAWEI_CLOUD_CONFIG.device_id}/commands`;
          const deviceId = device.includes("led") ? "685ca2a1d582f200183528ae_ledd" : HUAWEI_CLOUD_CONFIG.device_id;
          const commandPayload = {
            "service_id": "attribute",
            "command_name": device,
            "paras": params,
            "object_device_id": deviceId,
            "callback_url": ""
          };
          const res = await request(commandUrl, "POST", commandPayload, {
            "X-Auth-Token": this.token
          });
          return res;
        } catch (error) {
          formatAppLog("error", "at pages/index/index.vue:1283", "发送命令:", error);
          let errorMsg = `发送命令: ${error.message}`;
          if (error.message.includes("400")) {
            errorMsg = "命令格式错误";
          } else if (error.message.includes("401")) {
            errorMsg = "认证失败，请重新登录";
            uni.removeStorage({ key: "huaweiCloudToken" });
            this.token = null;
            this.lastTokenTime = 0;
          }
          uni.showToast({
            title: errorMsg,
            icon: "none"
          });
          throw error;
        }
      },
      // 添加历史记录并返回ID
      addHistoryRecord(device, action, value, type, personId) {
        const id = type + Date.now();
        const now = /* @__PURE__ */ new Date();
        this.historyRecords.unshift({
          id,
          time: now.toISOString(),
          device,
          action,
          value,
          type,
          personId,
          temperature: this.temperature,
          humidity: this.humidity
        });
        if (this.historyRecords.length > 50) {
          this.historyRecords.pop();
        }
        return id;
      },
      // 更新历史记录状态
      updateHistoryRecord(id, value) {
        const recordIndex = this.historyRecords.findIndex((item) => item.id === id);
        if (recordIndex !== -1) {
          this.$set(this.historyRecords[recordIndex], "value", value);
        }
      },
      // 获取设备名称
      getDeviceName(device) {
        const names = {
          kongt: "空调",
          fengs: "风扇",
          duoji: "燃气",
          relay: "厨房插座",
          leddd: "客厅LED灯",
          ledd: "卧室LED灯",
          shuih: "烧水壶",
          beep: "蜂鸣器"
        };
        return names[device] || device;
      },
      // 格式化时间显示为月日分
      formatTime(timeStr) {
        if (!timeStr)
          return "";
        const date = new Date(timeStr);
        if (isNaN(date.getTime()))
          return timeStr;
        const month = date.getMonth() + 1;
        const day = date.getDate();
        const hours = date.getHours();
        const minutes = date.getMinutes();
        return `${month}月${day}日 ${hours}:${minutes.toString().padStart(2, "0")}`;
      },
      // 获取人员ID
      getPersonId(item) {
        if (item.personId)
          return item.personId;
        if (item.type === "preset")
          return item.presetId || "-";
        return this.cy || "未知";
      },
      // 获取动作文本
      getActionText(item) {
        if (item.action)
          return item.action;
        if (item.device && item.value) {
          return `${item.device} ${item.value}`;
        }
        return "-";
      }
    }
  };
  function _sfc_render(_ctx, _cache, $props, $setup, $data, $options) {
    return vue.openBlock(), vue.createElementBlock("view", { class: "container" }, [
      vue.createCommentVNode(" 数据监控界面 "),
      $data.currentTab === "monitor" ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 0,
        class: "monitor-view"
      }, [
        vue.createElementVNode("view", { class: "title" }, "智能家居监控中心"),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["connection-status", $data.connectionStatus])
          },
          [
            vue.createTextVNode(
              vue.toDisplayString($data.connectionStatusText) + " ",
              1
              /* TEXT */
            ),
            $data.connectionStatus === "connected" ? (vue.openBlock(), vue.createElementBlock(
              "text",
              {
                key: 0,
                class: "connection-latency"
              },
              vue.toDisplayString($data.latency) + "ms",
              1
              /* TEXT */
            )) : vue.createCommentVNode("v-if", true)
          ],
          2
          /* CLASS */
        ),
        $data.isLoading ? (vue.openBlock(), vue.createElementBlock("view", {
          key: 0,
          class: "loading"
        }, "加载中...")) : (vue.openBlock(), vue.createElementBlock("view", {
          key: 1,
          class: "data-container"
        }, [
          vue.createElementVNode("view", { class: "data-grid" }, [
            vue.createElementVNode("view", { class: "data-card" }, [
              vue.createElementVNode("text", { class: "data-icon" }, "🌡️"),
              vue.createElementVNode("text", { class: "data-label" }, "温度"),
              vue.createElementVNode(
                "text",
                { class: "data-value" },
                vue.toDisplayString($data.temperature) + "°C",
                1
                /* TEXT */
              )
            ]),
            vue.createElementVNode("view", { class: "data-card" }, [
              vue.createElementVNode("text", { class: "data-icon" }, "💧"),
              vue.createElementVNode("text", { class: "data-label" }, "湿度"),
              vue.createElementVNode(
                "text",
                { class: "data-value" },
                vue.toDisplayString($data.humidity) + "%",
                1
                /* TEXT */
              )
            ]),
            vue.createElementVNode("view", { class: "data-card" }, [
              vue.createElementVNode("text", { class: "data-icon" }, "🔆"),
              vue.createElementVNode("text", { class: "data-label" }, "光照"),
              vue.createElementVNode(
                "text",
                { class: "data-value" },
                vue.toDisplayString($data.light) + "lux",
                1
                /* TEXT */
              )
            ]),
            vue.createElementVNode("view", { class: "data-card" }, [
              vue.createElementVNode("text", { class: "data-icon" }, "👤"),
              vue.createElementVNode("text", { class: "data-label" }, "人员身份"),
              vue.createElementVNode(
                "text",
                { class: "data-value" },
                vue.toDisplayString($data.cy || "未知"),
                1
                /* TEXT */
              )
            ])
          ]),
          vue.createElementVNode(
            "view",
            { class: "update-time" },
            "最后更新: " + vue.toDisplayString($data.updateTime),
            1
            /* TEXT */
          ),
          vue.createElementVNode("button", {
            class: "refresh-btn",
            onClick: _cache[0] || (_cache[0] = (...args) => $options.manualRefresh && $options.manualRefresh(...args)),
            disabled: $data.isRefreshing
          }, vue.toDisplayString($data.isRefreshing ? "刷新中..." : "手动刷新"), 9, ["disabled"])
        ]))
      ])) : vue.createCommentVNode("v-if", true),
      vue.createCommentVNode(" 设备控制界面 "),
      $data.currentTab === "control" ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 1,
        class: "control-view"
      }, [
        vue.createElementVNode("view", { class: "title" }, "设备控制中心"),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["connection-status", $data.connectionStatus])
          },
          vue.toDisplayString($data.connectionStatusText),
          3
          /* TEXT, CLASS */
        ),
        vue.createCommentVNode(" 客厅设备区域 "),
        vue.createElementVNode("view", { class: "control-section" }, [
          vue.createElementVNode("view", { class: "section-title" }, "客厅设备"),
          vue.createElementVNode("view", { class: "control-grid" }, [
            vue.createCommentVNode(" 空调控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "❄️"),
              vue.createElementVNode("text", { class: "control-label" }, "空调"),
              vue.createElementVNode("view", { class: "temp-control" }, [
                vue.createElementVNode("button", {
                  class: "temp-btn",
                  onClick: _cache[1] || (_cache[1] = (...args) => $options.decreasekongtTemp && $options.decreasekongtTemp(...args))
                }, "-"),
                vue.createElementVNode(
                  "text",
                  { class: "temp-value" },
                  vue.toDisplayString($data.kongtTemp) + "°C",
                  1
                  /* TEXT */
                ),
                vue.createElementVNode("button", {
                  class: "temp-btn",
                  onClick: _cache[2] || (_cache[2] = (...args) => $options.increasekongtTemp && $options.increasekongtTemp(...args))
                }, "+")
              ]),
              vue.createElementVNode("view", { class: "control-buttons" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-on", { "active": $data.kongtvalue === "开启" }]),
                  disabled: $data.deviceLoading.kongt,
                  onClick: _cache[3] || (_cache[3] = ($event) => $options.sendkongtCommand("ON"))
                }, "开启", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-off", { "active": $data.kongtvalue === "关闭" }]),
                  disabled: $data.deviceLoading.kongt,
                  onClick: _cache[4] || (_cache[4] = ($event) => $options.sendkongtCommand("OFF"))
                }, "关闭", 10, ["disabled"])
              ])
            ]),
            vue.createCommentVNode(" 风扇控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "🌀"),
              vue.createElementVNode("text", { class: "control-label" }, "风扇"),
              vue.createElementVNode("view", { class: "control-buttons" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-on", { "active": $data.fengsvalue === "开启" }]),
                  disabled: $data.deviceLoading.fengs,
                  onClick: _cache[5] || (_cache[5] = ($event) => $options.sendFengsCommand("ON"))
                }, "开启", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-off", { "active": $data.fengsvalue === "关闭" }]),
                  disabled: $data.deviceLoading.fengs,
                  onClick: _cache[6] || (_cache[6] = ($event) => $options.sendFengsCommand("OFF"))
                }, "关闭", 10, ["disabled"])
              ])
            ]),
            vue.createCommentVNode(" 烧水控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "♨️"),
              vue.createElementVNode("text", { class: "control-label" }, "烧水壶"),
              vue.createElementVNode("view", { class: "water-temp-select" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-on", { "active": $data.shuihvalue === "开启" }]),
                  disabled: $data.deviceLoading.shuih,
                  onClick: _cache[7] || (_cache[7] = ($event) => $options.sendshuihCommand("ON"))
                }, "开启", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-off", { "active": $data.shuihvalue === "关闭" }]),
                  disabled: $data.deviceLoading.shuih,
                  onClick: _cache[8] || (_cache[8] = ($event) => $options.sendshuihCommand("OFF"))
                }, "关闭", 10, ["disabled"])
              ])
            ]),
            vue.createCommentVNode(" 客厅LED灯控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "💡"),
              vue.createElementVNode("text", { class: "control-label" }, "客厅灯光"),
              vue.createElementVNode("view", { class: "light-selector-vertical" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexLiving === 0 }]),
                  disabled: $data.deviceLoading.leddd,
                  onClick: _cache[9] || (_cache[9] = ($event) => $options.setLightvalue("living", 0))
                }, "关闭", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexLiving === 1 }]),
                  disabled: $data.deviceLoading.leddd,
                  onClick: _cache[10] || (_cache[10] = ($event) => $options.setLightvalue("living", 1))
                }, "冷光", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexLiving === 2 }]),
                  disabled: $data.deviceLoading.leddd,
                  onClick: _cache[11] || (_cache[11] = ($event) => $options.setLightvalue("living", 2))
                }, "暖光", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexLiving === 3 }]),
                  disabled: $data.deviceLoading.leddd,
                  onClick: _cache[12] || (_cache[12] = ($event) => $options.setLightvalue("living", 3))
                }, "白光", 10, ["disabled"])
              ])
            ])
          ])
        ]),
        vue.createCommentVNode(" 卧室设备区域 "),
        vue.createElementVNode("view", { class: "control-section" }, [
          vue.createElementVNode("view", { class: "section-title" }, "卧室设备"),
          vue.createElementVNode("view", { class: "control-grid" }, [
            vue.createCommentVNode(" 卧室LED灯控制 "),
            vue.createElementVNode("view", { class: "control-cardd" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "💡"),
              vue.createElementVNode("text", { class: "control-label" }, "卧室灯光"),
              vue.createElementVNode("view", { class: "light-selector-horizontal stretched" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexBedroom === 0 }]),
                  disabled: $data.deviceLoading.ledd,
                  onClick: _cache[13] || (_cache[13] = ($event) => $options.setLightvalue("bedroom", 0))
                }, "关闭", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexBedroom === 1 }]),
                  disabled: $data.deviceLoading.ledd,
                  onClick: _cache[14] || (_cache[14] = ($event) => $options.setLightvalue("bedroom", 1))
                }, "暖光", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexBedroom === 2 }]),
                  disabled: $data.deviceLoading.ledd,
                  onClick: _cache[15] || (_cache[15] = ($event) => $options.setLightvalue("bedroom", 2))
                }, "冷光", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["light-btn", { "active": $data.lightvalueIndexBedroom === 3 }]),
                  disabled: $data.deviceLoading.ledd,
                  onClick: _cache[16] || (_cache[16] = ($event) => $options.setLightvalue("bedroom", 3))
                }, "白光", 10, ["disabled"])
              ])
            ])
          ])
        ]),
        vue.createCommentVNode(" 厨房设备区域 "),
        vue.createElementVNode("view", { class: "control-section" }, [
          vue.createElementVNode("view", { class: "section-title" }, "厨房设备"),
          vue.createElementVNode("view", { class: "control-grid" }, [
            vue.createCommentVNode(" 燃气控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "🔥"),
              vue.createElementVNode("text", { class: "control-label" }, "燃气"),
              vue.createElementVNode("view", { class: "control-buttons" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-on", { "active": $data.duojivalue === "开启" }]),
                  disabled: $data.deviceLoading.duoji,
                  onClick: _cache[17] || (_cache[17] = ($event) => $options.sendduojiCommand("ON"))
                }, "开启", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-off", { "active": $data.duojivalue === "关闭" }]),
                  disabled: $data.deviceLoading.duoji,
                  onClick: _cache[18] || (_cache[18] = ($event) => $options.sendduojiCommand("OFF"))
                }, "关闭", 10, ["disabled"])
              ])
            ]),
            vue.createCommentVNode(" 厨房插座控制 "),
            vue.createElementVNode("view", { class: "control-card" }, [
              vue.createElementVNode("text", { class: "control-icon" }, "🔌"),
              vue.createElementVNode("text", { class: "control-label" }, "厨房插座"),
              vue.createElementVNode("view", { class: "control-buttons" }, [
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-on", { "active": $data.socketvalueKitchen === "开启" }]),
                  disabled: $data.deviceLoading.relay,
                  onClick: _cache[19] || (_cache[19] = ($event) => $options.sendSocketCommand("kitchen", "ON"))
                }, "开启", 10, ["disabled"]),
                vue.createElementVNode("button", {
                  class: vue.normalizeClass(["btn-off", { "active": $data.socketvalueKitchen === "关闭" }]),
                  disabled: $data.deviceLoading.relay,
                  onClick: _cache[20] || (_cache[20] = ($event) => $options.sendSocketCommand("kitchen", "OFF"))
                }, "关闭", 10, ["disabled"])
              ])
            ]),
            vue.createCommentVNode(" 陌生人区域 "),
            vue.createElementVNode("view", { class: "control-sections" }, [
              vue.createElementVNode("view", { class: "section-title" }, "手动报警区域"),
              vue.createElementVNode("view", { class: "control-grid" }, [
                vue.createCommentVNode(" 蜂鸣器控制 "),
                vue.createElementVNode("view", { class: "control-card" }, [
                  vue.createElementVNode("text", { class: "control-icon" }, "🚨"),
                  vue.createElementVNode("text", { class: "control-label" }, "陌生人报警"),
                  vue.createElementVNode("view", { class: "control-buttons" }, [
                    vue.createElementVNode("button", {
                      class: vue.normalizeClass(["btn-on", { "active": $data.beepvalue === "开启" }]),
                      disabled: $data.deviceLoading.beep,
                      onClick: _cache[21] || (_cache[21] = ($event) => $options.sendBeepCommand("ON"))
                    }, "开启", 10, ["disabled"]),
                    vue.createElementVNode("button", {
                      class: vue.normalizeClass(["btn-off", { "active": $data.beepvalue === "关闭" }]),
                      disabled: $data.deviceLoading.beep,
                      onClick: _cache[22] || (_cache[22] = ($event) => $options.sendBeepCommand("OFF"))
                    }, "关闭", 10, ["disabled"])
                  ])
                ])
              ])
            ])
          ])
        ])
      ])) : vue.createCommentVNode("v-if", true),
      vue.createCommentVNode(" 个性化界面 "),
      $data.currentTab === "personal" ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 2,
        class: "personal-view"
      }, [
        vue.createElementVNode("view", { class: "title" }, "智能场景设置"),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["connection-status", $data.connectionStatus])
          },
          vue.toDisplayString($data.connectionStatusText),
          3
          /* TEXT, CLASS */
        ),
        vue.createElementVNode("view", { class: "gait-section" }, [
          vue.createElementVNode("view", { class: "section-title" }, "步态识别身份"),
          vue.createElementVNode("view", { class: "gait-status" }, [
            $data.gaitStatus.id1 ? (vue.openBlock(), vue.createElementBlock("view", {
              key: 0,
              class: "gait-item"
            }, [
              vue.createElementVNode("text", { class: "gait-id" }, "身份"),
              vue.createElementVNode(
                "text",
                { class: "gait-status-text" },
                vue.toDisplayString($data.gaitStatus.id1),
                1
                /* TEXT */
              )
            ])) : vue.createCommentVNode("v-if", true),
            $data.gaitStatus.id2 ? (vue.openBlock(), vue.createElementBlock("view", {
              key: 1,
              class: "gait-item"
            }, [
              vue.createElementVNode("text", { class: "gait-id" }, "身份"),
              vue.createElementVNode(
                "text",
                { class: "gait-status-text" },
                vue.toDisplayString($data.gaitStatus.id2),
                1
                /* TEXT */
              )
            ])) : vue.createCommentVNode("v-if", true),
            $data.gaitStatus.id3 ? (vue.openBlock(), vue.createElementBlock("view", {
              key: 2,
              class: "gait-item"
            }, [
              vue.createElementVNode("text", { class: "gait-id" }, "身份"),
              vue.createElementVNode(
                "text",
                { class: "gait-status-text" },
                vue.toDisplayString($data.gaitStatus.id3),
                1
                /* TEXT */
              )
            ])) : vue.createCommentVNode("v-if", true),
            !$data.gaitStatus.id1 && !$data.gaitStatus.id2 && !$data.gaitStatus.id3 ? (vue.openBlock(), vue.createElementBlock("view", {
              key: 3,
              class: "gait-item"
            }, [
              vue.createElementVNode("text", { class: "gait-id" }, "身份"),
              vue.createElementVNode("text", { class: "gait-id" }, "未知")
            ])) : vue.createCommentVNode("v-if", true)
          ])
        ]),
        vue.createCommentVNode(" 场景预设 "),
        vue.createElementVNode("view", { class: "scene-presets-section" }, [
          vue.createElementVNode("view", { class: "section-title" }, "场景预设"),
          vue.createCommentVNode(" ID1预设 "),
          vue.createElementVNode("view", { class: "preset-card" }, [
            vue.createElementVNode("view", { class: "preset-header" }, [
              vue.createElementVNode("text", { class: "preset-title" }, "ID1 预设"),
              vue.createElementVNode("button", {
                class: "preset-btn",
                onClick: _cache[23] || (_cache[23] = ($event) => $options.applyPreset("id1"))
              }, "应用")
            ]),
            vue.createElementVNode("view", { class: "preset-content" }, [
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "空调:"),
                vue.createElementVNode("text", { class: "preset-value" }, "开启 (26°C)")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "风扇:"),
                vue.createElementVNode("text", { class: "preset-value" }, "关闭")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "客厅LED:"),
                vue.createElementVNode("text", { class: "preset-value" }, "关闭")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "卧室LED:"),
                vue.createElementVNode("text", { class: "preset-value" }, "冷光")
              ])
            ])
          ]),
          vue.createCommentVNode(" ID2预设 "),
          vue.createElementVNode("view", { class: "preset-card" }, [
            vue.createElementVNode("view", { class: "preset-header" }, [
              vue.createElementVNode("text", { class: "preset-title" }, "ID2 预设"),
              vue.createElementVNode("button", {
                class: "preset-btn",
                onClick: _cache[24] || (_cache[24] = ($event) => $options.applyPreset("id2"))
              }, "应用")
            ]),
            vue.createElementVNode("view", { class: "preset-content" }, [
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "空调:"),
                vue.createElementVNode("text", { class: "preset-value" }, "关闭")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "水壶:"),
                vue.createElementVNode("text", { class: "preset-value" }, "开启 (60°C)")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "风扇:"),
                vue.createElementVNode("text", { class: "preset-value" }, "开启 ")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "客厅LED:"),
                vue.createElementVNode("text", { class: "preset-value" }, "暖光")
              ]),
              vue.createElementVNode("view", { class: "preset-item" }, [
                vue.createElementVNode("text", { class: "preset-label" }, "卧室LED:"),
                vue.createElementVNode("text", { class: "preset-value" }, "关闭")
              ])
            ])
          ]),
          vue.createCommentVNode(" 自动应用开关 "),
          vue.createElementVNode("view", { class: "auto-apply-section" }, [
            vue.createElementVNode("view", { class: "auto-apply-title" }, "自动应用预设"),
            vue.createElementVNode("view", { class: "auto-apply-switch" }, [
              vue.createElementVNode("text", { class: "auto-apply-label" }, "检测到人员时自动应用"),
              vue.createElementVNode("switch", {
                checked: $data.autoApplyPreset,
                onChange: _cache[25] || (_cache[25] = (...args) => $options.toggleAutoApply && $options.toggleAutoApply(...args))
              }, null, 40, ["checked"])
            ])
          ])
        ])
      ])) : vue.createCommentVNode("v-if", true),
      vue.createCommentVNode(" 历史记录界面 "),
      $data.currentTab === "history" ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 3,
        class: "history-view"
      }, [
        vue.createElementVNode("view", { class: "title" }, "设备操作历史"),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["connection-status", $data.connectionStatus])
          },
          vue.toDisplayString($data.connectionStatusText),
          3
          /* TEXT, CLASS */
        ),
        vue.createElementVNode("view", { class: "history-tabs" }, [
          vue.createElementVNode(
            "view",
            {
              class: vue.normalizeClass(["history-tab", $data.activeHistoryTab === "all" ? "active" : ""]),
              onClick: _cache[26] || (_cache[26] = ($event) => $data.activeHistoryTab = "all")
            },
            "全部",
            2
            /* CLASS */
          ),
          vue.createElementVNode(
            "view",
            {
              class: vue.normalizeClass(["history-tab", $data.activeHistoryTab === "control" ? "active" : ""]),
              onClick: _cache[27] || (_cache[27] = ($event) => $data.activeHistoryTab = "control")
            },
            "控制",
            2
            /* CLASS */
          ),
          vue.createElementVNode(
            "view",
            {
              class: vue.normalizeClass(["history-tab", $data.activeHistoryTab === "preset" ? "active" : ""]),
              onClick: _cache[28] || (_cache[28] = ($event) => $data.activeHistoryTab = "preset")
            },
            "预设",
            2
            /* CLASS */
          )
        ]),
        vue.createElementVNode("view", { class: "history-table-container" }, [
          vue.createElementVNode("view", { class: "history-table-header" }, [
            vue.createElementVNode("view", { class: "history-table-col" }, "时间"),
            vue.createElementVNode("view", { class: "history-table-col" }, "人员ID"),
            vue.createElementVNode("view", { class: "history-table-col" }, "动作"),
            vue.createElementVNode("view", { class: "history-table-col" }, "温度"),
            vue.createElementVNode("view", { class: "history-table-col" }, "湿度")
          ]),
          vue.createElementVNode("view", { class: "history-table-body" }, [
            (vue.openBlock(true), vue.createElementBlock(
              vue.Fragment,
              null,
              vue.renderList($options.filteredHistory, (item, index) => {
                return vue.openBlock(), vue.createElementBlock("view", {
                  key: index,
                  class: "history-table-row"
                }, [
                  vue.createElementVNode(
                    "view",
                    { class: "history-table-col" },
                    vue.toDisplayString($options.formatTime(item.time)),
                    1
                    /* TEXT */
                  ),
                  vue.createElementVNode(
                    "view",
                    { class: "history-table-col" },
                    vue.toDisplayString($options.getPersonId(item)),
                    1
                    /* TEXT */
                  ),
                  vue.createElementVNode(
                    "view",
                    { class: "history-table-col" },
                    vue.toDisplayString($options.getActionText(item)),
                    1
                    /* TEXT */
                  ),
                  vue.createElementVNode(
                    "view",
                    { class: "history-table-col" },
                    vue.toDisplayString(item.temperature || "-") + "°C",
                    1
                    /* TEXT */
                  ),
                  vue.createElementVNode(
                    "view",
                    { class: "history-table-col" },
                    vue.toDisplayString(item.humidity || "-") + "%",
                    1
                    /* TEXT */
                  )
                ]);
              }),
              128
              /* KEYED_FRAGMENT */
            )),
            $options.filteredHistory.length === 0 ? (vue.openBlock(), vue.createElementBlock("view", {
              key: 0,
              class: "no-data"
            }, "暂无历史记录")) : vue.createCommentVNode("v-if", true)
          ])
        ])
      ])) : vue.createCommentVNode("v-if", true),
      vue.createCommentVNode(" 底部标签栏 "),
      vue.createElementVNode("view", { class: "tab-bar" }, [
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["tab-item", { active: $data.currentTab === "monitor" }]),
            onClick: _cache[29] || (_cache[29] = ($event) => $data.currentTab = "monitor")
          },
          [
            vue.createElementVNode("text", { class: "tab-icon" }, "📊"),
            vue.createElementVNode("text", { class: "tab-text" }, "显示")
          ],
          2
          /* CLASS */
        ),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["tab-item", { active: $data.currentTab === "control" }]),
            onClick: _cache[30] || (_cache[30] = ($event) => $data.currentTab = "control")
          },
          [
            vue.createElementVNode("text", { class: "tab-icon" }, "🎛️"),
            vue.createElementVNode("text", { class: "tab-text" }, "控制")
          ],
          2
          /* CLASS */
        ),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["tab-item", { active: $data.currentTab === "personal" }]),
            onClick: _cache[31] || (_cache[31] = ($event) => $data.currentTab = "personal")
          },
          [
            vue.createElementVNode("text", { class: "tab-icon" }, "✨"),
            vue.createElementVNode("text", { class: "tab-text" }, "个性化")
          ],
          2
          /* CLASS */
        ),
        vue.createElementVNode(
          "view",
          {
            class: vue.normalizeClass(["tab-item", { active: $data.currentTab === "history" }]),
            onClick: _cache[32] || (_cache[32] = ($event) => $data.currentTab = "history")
          },
          [
            vue.createElementVNode("text", { class: "tab-icon" }, "📜"),
            vue.createElementVNode("text", { class: "tab-text" }, "历史")
          ],
          2
          /* CLASS */
        )
      ]),
      vue.createCommentVNode(" 儿童检测报警弹窗 "),
      $data.showChildAlert ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 4,
        class: "alert-modal"
      }, [
        vue.createElementVNode("view", { class: "alert-content" }, [
          vue.createElementVNode("view", { class: "alert-icon" }, "⚠️"),
          vue.createElementVNode("view", { class: "alert-title" }, "安全警告"),
          vue.createElementVNode("view", { class: "alert-message" }, "检测到儿童进入厨房！"),
          vue.createElementVNode("view", { class: "alert-submessage" }, "已自动关闭燃气和厨房插座"),
          vue.createElementVNode("button", {
            class: "alert-button",
            onClick: _cache[33] || (_cache[33] = (...args) => $options.handleAlertConfirm && $options.handleAlertConfirm(...args))
          }, "确定")
        ])
      ])) : vue.createCommentVNode("v-if", true),
      vue.createCommentVNode(" 陌生人检测报警弹窗 "),
      $data.showStrangerAlert ? (vue.openBlock(), vue.createElementBlock("view", {
        key: 5,
        class: "alert-modal"
      }, [
        vue.createElementVNode("view", { class: "alert-content" }, [
          vue.createElementVNode("view", { class: "alert-icon" }, "👤"),
          vue.createElementVNode("view", { class: "alert-title" }, "陌生人警告"),
          vue.createElementVNode("view", { class: "alert-message" }, "检测到陌生人！"),
          vue.createElementVNode("view", { class: "alert-submessage" }, "是否触发报警？"),
          vue.createElementVNode("view", { class: "alert-buttons" }, [
            vue.createElementVNode("button", {
              class: "alert-button alert-button-no",
              onClick: _cache[34] || (_cache[34] = ($event) => $options.handleStrangerAlert(false))
            }, "否"),
            vue.createElementVNode("button", {
              class: "alert-button alert-button-yes",
              onClick: _cache[35] || (_cache[35] = ($event) => $options.handleStrangerAlert(true))
            }, "是")
          ])
        ])
      ])) : vue.createCommentVNode("v-if", true)
    ]);
  }
  const PagesIndexIndex = /* @__PURE__ */ _export_sfc(_sfc_main$1, [["render", _sfc_render], ["__file", "C:/Users/hp/Desktop/APP-test/test555/pages/index/index.vue"]]);
  __definePage("pages/index/index", PagesIndexIndex);
  const _sfc_main = {
    onLaunch: function() {
      formatAppLog("log", "at App.vue:4", "App Launch");
    },
    onShow: function() {
      formatAppLog("log", "at App.vue:7", "App Show");
    },
    onHide: function() {
      formatAppLog("log", "at App.vue:10", "App Hide");
    }
  };
  const App = /* @__PURE__ */ _export_sfc(_sfc_main, [["__file", "C:/Users/hp/Desktop/APP-test/test555/App.vue"]]);
  function createApp() {
    const app = vue.createVueApp(App);
    return {
      app
    };
  }
  const { app: __app__, Vuex: __Vuex__, Pinia: __Pinia__ } = createApp();
  uni.Vuex = __Vuex__;
  uni.Pinia = __Pinia__;
  __app__.provide("__globalStyles", __uniConfig.styles);
  __app__._component.mpType = "app";
  __app__._component.render = () => {
  };
  __app__.mount("#app");
})(Vue);
