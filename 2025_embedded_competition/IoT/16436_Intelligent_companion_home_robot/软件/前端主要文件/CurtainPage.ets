import router from '@ohos.router';
import emitter from '@ohos.events.emitter';
import { DeviceParams, EventData, InnerEvents } from '../common/types'; // 根据实际路径调整
import { CurtainChild } from './CurtainChild'; // 替换为实际正确路径
// 定义参数类型
interface RouterParams {
  deviceName: string;
  deviceState: 'on' | 'off';
  openPercent?: number;
  roomType: string;
  deviceType: string;
}

interface GeneratedObjectLiteralInterface_1 {
  deviceName: string;
  newState: string;
  openPercent: number;
}

@Entry
@Component
struct CurtainPage {
  @State
  parentDeviceState: 'on' | 'off' = 'off'; // 新增状态变量
  @State
  localParams: RouterParams = {

    deviceName: "主卧室窗帘",
    deviceState: this.parentDeviceState,
    openPercent: 50,
    roomType: "卧室", // 新增属性的初始值
    deviceType: "窗帘"
  };
  @State currentOpenPercent: number = 50;
  @State animatingPercent: number = 50; // 新增动画用状态

  aboutToAppear() {
    // 从路由参数中获取初始值
    const params = router.getParams() as RouterParams;

    if (params?.deviceName) {
      this.localParams.deviceName = params.deviceName;
      if (params.deviceState !== undefined) {
        this.localParams.deviceState = params.deviceState;
      }
      if (params.openPercent !== undefined) {
        this.localParams.openPercent = params.openPercent;
      }
      if (params.roomType !== undefined) {
        this.localParams.roomType = params.roomType;
      }
      if (params.deviceType !== undefined) {
        this.localParams.deviceType = params.deviceType;
      }
    }
    // 注册事件监听
    this.registerEmitterListener();
  }

  aboutToDisappear() {
    // 3. 页面销毁时移除事件监听，避免内存泄漏
    emitter.off('CURTAIN_STATE_CHANGE', this.handleCurtainEvent);
  }

  // 注册事件监听器
  private registerEmitterListener() {
    // 注册事件监听，事件名用字符串
    emitter.on('CURTAIN_STATE_CHANGE', this.handleCurtainEvent);
  }

  updateLocalParams(deviceName: string, newState: string, openPercent?: number) {
    this.localParams.deviceName = deviceName;
    this.localParams.deviceState = newState as 'on' | 'off';
    this.parentDeviceState = newState as 'on' | 'off';
    if (openPercent !== undefined) {
      this.currentOpenPercent = openPercent;
      this.localParams.openPercent = openPercent;
    }
  }

  // 更新本地参数
  private handleCurtainEvent(eventData: emitter.EventData) {
    const data = eventData.data as EventData;
    console.info(`接收到窗帘事件：${JSON.stringify(data)}`);
    // 根据事件数据更新本地状态
    this.localParams.deviceState = data.newState;
    this.parentDeviceState = data.newState;
    if (data.openPercent !== undefined) {
      this.currentOpenPercent = data.openPercent;
      this.localParams.openPercent = data.openPercent;
    }
  }


  build() {
    Column() {
      // 动态显示窗帘状态
      Text(`当前状态: ${this.localParams.deviceState === 'on' ? '已开启' : '已关闭'}`)
        .fontSize(18)
        .margin({ bottom: 10 })
      // 动态显示开合度
      Text(`开合度: ${this.animatingPercent}%`)
        .fontSize(18)
        .margin({ bottom: 10 })
      // 动画进度条
      Progress({ value: this.animatingPercent, total: 100 })
        .width('80%')
        .margin({ bottom: 20 })
      // 改小的按钮
      Button('模拟改变窗帘状态')
        .onClick(() => {
          this.localParams.deviceState = this.localParams.deviceState === 'on' ? 'off' : 'on';
          let newPercent = Math.floor(Math.random() * 101);
          animateTo({
            duration: 500,
            curve: Curve.EaseInOut
          }, () => {
            this.animatingPercent = newPercent;
          });
          this.localParams.openPercent = newPercent;
        })
        .width(120)
        .height(40)
        .fontSize(16)
        .margin({ bottom: 10 })
      // 一键拉开按钮
      Button('一键拉开')
        .onClick(() => {
          this.localParams.deviceState = 'on';
          animateTo({
            duration: 500,
            curve: Curve.EaseInOut
          }, () => {
            this.animatingPercent = 100;
          });
          this.localParams.openPercent = 100;
        })
        .width(120)
        .height(40)
        .fontSize(16)
        .margin({ bottom: 10 })
      // 一键合上按钮
      Button('一键合上')
        .onClick(() => {
          this.localParams.deviceState = 'off';
          animateTo({
            duration: 500,
            curve: Curve.EaseInOut
          }, () => {
            this.animatingPercent = 0;
          });
          this.localParams.openPercent = 0;
        })
        .width(120)
        .height(40)
        .fontSize(16)
    }
    .alignItems(HorizontalAlign.Center)
    .justifyContent(FlexAlign.Center)
    .width('100%')
    .height('100%')
  }
}