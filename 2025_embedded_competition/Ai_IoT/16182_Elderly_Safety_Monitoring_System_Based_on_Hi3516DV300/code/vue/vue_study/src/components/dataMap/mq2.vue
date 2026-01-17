<script setup >
import * as echarts from 'echarts';
import {onMounted} from "vue";
onMounted(()=>{
  let chartDom = document.getElementById('main3');
  let myChart = echarts.init(chartDom);
  let option;

  option = {
    title: {
      text: '今日每小时最高有害气体指数'
    },
    xAxis: {
      type: 'category',
      data: ['0','1','2','3','4','5','6','7','8','9','10','11','12','13','14','15','16','17','18','19','20','21','23']
    },
    yAxis: {
      type: 'value'
    },
    series: [
      {
        data: [
          120,
          {
            value: 800,
            itemStyle: {
              color: '#a90000'
            }
          },
          150,
          80,
          70,
          110,
          130,
          150,
          80,
          70,
          110,
          130,
          150,
          80,
          90,
          70,
          110,
          130,
          150,
          80,
          70,
          110,
          130
        ],
        type: 'bar'
      }
    ]
  };

  option && myChart.setOption(option);
})


</script>

<template>
<div id="main3"></div>
</template>

<style scoped lang="scss">
#main3{
  width: 100%;
  height: 100%;
}
</style>