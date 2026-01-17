<script setup>
import temperature from "@/components/dataMap/temperature.vue";
import humidity from "@/components/dataMap/humidity.vue";
import Mq2 from "@/components/dataMap/mq2.vue";
import spo2 from "@/components/dataMap/spo2.vue";
import DeviceTable from "@/components/tables/DeviceTable.vue";
import { onMounted, onUnmounted, ref, computed } from "vue";
import request from "@/utils/request";
import DeviceStore from "@/store/modules/Devices";
import { storeToRefs } from "pinia";

let store = DeviceStore();
let { currentDeviceIndex, devices } = storeToRefs(store);
let timer = null;
let DataCardForm = ref({
  name: "",
  humidity: "",
  temperature: "",
  mq2: "",
  status: "",
  hr: "",
  spo2: ""
});

// 计算当前设备是否存在
const hasCurrentDevice = computed(() => {
  return devices.value.length > 0 && currentDeviceIndex.value < devices.value.length;
});

onMounted(async () => {
  await store.refresh();
  // 定义数据展示表单
  timer = setInterval(() => {
    if (hasCurrentDevice.value) {
      request({
        url: "/getDeviceData",
        params: {
          deviceId: devices.value[currentDeviceIndex.value].deviceId
        }
      }).then(res => {
        DataCardForm.value.name = devices.value[currentDeviceIndex.value].name;
        if (res.code === 200) {
          DataCardForm.value.temperature = res.data.temperature;
          DataCardForm.value.humidity = res.data.humidity;
          DataCardForm.value.mq2 = res.data.mq2;
          DataCardForm.value.hr = res.data.hr;
          DataCardForm.value.spo2 = res.data.spo2;
          
          // 根据状态值设置状态文本和颜色
          if (res.data.status === 0) {
            DataCardForm.value.status = { text: "正常", color: "green" };
          } else if (res.data.status === 1) {
            DataCardForm.value.status = { text: "异常", color: "red" };
          } else {
            DataCardForm.value.status = { text: "未知", color: "gray" };
          }
        }
      });
    }
  }, 2000);
});

// 在组件卸载时清除定时器，防止内存泄漏
onUnmounted(() => {
  clearInterval(timer);
  timer = null;
});
</script>

<template>
  <div class="container">
    <div class="header">
      <el-text class="section-title" type="primary">固定设备信息</el-text>
    </div>
    
    <div class="device-table-container">
      <el-text size="large">设备列表</el-text>
      <deviceTable :mode='"2"'></deviceTable>
    </div>
    
    <div class="header">
      <el-text class="section-title" type="primary">当前设备状态</el-text>
    </div>
    
    <div class="data-cards-grid">
      <!-- 第一行数据卡片 -->
      <div class="card-grid-row">
        <el-card class="data-card" shadow="hover">
          <div class="card-title">设备名称</div>
          <div class="card-value">{{ DataCardForm.name || '未选择设备' }}</div>
        </el-card>
        
        <el-card class="data-card" shadow="hover">
          <div class="card-title">温度</div>
          <div class="card-value">{{ DataCardForm.temperature || '--' }}°C</div>
        </el-card>
        
        <el-card class="data-card" shadow="hover">
          <div class="card-title">湿度</div>
          <div class="card-value">{{ DataCardForm.humidity || '--' }}%</div>
        </el-card>
      </div>
      
      <!-- 第二行数据卡片 -->
      <div class="card-grid-row">
        <el-card class="data-card" shadow="hover">
          <div class="card-title">有害气体指数</div>
          <div class="card-value">{{ DataCardForm.mq2 || '--' }}</div>
        </el-card>
        
        <!-- <el-card class="data-card" shadow="hover">
          <div class="card-title">心率</div>
          <div class="card-value">{{ DataCardForm.hr || '--' }} BPM</div>
        </el-card>
        
        <el-card class="data-card" shadow="hover">
          <div class="card-title">血氧</div>
          <div class="card-value">{{ DataCardForm.spo2 || '--' }}%</div>
        </el-card> -->
      </div>
      
      <!-- 第三行数据卡片 -->
      <!-- <div class="card-grid-row">
        <el-card class="data-card status-card" shadow="hover">
          <div class="card-title">状态</div>
          <div class="card-value" :style="{ color: DataCardForm.status.color || 'gray' }">
            {{ DataCardForm.status.text || '未知' }}
          </div>
        </el-card>
      </div> -->
    </div>
    
    <div class="header">
      <el-text class="section-title" type="primary">数据图表</el-text>
    </div>
    
    <div class="charts-container">
      <div class="chart-wrapper">
        <temperature></temperature>
      </div>
      
      <div class="chart-wrapper">
        <humidity></humidity>
      </div>

      <div class="chart-wrapper">
        <spo2></spo2>
      </div> 
      <hr>
      
      <div class="chart-wrapper full-width">
        <mq2></mq2>
      </div>
    </div>
  </div>
</template>

<style scoped lang="scss">
.container {
  width: calc(100% - 60px);
  height: fit-content;
  padding: 30px;
  color: $--text-100;
  
  .header {
    margin: 20px 0;
  }
  
  .section-title {
    font-size: 30px;
    color: #5f5f5f;
    font-weight: 700;
  }
  
  .device-table-container {
    background-color: #ffffff;
    border-radius: 10px;
    margin: 20px 0;
    padding: 15px;
    box-shadow: 0 2px 12px rgba(0, 0, 0, 0.08);
    
    el-text {
      margin-bottom: 15px;
      display: block;
    }
  }
  
  .data-cards-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
    gap: 20px;
    margin: 20px 0;
    
    .card-grid-row {
      display: contents;
    }
  }
  
  .data-card {
    height: 120px;
    border-radius: 8px;
    padding: 15px;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    transition: all 0.3s ease;
    
    &:hover {
      transform: translateY(-5px);
      box-shadow: 0 5px 15px rgba(0, 0, 0, 0.1);
    }
    
    .card-title {
      font-size: 16px;
      color: #888;
    }
    
    .card-value {
      font-size: 28px;
      font-weight: 600;
      color: #5f5f5f;
      margin-top: 10px;
    }
  }
  
  .status-card {
    .card-value {
      font-size: 32px;
    }
  }
  
  .charts-container {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(400px, 1fr));
    gap: 20px;
    margin-top: 20px;
    
    .chart-wrapper {
      background-color: #fff;
      border-radius: 10px;
      padding: 15px;
      box-shadow: 0 2px 12px rgba(0, 0, 0, 0.08);
      height: 300px;
      
      &.full-width {
        grid-column: 1 / -1;
      }
    }
  }
  
  // 响应式设计
  @media (max-width: 768px) {
    .charts-container {
      grid-template-columns: 1fr;
      
      .chart-wrapper {
        width: 100%;
      }
    }
  }
}
</style>