<script setup lang="ts">
import * as echarts from 'echarts';
import {onMounted} from "vue";

onMounted(()=>{

  let chartDom = document.getElementById('main');
  let myChart = echarts.init(chartDom);
  let option;

  option = {
    title: {
      text: '本周温度数据统计'
    },
    tooltip: {
      trigger: 'axis'
    },
    legend: {},
    toolbox: {
      show: true,
      feature: {
        dataZoom: {
          yAxisIndex: 'none'
        },
        dataView: { readOnly: false },
        magicType: { type: ['line', 'bar'] },
        restore: {},
        saveAsImage: {}
      }
    },
    xAxis: {
      type: 'category',
      boundaryGap: false,
      data: ['周一', '周二', '周三', '周四', '周五', '周六', '周日']
    },
    yAxis: {
      type: 'value',
      axisLabel: {
        formatter: '{value} °C'
      }
    },
    series: [
      {
        name: '最高',
        type: 'line',
        data: [20, 18, 13, 11, 12, 17, 25],
        markPoint: {
          data: [
            { type: 'max', name: 'Max' },
            { type: 'min', name: 'Min' }
          ]
        }
      },
      {
        name: '最低',
        type: 'line',
        data: [1, -2, 0, -7, 3, 2, 0],
        markPoint: {
          data: [
            { type: 'max', name: 'Max' },
            { type: 'min', name: 'Min' }
          ]
        }
      }
    ]
  };

  option && myChart.setOption(option);


})



</script>

<template>
 <div id="main"></div>
</template>

<style scoped lang="scss">
#main{
  width: 100%;
  height: 100%;
}
</style>