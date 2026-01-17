<script setup>
import * as echarts from "echarts";
import { onMounted } from 'vue';
onMounted(()=>{
  let chartDom = document.getElementById('main4');
  let myChart = echarts.init(chartDom);
  let option;

  option = {
  xAxis: {
    type: 'category',
    data: ['A', 'B', 'C']
  },
  yAxis: {
    type: 'value'
  },
  series: [
    {
      data: [120, 200, 150],
      type: 'line'
    }
  ]
};

  option && myChart.setOption(option);
})


</script>

<template>
<div id="main4"></div>
</template>

<style scoped lang="scss">
#main4{
  width: 100%;
  height: 100%;
}
</style>