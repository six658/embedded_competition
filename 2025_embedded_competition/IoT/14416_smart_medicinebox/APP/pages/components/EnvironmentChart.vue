<template>
  <view class="chart-card card">
    <view class="header">
      <text class="card-title">温湿度趋势</text>
      <view class="current-data">
        <view class="data-item">
          <text class="data-label">当前温度</text>
          <text class="data-value">{{currentTemperature.toFixed(1)}}°C</text>
        </view>
        <view class="data-item">
          <text class="data-label">当前湿度</text>
          <text class="data-value">{{currentHumidity.toFixed(1)}}%</text>
        </view>
      </view>
    </view>
    
    <view class="chart-container">
      <text class="chart-subtitle">温度趋势 (°C)</text>
      <canvas 
        canvas-id="temperatureChart" 
        class="chart-canvas" 
        @touchstart="handleTouchStart" 
        @touchmove="handleTouchMove" 
        @touchend="handleTouchEnd"
        data-canvas-id="temperatureChart"
        ref="tempCanvas"
      ></canvas>
      <view v-if="tempHoverIndex !== -1" class="tooltip temperature-tooltip">
        <text>{{timeLabels[tempHoverIndex]}}</text>
        <text>{{temperatureHistory[tempHoverIndex].toFixed(1)}}°C</text>
      </view>
    </view>
    
    <view class="chart-container">
      <text class="chart-subtitle">湿度趋势 (%)</text>
      <canvas 
        canvas-id="humidityChart" 
        class="chart-canvas" 
        @touchstart="handleTouchStart" 
        @touchmove="handleTouchMove" 
        @touchend="handleTouchEnd"
        data-canvas-id="humidityChart"
        ref="humCanvas"
      ></canvas>
      <view v-if="humHoverIndex !== -1" class="tooltip humidity-tooltip">
        <text>{{timeLabels[humHoverIndex]}}</text>
        <text>{{humidityHistory[humHoverIndex].toFixed(1)}}%</text>
      </view>
    </view>
  </view>
