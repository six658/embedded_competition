<template>
  <!-- 父容器占满整个视口 -->
  <view class="chart-container">
    <canvas id="echarts-canvas" canvas-id="echarts-canvas" type="2d"></canvas>
  </view>
</template>

<script>
import * as echarts from 'echarts';

export default {
  data() {
    return {
      canvasWidth: 0,
      canvasHeight: 0
    };
  },

  mounted() {
    // 获取系统信息，设置为全屏尺寸
    const systemInfo = wx.getSystemInfoSync();
    this.canvasWidth = systemInfo.windowWidth;
    this.canvasHeight = systemInfo.windowHeight * 0.9; // 90% 视口高度，留出顶部导航空间
    
    // 延迟初始化确保DOM已渲染
    setTimeout(() => {
      this.initChart();
    }, 100);
  },

  methods: {
    initChart() {
      const query = this.createSelectorQuery().in(this);
      query.select('#echarts-canvas')
        .fields({ node: true, size: true })
        .exec((res) => {
          if (!res || !res[0] || !res[0].node) {
            console.error('Canvas 节点获取失败');
            return;
          }
          
          const canvas = res[0].node;
          const ctx = canvas.getContext('2d');
          
          // 设置超高分辨率画布（3倍）
          canvas.width = this.canvasWidth * 3;
          canvas.height = this.canvasHeight * 3;
          ctx.scale(3, 3);
          
          // 创建适配小程序的 Canvas 包装器
          const canvasWrapper = {
            getContext: () => ctx,
            setAttribute: (name, value) => {},
            width: this.canvasWidth,
            height: this.canvasHeight,
            style: {},
            addEventListener: () => {},
            removeEventListener: () => {},
            clientWidth: this.canvasWidth,
            clientHeight: this.canvasHeight
          };
          
          // 初始化 ECharts
          const myChart = echarts.init(canvasWrapper, null, {
            renderer: 'canvas',
            width: this.canvasWidth,
            height: this.canvasHeight
          });
          
          // 设置图表配置（大幅调大所有元素）
          myChart.setOption({
            title: {
              text: '湿度数据统计',
              left: 'center',
              textStyle: {
                fontSize: 28, // 标题字体增大
                fontWeight: 'bold'
              }
            },
            grid: {
              top: '10%',    // 顶部边距
              left: '5%',    // 左边距
              right: '5%',   // 右边距
              bottom: '8%',  // 底部边距
              containLabel: true
            },
            xAxis: {
              type: 'category',
              data: ['周一', '周二', '周三', '周四', '周五', '周六', '周日'],
              axisLabel: {
                fontSize: 20, // 坐标轴标签增大
                rotate: 0,    // 文字旋转角度
                interval: 0   // 强制显示所有标签
              },
              axisLine: {
                lineStyle: {
                  width: 2     // 坐标轴线条加粗
                }
              },
              axisTick: {
                length: 8      // 坐标轴刻度加长
              }
            },
            yAxis: {
              type: 'value',
              axisLabel: {
                fontSize: 20  // 坐标轴标签增大
              },
              axisLine: {
                lineStyle: {
                  width: 2    // 坐标轴线条加粗
                }
              },
              splitLine: {
                lineStyle: {
                  type: 'dashed' // 网格线改为虚线
                }
              }
            },
            series: [{
              name: '湿度',
              data: [40, 67, 51, 34, 39, 30, 35],
              type: 'line',
              symbol: 'circle',  // 数据点形状
              symbolSize: 14,    // 数据点大小
              showSymbol: true,  // 强制显示所有数据点
              lineStyle: {
                width: 6,        // 线条宽度
                type: 'solid'    // 线条样式
              },
              itemStyle: {
                color: '#1890FF', // 数据点颜色
                borderWidth: 2    // 数据点边框宽度
              },
              areaStyle: {        // 填充区域
                opacity: 0.3,     // 透明度
                color: '#1890FF'  // 填充颜色
              }
            }]
          });
          
          // 存储 ECharts 实例到 Canvas 元素
          canvas.dataset.echartsInstance = myChart;
          
          // 监听窗口大小变化，动态调整图表
          wx.onWindowResize(() => {
            const systemInfo = wx.getSystemInfoSync();
            this.canvasWidth = systemInfo.windowWidth;
            this.canvasHeight = systemInfo.windowHeight * 0.9;
            
            myChart.resize({
              width: this.canvasWidth,
              height: this.canvasHeight
            });
          });
        });
    }
  },

  beforeDestroy() {
    // 组件销毁前释放 ECharts 资源
    const query = this.createSelectorQuery().in(this);
    query.select('#echarts-canvas')
      .exec((res) => {
        const canvas = res?.[0]?.node;
        const myChart = canvas?.dataset?.echartsInstance;
        
        if (myChart) {
          myChart.dispose();
          canvas.dataset.echartsInstance = null;
        }
        
        // 移除窗口大小变化监听
        wx.offWindowResize();
      });
  }
};
</script>

<style scoped>
/* 父容器占满整个视口 */
.chart-container {
  width: 100%;
  height: 100vh;  /* 占满整个屏幕高度 */
  box-sizing: border-box;
  padding: 0;     /* 移除所有内边距 */
  margin: 0;      /* 移除所有外边距 */
}

/* Canvas 元素占满父容器 */
#echarts-canvas {
  width: 100% !important;
  height: 100% !important;
}
</style>