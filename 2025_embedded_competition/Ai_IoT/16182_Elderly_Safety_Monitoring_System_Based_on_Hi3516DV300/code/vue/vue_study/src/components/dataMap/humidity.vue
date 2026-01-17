<script setup>
import * as echarts from "echarts";
import {onMounted} from "vue";

onMounted(() => {
  let chartDom = document.getElementById('main1');
  let myChart = echarts.init(chartDom);
  let option;

  option = {
    title: {
      text: '本周湿度数据统计'
    },
    xAxis: {
      type: 'category',
      boundaryGap: false,
      data: ['周一', '周二', '周三', '周四', '周五', '周六', '周日']
    },
    yAxis: {
      type: 'value'
    },
    series: [
      {
        data: [40, 67, 51, 34, 39, 30, 35],
        type: 'line',
        areaStyle: {}
      }
    ]
  };

  option && myChart.setOption(option);
})
</script>

<template>
  <div id="main1"></div>

</template>

<style scoped lang="scss">
#main1{
  width: 100%;
  height: 100%;
}
</style>