</template>
<script>
export default {
  props: {
    temperatureHistory: Array,
    humidityHistory: Array,
    timeLabels: Array,
    maxHistoryPoints: Number,
    currentTemperature: Number,
    currentHumidity: Number
  },
  data() {
    return {
      tempCtx: null,
      humCtx: null,
      tempHoverIndex: -1,
      humHoverIndex: -1,
      isAnimating: false
    }
  },
  mounted() {
    this.initCharts();
    this.startAnimation();
  },
  watch: {
    temperatureHistory: {
      handler: 'updateCharts',
      deep: true
    },
    humidityHistory: {
      handler: 'updateCharts',
      deep: true
    },
    currentTemperature: 'updateCharts',
    currentHumidity: 'updateCharts'
  },
  methods: {
    initCharts() {
      this.tempCtx = uni.createCanvasContext('temperatureChart', this);
      this.humCtx = uni.createCanvasContext('humidityChart', this);
      this.updateCharts();
    },
    
    startAnimation() {
      this.isAnimating = true;
      setTimeout(() => {
        this.isAnimating = false;
        this.updateCharts();
      }, 300);
    },
    
    updateCharts() {
      this.drawTemperatureChart();
      this.drawHumidityChart();
    },
    
    drawTemperatureChart() {
      const ctx = this.tempCtx;
      if (!ctx || !this.temperatureHistory.length) return;
      
      uni.getSystemInfo({
        success: (res) => {
          const canvasWidth = res.windowWidth - 80;
          const canvasHeight = 200;
          
          ctx.clearRect(0, 0, canvasWidth, canvasHeight);
          
          const margin = { top: 30, right: 20, bottom: 40, left: 60 };
          const innerWidth = canvasWidth - margin.left - margin.right;
          const innerHeight = canvasHeight - margin.top - margin.bottom;
          
          // 获取实际有效数据点
          const validTempData = this.temperatureHistory.filter(temp => temp !== 0);
          const actualDataPoints = Math.max(1, validTempData.length);
          
          // 获取对应的时间标签
          const validTimeLabels = this.timeLabels.slice(this.timeLabels.length - validTempData.length);
          
          // 计算温度范围
          const actualTempMin = Math.min(...validTempData, this.currentTemperature);
          const actualTempMax = Math.max(...validTempData, this.currentTemperature);
          
          // 添加缓冲空间
          const padding = 2;
          let tempMin = Math.floor(actualTempMin - padding);
          let tempMax = Math.ceil(actualTempMax + padding);
          
          // 确保最小范围
          const minRange = 5;
          if (tempMax - tempMin < minRange) {
            const center = (tempMin + tempMax) / 2;
            tempMin = center - minRange / 2;
            tempMax = center + minRange / 2;
          }
          
          // 绘制网格线和坐标轴
          this.drawGridAndAxes(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, tempMin, tempMax, this.maxHistoryPoints, '#FF7D7D');
          
          // 绘制Y轴刻度
          this.drawYAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, tempMin, tempMax, '°C', '#FF7D7D');
          
          // 绘制0℃参考线
          if (tempMin <= 0 && tempMax >= 0) {
            const zeroY = canvasHeight - margin.bottom - ((0 - tempMin) / (tempMax - tempMin)) * innerHeight;
            ctx.setStrokeStyle('rgba(255, 125, 125, 0.5)');
            ctx.setLineWidth(1);
            ctx.setLineDash([5, 3], 0);
            ctx.beginPath();
            ctx.moveTo(margin.left, zeroY);
            ctx.lineTo(canvasWidth - margin.right, zeroY);
            ctx.stroke();
            ctx.setLineDash([], 0);
          }
          
          // 绘制温度曲线（带渐变）
          const gradient = ctx.createLinearGradient(margin.left, margin.top, margin.left, canvasHeight - margin.bottom);
          gradient.addColorStop(0, 'rgba(255, 125, 125, 0.8)');
          gradient.addColorStop(1, 'rgba(255, 125, 125, 0.2)');
          
          ctx.beginPath();
          ctx.setStrokeStyle('#FF7D7D');
          ctx.setLineWidth(2);
          ctx.setLineCap('round');
          
          const tempPoints = [];
          let firstPoint = true;
          
          this.temperatureHistory.forEach((temp, index) => {
            if (temp === 0) return;
            
            const positionIndex = index - (this.temperatureHistory.length - validTempData.length);
            const x = margin.left + (innerWidth / (this.maxHistoryPoints - 1)) * 
                      (positionIndex + this.maxHistoryPoints - validTempData.length);
            
            const y = canvasHeight - margin.bottom - ((temp - tempMin) / (tempMax - tempMin)) * innerHeight;
            
            const isCurrentPoint = index === this.temperatureHistory.length - 1;
            tempPoints.push({ x, y, temp, isCurrentPoint, index });
            
            if (firstPoint) {
              ctx.moveTo(x, y);
              firstPoint = false;
            } else {
              ctx.lineTo(x, y);
            }
          });
          
          ctx.stroke();
          
          // 绘制填充区域（渐变效果）
          ctx.beginPath();
          ctx.moveTo(margin.left, canvasHeight - margin.bottom);
          tempPoints.forEach(point => {
            ctx.lineTo(point.x, point.y);
          });
          ctx.lineTo(canvasWidth - margin.right, canvasHeight - margin.bottom);
          ctx.fillStyle = gradient;
          ctx.fill();
          
          // 绘制温度数据点
          tempPoints.forEach((point) => {
            // 绘制阴影
            ctx.setShadow(0, 2, 4, 'rgba(0, 0, 0, 0.15)');
            
            // 绘制圆形
            ctx.beginPath();
            ctx.setFillStyle(point.isCurrentPoint ? '#FF5252' : '#FF7D7D');
            ctx.arc(point.x, point.y, point.isCurrentPoint ? 6 : 4, 0, 2 * Math.PI);
            ctx.fill();
            
            // 绘制光晕效果
            if (point.isCurrentPoint && !this.isAnimating) {
              ctx.beginPath();
              ctx.setFillStyle('rgba(255, 125, 125, 0.3)');
              ctx.arc(point.x, point.y, 10, 0, 2 * Math.PI);
              ctx.fill();
            }
            
            // 重置阴影
            ctx.setShadow(0, 0, 0, 'transparent');
            
            // 标注温度值
            ctx.setFillStyle(point.isCurrentPoint ? '#FF5252' : '#303133');
            ctx.setFontSize(point.isCurrentPoint ? 12 : 10);
            ctx.setTextAlign('left');
            
            const offsetY = point.isCurrentPoint ? -10 : 6;
            ctx.fillText(point.temp.toFixed(1) + '°C', point.x + 8, point.y + offsetY);
          });
          
          // 绘制X轴时间标签
          const allTimeLabels = this.timeLabels.filter((_, i) => 
            this.temperatureHistory[i] !== 0
          );
          this.drawXAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, allTimeLabels, this.maxHistoryPoints, '#303133');
          
          ctx.draw();
        }
      });
    },
    
    drawHumidityChart() {
      const ctx = this.humCtx;
      if (!ctx || !this.humidityHistory.length) return;
      
      uni.getSystemInfo({
        success: (res) => {
          const canvasWidth = res.windowWidth - 80;
          const canvasHeight = 200;
          
          ctx.clearRect(0, 0, canvasWidth, canvasHeight);
          
          const margin = { top: 30, right: 20, bottom: 40, left: 60 };
          const innerWidth = canvasWidth - margin.left - margin.right;
          const innerHeight = canvasHeight - margin.top - margin.bottom;
          
          // 获取实际有效数据点
          const validHumData = this.humidityHistory.filter(hum => hum !== 0);
          
          // 湿度范围固定为 0% 到 100%
          const humMin = 0;
          const humMax = 100;
          
          // 绘制网格线和坐标轴
          this.drawGridAndAxes(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, humMin, humMax, this.maxHistoryPoints, '#67C23A');
          
          // 绘制Y轴刻度
          this.drawYAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, humMin, humMax, '%', '#67C23A');
          
          // 绘制50%参考线
          const fiftyY = canvasHeight - margin.bottom - ((50 - humMin) / (humMax - humMin)) * innerHeight;
          ctx.setStrokeStyle('rgba(103, 194, 58, 0.5)');
          ctx.setLineWidth(1);
          ctx.setLineDash([5, 3], 0);
          ctx.beginPath();
          ctx.moveTo(margin.left, fiftyY);
          ctx.lineTo(canvasWidth - margin.right, fiftyY);
          ctx.stroke();
          ctx.setLineDash([], 0);
          
          // 绘制湿度曲线（带渐变）
          const gradient = ctx.createLinearGradient(margin.left, margin.top, margin.left, canvasHeight - margin.bottom);
          gradient.addColorStop(0, 'rgba(103, 194, 58, 0.8)');
          gradient.addColorStop(1, 'rgba(103, 194, 58, 0.2)');
          
          ctx.beginPath();
          ctx.setStrokeStyle('#67C23A');
          ctx.setLineWidth(2);
          ctx.setLineCap('round');
          
          const humPoints = [];
          let firstPoint = true;
          
          this.humidityHistory.forEach((hum, index) => {
            if (hum === 0) return;
            
            const positionIndex = index - (this.humidityHistory.length - validHumData.length);
            const x = margin.left + (innerWidth / (this.maxHistoryPoints - 1)) * 
                      (positionIndex + this.maxHistoryPoints - validHumData.length);
            
            const y = canvasHeight - margin.bottom - ((hum - humMin) / (humMax - humMin)) * innerHeight;
            
            const isCurrentPoint = index === this.humidityHistory.length - 1;
            humPoints.push({ x, y, hum, isCurrentPoint, index });
            
            if (firstPoint) {
              ctx.moveTo(x, y);
              firstPoint = false;
            } else {
              ctx.lineTo(x, y);
            }
          });
          
          ctx.stroke();
          
          // 绘制填充区域（渐变效果）
          ctx.beginPath();
          ctx.moveTo(margin.left, canvasHeight - margin.bottom);
          humPoints.forEach(point => {
            ctx.lineTo(point.x, point.y);
          });
          ctx.lineTo(canvasWidth - margin.right, canvasHeight - margin.bottom);
          ctx.fillStyle = gradient;
          ctx.fill();
          
          // 绘制湿度数据点
          humPoints.forEach((point) => {
            // 绘制阴影
            ctx.setShadow(0, 2, 4, 'rgba(0, 0, 0, 0.15)');
            
            // 绘制圆形
            ctx.beginPath();
            ctx.setFillStyle(point.isCurrentPoint ? '#52C41A' : '#67C23A');
            ctx.arc(point.x, point.y, point.isCurrentPoint ? 6 : 4, 0, 2 * Math.PI);
            ctx.fill();
            
            // 绘制光晕效果
            if (point.isCurrentPoint && !this.isAnimating) {
              ctx.beginPath();
              ctx.setFillStyle('rgba(103, 194, 58, 0.3)');
              ctx.arc(point.x, point.y, 10, 0, 2 * Math.PI);
              ctx.fill();
            }
            
            // 重置阴影
            ctx.setShadow(0, 0, 0, 'transparent');
            
            // 标注湿度值
            ctx.setFillStyle(point.isCurrentPoint ? '#52C41A' : '#303133');
            ctx.setFontSize(point.isCurrentPoint ? 12 : 10);
            ctx.setTextAlign('left');
            
            const offsetY = point.isCurrentPoint ? -10 : 6;
            ctx.fillText(point.hum.toFixed(1) + '%', point.x + 8, point.y + offsetY);
          });
          
          // 绘制X轴时间标签
          const allTimeLabels = this.timeLabels.filter((_, i) => 
            this.humidityHistory[i] !== 0
          );
          this.drawXAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, allTimeLabels, this.maxHistoryPoints, '#303133');
          
          ctx.draw();
        }
      });
    },
    
    // 绘制网格线和坐标轴（带颜色参数）
    drawGridAndAxes(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, dataMin, dataMax, dataPoints, primaryColor) {
      // 清除背景
      ctx.setFillStyle('#f9f9f9');
      ctx.fillRect(0, 0, canvasWidth, canvasHeight);
      
      // 绘制横向网格线
      ctx.setStrokeStyle('rgba(220, 220, 220, 0.5)');
      ctx.setLineWidth(1);
      
      const gridCount = Math.min(5, Math.max(2, Math.floor(canvasHeight / 50)));
      
      for (let i = 0; i <= gridCount; i++) {
        const value = dataMin + (dataMax - dataMin) * (i / gridCount);
        const y = canvasHeight - margin.bottom - ((value - dataMin) / (dataMax - dataMin)) * innerHeight;
        
        ctx.beginPath();
        ctx.moveTo(margin.left, y);
        ctx.lineTo(canvasWidth - margin.right, y);
        ctx.stroke();
      }
      
      // 绘制纵向网格线
      for (let i = 0; i <= dataPoints; i++) {
        const x = margin.left + (innerWidth / (dataPoints - 1)) * i;
        ctx.beginPath();
        ctx.moveTo(x, margin.top);
        ctx.lineTo(x, canvasHeight - margin.bottom);
        ctx.stroke();
      }
      
      // 绘制坐标轴（带渐变色）
      const axisGradient = ctx.createLinearGradient(margin.left, margin.top, margin.left, canvasHeight - margin.bottom);
      axisGradient.addColorStop(0, primaryColor);
      axisGradient.addColorStop(1, 'rgba(255, 255, 255, 0)');
      
      ctx.setStrokeStyle(axisGradient);
      ctx.setLineWidth(2);
      
      // X轴
      ctx.beginPath();
      ctx.moveTo(margin.left, canvasHeight - margin.bottom);
      ctx.lineTo(canvasWidth - margin.right, canvasHeight - margin.bottom);
      ctx.stroke();
      
      // Y轴
      ctx.beginPath();
      ctx.moveTo(margin.left, margin.top);
      ctx.lineTo(margin.left, canvasHeight - margin.bottom);
      ctx.stroke();
    },
    
    // 绘制Y轴刻度标签（带颜色参数）
    drawYAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, innerHeight, dataMin, dataMax, unit, primaryColor) {
      ctx.setFillStyle('#606266');
      ctx.setFontSize(12);
      
      const gridCount = Math.min(5, Math.max(2, Math.floor(innerHeight / 40)));
      
      const range = dataMax - dataMin;
      let step = range / gridCount;
      
      const exponent = Math.floor(Math.log10(step));
      const factor = Math.pow(10, exponent);
      step = Math.ceil(step / factor) * factor;
      
      if (unit === '°C') {
        step = Math.max(1, step);
      } else {
        step = Math.max(5, step);
      }
      
      const startValue = Math.ceil(dataMin / step) * step;
      const endValue = Math.floor(dataMax / step) * step;
      const actualGridCount = Math.round((endValue - startValue) / step);
      
      for (let i = 0; i <= actualGridCount; i++) {
        const value = startValue + i * step;
        const y = canvasHeight - margin.bottom - ((value - dataMin) / (dataMax - dataMin)) * innerHeight;
        
        if (i === 0 || i === actualGridCount || value % (step * 2) === 0) {
          ctx.fillText(
            unit === '°C' ? value.toFixed(value % 1 === 0 ? 0 : 1) + unit : value.toFixed(0) + unit,
            margin.left - 50,
            y + 4
          );
          
          // 绘制刻度线
          ctx.setStrokeStyle(primaryColor);
          ctx.beginPath();
          ctx.moveTo(margin.left - 5, y);
          ctx.lineTo(margin.left, y);
          ctx.stroke();
        }
      }
    },
    
    // 绘制X轴时间标签（带颜色参数）
    drawXAxisLabels(ctx, canvasWidth, canvasHeight, margin, innerWidth, labels, dataPoints, textColor) {
      ctx.setFontSize(10);
      ctx.setFillStyle(textColor);
      
      const minLabelSpacing = 80;
      const labelSpacing = Math.max(1, Math.floor(minLabelSpacing / (innerWidth / dataPoints)));
      
      labels.forEach((label, index) => {
        if (index % labelSpacing === 0 || 
            index === 0 || 
            index === labels.length - 1) {
            
          const positionIndex = index + (dataPoints - labels.length);
          const x = margin.left + (innerWidth / (dataPoints - 1)) * positionIndex;
          
          if (x >= margin.left && x <= canvasWidth - margin.right) {
            ctx.fillText(label, x - 15, canvasHeight - margin.bottom + 20);
            
            // 绘制刻度线
            ctx.setStrokeStyle(textColor);
            ctx.beginPath();
            ctx.moveTo(x, canvasHeight - margin.bottom);
            ctx.lineTo(x, canvasHeight - margin.bottom + 5);
            ctx.stroke();
          }
        }
      });
    },
    
    // 触摸交互处理
    handleTouchStart(e) {
      const touch = e.touches[0];
      const canvasId = e.currentTarget.dataset.canvasId;
      
      // 通过ref获取Canvas元素位置
      const canvasRef = this.$refs[canvasId === 'temperatureChart' ? 'tempCanvas' : 'humCanvas'];
      if (canvasRef) {
        uni.createSelectorQuery().in(this).select(canvasRef).boundingClientRect((rect) => {
          if (rect) {
            const x = touch.clientX - rect.left;
            const y = touch.clientY - rect.top;
            this.findHoverPoint(x, y, canvasId);
          }
        }).exec();
      }
    },
    
    handleTouchMove(e) {
      const touch = e.touches[0];
      const canvasId = e.currentTarget.dataset.canvasId;
      
      const canvasRef = this.$refs[canvasId === 'temperatureChart' ? 'tempCanvas' : 'humCanvas'];
      if (canvasRef) {
        uni.createSelectorQuery().in(this).select(canvasRef).boundingClientRect((rect) => {
          if (rect) {
            const x = touch.clientX - rect.left;
            const y = touch.clientY - rect.top;
            this.findHoverPoint(x, y, canvasId);
          }
        }).exec();
      }
    },
    
    handleTouchEnd() {
      this.tempHoverIndex = -1;
      this.humHoverIndex = -1;
    },
    
    findHoverPoint(x, y, canvasId) {
      let validData, hoverIndex;
      
      if (canvasId === 'temperatureChart') {
        validData = this.temperatureHistory.filter(temp => temp !== 0);
        hoverIndex = this.tempHoverIndex;
      } else {
        validData = this.humidityHistory.filter(hum => hum !== 0);
        hoverIndex = this.humHoverIndex;
      }
      
      if (validData.length === 0) return;
      
      uni.getSystemInfo({
        success: (res) => {
          const canvasWidth = res.windowWidth - 80;
          const canvasHeight = 200;
          const margin = { top: 30, right: 20, bottom: 40, left: 60 };
          const innerWidth = canvasWidth - margin.left - margin.right;
          
          const validDataLength = validData.length;
          const maxHistoryPoints = this.maxHistoryPoints;
          
          const closestIndex = validData.findIndex((_, index) => {
            // 计算数据点对应的X坐标
            const positionIndex = index - (validDataLength > maxHistoryPoints ? validDataLength - maxHistoryPoints : 0);
            const pointX = margin.left + (innerWidth / (maxHistoryPoints - 1)) * 
                          (positionIndex + (maxHistoryPoints - validDataLength > 0 ? maxHistoryPoints - validDataLength : 0));
            return Math.abs(pointX - x) < 20; // 20px范围内视为悬停
          });
          
          if (closestIndex !== -1) {
            // 转换为原始数据索引
            const originalIndex = (validDataLength > maxHistoryPoints ? validDataLength - maxHistoryPoints : 0) + closestIndex;
            if (canvasId === 'temperatureChart') {
              this.tempHoverIndex = originalIndex;
            } else {
              this.humHoverIndex = originalIndex;
            }
          } else {
            if (canvasId === 'temperatureChart') {
              this.tempHoverIndex = -1;
            } else {
              this.humHoverIndex = -1;
            }
          }
        }
      });
    }
  }
}
</script>
<style scoped>
.chart-card {
  padding: 24px;
  margin: 20px;
  border-radius: 16px;
  background: linear-gradient(145deg, #f0f0f0, #ffffff);
  box-shadow: 8px 8px 16px #d1d1d1, -8px -8px 16px #ffffff;
  transition: all 0.3s ease;
}

.chart-card:hover {
  box-shadow: 10px 10px 20px #d1d1d1, -10px -10px 20px #ffffff;
  transform: translateY(-5px);
}

.header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 20px;
}

