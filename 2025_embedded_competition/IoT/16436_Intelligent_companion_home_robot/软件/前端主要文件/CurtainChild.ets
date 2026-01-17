// pages/CurtainPage.ets
import router from '@ohos.router';
import emitter from '@ohos.events.emitter';
import { DeviceState } from '../common/types';

// 定义窗帘控制参数接口
interface CurtainParams {
  deviceName: string;
  deviceState: 'on' | 'off';
  roomType: string;
  deviceType: string;
  openPercent?: number;  // 窗帘开合百分比
}

// 定义设备状态变更事件数据接口
interface DeviceStateChangeEvent {
  deviceName: string;
  newState: string;
}

// 正确定义为类（而不仅仅是类型）
class CurtainParams2 implements CurtainParams {
  deviceState: "on" | "off";
  roomType: string;
  deviceType: string;
  openPercent: number;
  deviceName: string;
  
  constructor(
    deviceState: "on" | "off" = "off",
    roomType: string = "bedroom",
    deviceType: string = "curtain",
    openPercent: number = 50,
    deviceName: string = "默认名称"
  ) {
    this.deviceState = deviceState;
    this.roomType = roomType;
    this.deviceType = deviceType;
    this.openPercent = openPercent;
    this.deviceName = deviceName;
  }
}

@Entry
@Component 
struct MainPage {
  build() {
    Column() {
      CurtainWrapper()
    }
  }
}

@Component 
struct CurtainWrapper {
  @State wrapperDeviceState: "on" | "off" = "off"
  @State wrapperParams: CurtainParams2 = new CurtainParams2()
  
  build() {
    Column() {
      CurtainChild({
        deviceState: this.wrapperDeviceState,
        params: this.wrapperParams
      })
    }
  }
}

@Component
struct CurtainChild {
  @State isActive: boolean = false; // 布尔类型默认值
  localParams: CurtainParams = new CurtainParams2();

  @Link deviceState: "on" | "off";
  @Prop params: CurtainParams = new CurtainParams2();  // 接收从BedroomPage传递的参数
  private openPercent: number = 50;  // 默认开合度为50%
  private deviceName: string = "默认设备"; // 普通属性默认值
  
  aboutToAppear() {
    // 初始化开合度（如果参数中已包含）
    if (this.params.openPercent !== undefined) {
      this.openPercent = this.params.openPercent;
    }
  }

  build() {
    Column() {
      // 页面标题
      Text(`窗帘控制 - ${this.params.deviceName}`)
        .fontSize(28)
        .fontWeight(FontWeight.Bold)
        .margin({ top: 20, bottom: 30 })
        .onClick(() => {
          this.deviceState = this.deviceState === 'on' ? 'off' : 'on';
        })
      // 显示当前状态
      Text(`当前状态: ${this.params.deviceState === 'on' ? '已开启' : '已关闭'}`)
        .fontSize(20)
        .margin({ bottom: 20 })

      // 窗帘开合度滑块
      if (this.params.deviceState === 'on') {
        Column() {
          Text(`开合度: ${this.openPercent}%`)
            .fontSize(18)
            .margin({ bottom: 10 })

          Slider({
            min: 0,
            max: 100,
            value: this.openPercent
          })
            .width('80%')
            .onChange((value: number) => {
              this.openPercent = Math.round(value);
              this.sendCurtainStateChanged();  // 发送状态变更事件
              // 更新父组件中的参数
              this.params.openPercent = this.openPercent;
            })
        }
        .width('100%')
        .margin({ bottom: 30 })
      }

      // 控制按钮
      Row() {
        Button(this.params.deviceState === 'on' ? '关闭窗帘' : '打开窗帘')
          .width('40%')
          .onClick(() => {
            this.params.deviceState = this.params.deviceState === 'on' ? 'off' : 'on';
            this.sendDeviceStateChanged();  // 发送设备状态变更事件
          })

        Blank()  // 间距

        Button('返回')
          .width('40%')
          .onClick(() => {
            router.back();  // 返回上一页
          })
      }
      .width('100%')
      .padding({ left: 20, right: 20 })
      
      CurtainChild({
        params: this.localParams,
        deviceState: this.deviceState// 通过 $ 语法传递状态引用
      })
    }
    .width('100%')
    .height('100%')
    .padding(20)
  }

  // 发送设备状态变更事件
  private sendDeviceStateChanged() {
    const eventId = 1; // 和 BedroomPage 的 EventID 统一
    const deviceData: DeviceStateChangeEvent = {
      deviceName: this.params.deviceName,
      newState: this.params.deviceState
    };

    const innerEvent: emitter.InnerEvent = {
      eventId: eventId,
      priority: emitter.EventPriority.HIGH
    };

    emitter.emit(innerEvent);
  }

  // 发送窗帘开合度变更事件（可选，用于更细粒度的状态更新）
  private sendCurtainStateChanged() {
    // 实现窗帘状态变更的事件发送逻辑
    console.info(`窗帘${this.params.deviceName}开合度调整为${this.openPercent}%`);
  }
}

export { CurtainChild };