.card-title {
  font-size: 20px;
  font-weight: 600;
  color: #303133;
  position: relative;
  padding-bottom: 8px;
}

.card-title::after {
  content: '';
  position: absolute;
  bottom: 0;
  left: 0;
  width: 40px;
  height: 3px;
  background: linear-gradient(90deg, #FF7D7D, #67C23A);
  border-radius: 3px;
}

.current-data {
  display: flex;
  gap: 20px;
}

.data-item {
  display: flex;
  flex-direction: column;
  align-items: center;
  padding: 8px 12px;
  border-radius: 8px;
  background: #f5f7fa;
  transition: all 0.3s ease;
}

.data-item:hover {
  transform: translateY(-3px);
  box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);
}

.data-label {
  font-size: 12px;
  color: #606266;
  margin-bottom: 2px;
}

.data-value {
  font-size: 16px;
  font-weight: 500;
  color: #303133;
}

.chart-container {
  margin-bottom: 30px;
  position: relative;
}

.chart-subtitle {
  font-size: 14px;
  color: #606266;
  margin-bottom: 12px;
  display: block;
  font-weight: 500;
}

.chart-canvas {
  width: 100%;
  height: 200px;
  border-radius: 12px;
  background-color: #f9f9f9;
  box-shadow: 0 2px 8px rgba(0, 0, 0, 0.05) inset;
}

.tooltip {
  position: absolute;
  padding: 8px 12px;
  border-radius: 8px;
  background-color: rgba(0, 0, 0, 0.7);
  color: white;
  font-size: 12px;
  pointer-events: none;
  z-index: 10;
  box-shadow: 0 4px 12px rgba(0, 0, 0, 0.2);
  transition: all 0.2s ease;
}

.temperature-tooltip {
  border-top: 3px solid #FF7D7D;
}

.humidity-tooltip {
  border-top: 3px solid #67C23A;
}
</style>