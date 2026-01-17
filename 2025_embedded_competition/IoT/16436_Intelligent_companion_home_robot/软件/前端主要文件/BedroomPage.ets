import router from '@ohos.router';
import emitter from '@ohos.events.emitter';
import webSocket from '@ohos.net.webSocket';
import { InnerEvents } from '../common/types';
import { DeviceParams } from '../common/types';
import preferences from '@ohos.data.preferences';

// 在公共文件定义事件
interface GeneratedObjectLiteralInterface_1 {
  DEVICE_STATE_CHANGED: number;
}

const EventID: GeneratedObjectLiteralInterface_1 = {
  DEVICE_STATE_CHANGED: 1
};

const PAGE_MAP: Record<string, string> = {
  'Curtain': 'pages/CurtainPage',
  'Lamp': 'pages/LampPage',
  'Fan': 'pages/FanPage',
  'Television': 'pages/TVPage',
  'Air-conditioning': 'pages/ACPage',
  'Heater': 'pages/HeaterPage',
  'Add devices': 'pages/AddDevicePage'
};

// 定义设备额外参数接口
interface DeviceExtraParams {
  roomType?: string;
  deviceType?: string;
}

interface ImageItem {
  name: string;
  url: string;
  checked: boolean;
  extralParams?: DeviceExtraParams;
}

const baseParams: Partial<DeviceParams> = {
  deviceType: 'smart-home'
};

// 定义设备状态变更事件数据接口
interface DeviceStateChangeEvent {
  deviceName: string;
  newState: string;
}

interface DeviceStatus {
  deviceName: string;
  status: 'on' | 'off'; // 使用字面量类型限制可能的值
  timestamp: number;
}

interface InnerEvent<T> {
  eventId: number;
  data: T;
  bundleName: string;
}
@Entry
@Component
struct BedroomPage {
  @State currentTemperature: number = 24;
  @State currentHumidity: number = 65;
  @State onlineDevices: number = 3;
  @State showAddDeviceDialog: boolean = false;
  @State newDeviceName: string = '';
  @State selectedDeviceType: string = '';
  @State devices: Array<ImageItem> = [
    {
      name: 'Curtain',
      url: 'app.media.jiajukongzhi_chuanglian',
      checked: false,
      extralParams: { roomType: 'bedroom' }
    },
    {
      name: 'Lamp',
      url: 'app.media.jiajukongzhi_deng',
      checked: false,
      extralParams: { roomType: 'bedroom' }
    },
    {
      name: 'Fan',
      url: 'app.media.jiajukongzhi_dianfengshan',
      checked: false,
      extralParams: { roomType: 'bedroom' }
    },
    {
      name: 'Television',
      url: 'app.media.jiajukongzhi_dianshi',
      checked: false,
      extralParams: { roomType: 'bedroom' }
    },
    {
      name: 'Air-conditioning',
      url: 'app.media.jiajukongzhi_kongtiao',
      checked: false,
      extralParams: { roomType: 'bedroom' }
    },
  ];

  private storage: preferences.Preferences | null = null;
  @State isLoggedIn: boolean = false;

  aboutToAppear() {
    this.checkLoginStatus();
    this.initStorage();
  }

  private checkLoginStatus() {
    const token = AppStorage.get('token') as string;
    this.isLoggedIn = !!token;
  }

  async initStorage() {
    try {
      const context = getContext(this);
      this.storage = await preferences.getPreferences(context, 'bedroom_devices');
      await this.loadDevices();
      // 事件监听和在线设备数量初始化
      emitter.on("DEVICE_STATE_CHANGED", (eventData: emitter.EventData) => {
        const data = eventData.data as DeviceStateChangeEvent;
        this.updateOnlineDeviceCount();
      });
      this.updateOnlineDeviceCount();
    } catch (error) {
      console.error('初始化设备存储失败:', error);
    }
  }

  async loadDevices() {
    if (this.storage) {
      const saved = await this.storage.get('devices', '');
      if (saved) {
        try {
          this.devices = JSON.parse(saved as string);
        } catch (e) {
          console.error('设备数据解析失败:', e);
        }
      }
    }
  }

  async saveDevices() {
    if (this.storage) {
      await this.storage.put('devices', JSON.stringify(this.devices));
      await this.storage.flush();
    }
  }

  // 更新在线设备数量
  private updateOnlineDeviceCount(): void {
    const onlineCount = this.devices.filter(device => device.checked).length;
    this.onlineDevices = onlineCount;
  }

  // 动态调整温度
  private adjustTemperature(increase: boolean): void {
    if (increase && this.currentTemperature < 30) {
      this.currentTemperature += 1;
    } else if (!increase && this.currentTemperature > 16) {
      this.currentTemperature -= 1;
    }
  }

  // 动态调整湿度
  private adjustHumidity(increase: boolean): void {
    if (increase && this.currentHumidity < 90) {
      this.currentHumidity += 5;
    } else if (!increase && this.currentHumidity > 30) {
      this.currentHumidity -= 5;
    }
  }

  // 添加新设备
  private async addNewDevice(): Promise<void> {
    if (this.newDeviceName.trim() && this.selectedDeviceType) {
      const newDevice: ImageItem = {
        name: this.newDeviceName.trim(), // 直接使用用户输入的名称
        url: this.getDeviceIconUrl(this.selectedDeviceType),
        checked: false,
        extralParams: { roomType: 'bedroom' }
      };
      
      this.devices = [...this.devices, newDevice];
      await this.saveDevices();
      this.newDeviceName = '';
      this.selectedDeviceType = '';
      this.showAddDeviceDialog = false;
      this.updateOnlineDeviceCount();
    } else {
      console.error('添加设备失败：设备名称或类型为空');
    }
  }

  // 根据设备类型获取图标URL
  private getDeviceIconUrl(deviceType: string): string {
    const iconMap: Record<string, string> = {
      'curtain': 'app.media.jiajukongzhi_chuanglian',
      'lamp': 'app.media.jiajukongzhi_deng',
      'fan': 'app.media.jiajukongzhi_dianfengshan',
      'tv': 'app.media.jiajukongzhi_dianshi',
      'ac': 'app.media.jiajukongzhi_kongtiao',
      'heater': 'app.media.jiajukongzhi_reshuiqi'
    };
    return iconMap[deviceType] || 'app.media.jiajukongzhi_deng';
  }

  // 发送事件方法（修正后的完整写法）
  // 原定义：第二个参数是 DeviceStatus，和调用传参（string）不匹配
  private sendDeviceEvent(deviceName: string, newState: 'on' | 'off') {
    // 构造符合 InnerEvent 的数据：用 newState 作为状态
    const event: InnerEvent<DeviceStatus> = {
      eventId: 123,
      data: {
        deviceName,
        status: newState, // 直接用传入的 'on'/'off'
        timestamp: Date.now()
      },
      bundleName: "deviceEvent",
    };

    console.log("发送事件:", JSON.stringify(event));
    emitter.emit("DEVICE_STATE_CHANGED", event); // 注意！事件名要和监听时一致
  }

  private addDevice() {
    const token = AppStorage.get('token') as string;
    if (!token) {
      AlertDialog.show({
        title: '提示',
        message: '请先登录后再添加设备',
        confirm: {
          value: '去登录',
          action: () => {
            router.pushUrl({ url: 'pages/ProfilePage' });
          }
        },
        cancel: () => {}
      });
      return;
    }
    router.pushUrl({ url: 'pages/AddDevicePage' });
  }

  build() {
    Stack() {
      if (!this.isLoggedIn) {
        Column() {
          Image($r('app.media.shebei'))
            .width(80)
            .height(80)
            .margin({ top: 100, bottom: 20 })
          Text('请先登录')
            .fontSize(20)
            .fontWeight(FontWeight.Medium)
            .fontColor('#333333')
            .margin({ bottom: 12 })
          Text('登录后可以查看和管理您的卧室设备')
            .fontSize(14)
            .fontColor('#666666')
            .textAlign(TextAlign.Center)
            .margin({ bottom: 40 })
          Button('去登录')
            .width(200)
            .height(50)
            .fontSize(16)
            .fontWeight(FontWeight.Medium)
            .backgroundColor('#007AFF')
            .borderRadius(8)
            .onClick(() => {
              router.pushUrl({ url: 'pages/ProfilePage' });
            })
        }
        .width('100%')
        .layoutWeight(1)
      } else {
        // 背景渐变
        Column()
          .width('100%')
          .height('100%')
          .linearGradient({
            direction: GradientDirection.Bottom,
            colors: [['#667eea', 0.0], ['#764ba2', 1.0]]
          })

        Column() {
          // 顶部标题区域
          Column() {
            Row() {
              Button() {
                Image($r('app.media.ic_public_back'))
                  .width(24)
                  .height(24)
                  .fillColor(Color.White)
              }
              .width(40)
              .height(40)
              .backgroundColor('rgba(255, 255, 255, 0.2)')
              .borderRadius(20)
              .onClick(() => {
                router.back();
              })

              Text('卧室')
                .fontSize(24)
                .fontWeight(FontWeight.Bold)
                .fontColor(Color.White)
                .layoutWeight(1)
                .textAlign(TextAlign.Center)

              Button() {
                Image($r('app.media.ic_public_settings'))
                  .width(24)
                  .height(24)
                  .fillColor(Color.White)
              }
              .width(40)
              .height(40)
              .backgroundColor('rgba(255, 255, 255, 0.2)')
              .borderRadius(20)
              .onClick(() => {
                console.info('设置');
              })
            }
            .width('100%')
            .padding({ left: 20, right: 20 })

            // 房间状态卡片
            Row() {
              Column() {
                Text('当前温度')
                  .fontSize(14)
                  .fontColor('rgba(255, 255, 255, 0.8)')
                  .margin({ bottom: 4 })
                
                Row() {
                  Button('-')
                    .width(24)
                    .height(24)
                    .fontSize(14)
                    .fontColor(Color.White)
                    .backgroundColor('rgba(255, 255, 255, 0.2)')
                    .borderRadius(12)
                    .onClick(() => this.adjustTemperature(false))
                  
                  Text(`${this.currentTemperature}°C`)
                    .fontSize(28)
                    .fontWeight(FontWeight.Bold)
                    .fontColor(Color.White)
                    .margin({ left: 8, right: 8 })
                  
                  Button('+')
                    .width(24)
                    .height(24)
                    .fontSize(14)
                    .fontColor(Color.White)
                    .backgroundColor('rgba(255, 255, 255, 0.2)')
                    .borderRadius(12)
                    .onClick(() => this.adjustTemperature(true))
                }
              }
              .layoutWeight(1)
              .alignItems(HorizontalAlign.Center)

              Divider()
                .vertical(true)
                .height(40)
                .color('rgba(255, 255, 255, 0.3)')
                .margin({ left: 20, right: 20 })

              Column() {
                Text('湿度')
                  .fontSize(14)
                  .fontColor('rgba(255, 255, 255, 0.8)')
                  .margin({ bottom: 4 })
                
                Row() {
                  Button('-')
                    .width(24)
                    .height(24)
                    .fontSize(14)
                    .fontColor(Color.White)
                    .backgroundColor('rgba(255, 255, 255, 0.2)')
                    .borderRadius(12)
                    .onClick(() => this.adjustHumidity(false))
                  
                  Text(`${this.currentHumidity}%`)
                    .fontSize(28)
                    .fontWeight(FontWeight.Bold)
                    .fontColor(Color.White)
                    .margin({ left: 8, right: 8 })
                  
                  Button('+')
                    .width(24)
                    .height(24)
                    .fontSize(14)
                    .fontColor(Color.White)
                    .backgroundColor('rgba(255, 255, 255, 0.2)')
                    .borderRadius(12)
                    .onClick(() => this.adjustHumidity(true))
                }
              }
              .layoutWeight(1)
              .alignItems(HorizontalAlign.Center)

              Divider()
                .vertical(true)
                .height(40)
                .color('rgba(255, 255, 255, 0.3)')
                .margin({ left: 20, right: 20 })

              Column() {
                Text('在线设备')
                  .fontSize(14)
                  .fontColor('rgba(255, 255, 255, 0.8)')
                  .margin({ bottom: 4 })
                
                Text(`${this.onlineDevices}/${this.devices.length}`)
                  .fontSize(28)
                  .fontWeight(FontWeight.Bold)
                  .fontColor(Color.White)
              }
              .layoutWeight(1)
              .alignItems(HorizontalAlign.Center)
            }
            .width('100%')
            .padding({ left: 20, right: 20, top: 20, bottom: 20 })
          }
          .width('100%')
          .padding({ top: 60, bottom: 20 })

          // 设备列表区域
          Column() {
            Row() {
              Text('智能设备')
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .fontColor('#333333')
                .layoutWeight(1)
              
              Button() {
                Image($r('app.media.jiahao'))
                  .width(20)
                  .height(20)
                  .fillColor('#667eea')
              }
              .width(40)
              .height(40)
              .backgroundColor('transparent')
              .onClick(() => {
                this.showAddDeviceDialog = true;
              })
            }
            .width('100%')
            .padding({ left: 20, right: 20, bottom: 16 })

            Scroll() {
              Column() {
                ForEach(this.devices, (item: ImageItem, index: number) => {
                  Row() {
                    Stack() {
                      Image($r(item.url))
                        .width(60)
                        .height(60)
                        .fillColor(this.devices[index].checked ? '#4CAF50' : '#9E9E9E')
                      if (this.devices[index].checked) {
                        Circle()
                          .width(16)
                          .height(16)
                          .fill('#4CAF50')
                          .stroke('#FFFFFF')
                          .strokeWidth(2)
                          .position({ x: '85%', y: '15%' })
                      }
                    }
                    .margin({ right: 16 })

                    Column() {
                      Text(this.getDeviceName(item.url))
                        .fontSize(18)
                        .fontWeight(FontWeight.Medium)
                        .fontColor(this.devices[index].checked ? '#4CAF50' : '#333333')
                        .margin({ bottom: 4 })
                      Text(this.devices[index].checked ? '已开启' : '已关闭')
                        .fontSize(14)
                        .fontColor(this.devices[index].checked ? '#4CAF50' : '#9E9E9E')
                    }
                    .layoutWeight(1)
                    .alignItems(HorizontalAlign.Start)

                    Toggle({ type: ToggleType.Switch, isOn: this.devices[index].checked })
                      .onChange(async (isOn: boolean) => {
                        const updatedDevices = [...this.devices];
                        updatedDevices[index].checked = isOn;
                        this.devices = updatedDevices;
                        await this.saveDevices();
                        this.sendDeviceEvent(item.name, isOn ? 'on' : 'off');
                        this.updateOnlineDeviceCount();
                      })
                      .margin({ left: 16 })
                  }
                  .width('100%')
                  .height(80)
                  .backgroundColor(Color.White)
                  .borderRadius(12)
                  .padding({ left: 20, right: 20 })
                  .margin({ bottom: 12 })
                  .shadow({
                    radius: 8,
                    color: 'rgba(0, 0, 0, 0.1)',
                    offsetX: 0,
                    offsetY: 2
                  })
                  .onClick(() => this.navigateToDevicePage(this.devices[index]))
                }, (item: ImageItem) => item.name)
              }
              .padding({ left: 20, right: 20 })
            }
            .scrollBar(BarState.Off)
            .edgeEffect(EdgeEffect.Fade)
            .layoutWeight(1)
          }
          .layoutWeight(1)
          .backgroundColor(Color.White)
          .borderRadius({ topLeft: 24, topRight: 24 })
          .padding({ top: 20 })
        }
        .width('100%')
        .height('100%')

        // 添加设备对话框
        if (this.showAddDeviceDialog) {
          Column() {
            Column() {
              Text('添加新设备')
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .fontColor('#333333')
                .margin({ bottom: 20 })

              // 设备名称输入
              Column() {
                Text('设备名称')
                  .fontSize(14)
                  .fontColor('#666666')
                  .alignSelf(ItemAlign.Start)
                  .margin({ bottom: 8 })
                
                TextInput({ placeholder: '请输入设备名称', text: this.newDeviceName })
                  .width('100%')
                  .height(50)
                  .fontSize(16)
                  .backgroundColor('#F5F5F5')
                  .borderRadius(8)
                  .padding({ left: 16, right: 16 })
                  .onChange((value: string) => {
                    this.newDeviceName = value;
                  })
              }
              .width('100%')
              .margin({ bottom: 20 })

              // 设备类型选择
              Column() {
                Text('设备类型')
                  .fontSize(14)
                  .fontColor('#666666')
                  .alignSelf(ItemAlign.Start)
                  .margin({ bottom: 8 })
                
                Scroll() {
                  Row() {
                    ForEach(['curtain', 'lamp', 'fan', 'tv', 'ac', 'heater'], (type: string) => {
                      Button() {
                        Image($r(this.getDeviceIconUrl(type)))
                          .width(24)
                          .height(24)
                          .fillColor(this.selectedDeviceType === type ? '#4CAF50' : '#9E9E9E')
                      }
                      .width(50)
                      .height(50)
                      .backgroundColor(this.selectedDeviceType === type ? '#E8F5E8' : '#F5F5F5')
                      .borderRadius(8)
                      .margin({ right: 12 })
                      .onClick(() => {
                        this.selectedDeviceType = type;
                      })
                    })
                  }
                  .width('100%')
                }
                .scrollBar(BarState.Off)
                .edgeEffect(EdgeEffect.Fade)
                .width('100%')
              }
              .width('100%')
              .margin({ bottom: 30 })

              // 按钮区域
              Row() {
                Button('取消')
                  .width('45%')
                  .height(50)
                  .fontSize(16)
                  .backgroundColor('#F5F5F5')
                  .fontColor('#666666')
                  .borderRadius(8)
                  .onClick(() => {
                    this.showAddDeviceDialog = false;
                    this.newDeviceName = '';
                    this.selectedDeviceType = '';
                  })
                
                Button('添加')
                  .width('45%')
                  .height(50)
                  .fontSize(16)
                  .backgroundColor('#667eea')
                  .fontColor(Color.White)
                  .borderRadius(8)
                  .onClick(() => {
                    this.addNewDevice();
                  })
              }
              .width('100%')
              .justifyContent(FlexAlign.SpaceBetween)
            }
            .width('90%')
            .backgroundColor(Color.White)
            .borderRadius(16)
            .padding(24)
            .shadow({
              radius: 20,
              color: 'rgba(0, 0, 0, 0.2)',
              offsetX: 0,
              offsetY: 10
            })
          }
          .width('100%')
          .height('100%')
          .backgroundColor('rgba(0, 0, 0, 0.5)')
          .justifyContent(FlexAlign.Center)
          .alignItems(HorizontalAlign.Center)
        }
      }
    }
    .width('100%')
    .height('100%')
  }

  private navigateToDevicePage(item: ImageItem): void {
    // 只负责页面跳转，不改变设备状态
    if (!PAGE_MAP[item.name]) {
      console.error(`No page mapping found for device: ${item.name}`);
      return;
    }

    const params: DeviceParams = {
      deviceName: item.name,
      deviceState: item.checked ? 'on' : 'off',
      roomType: item.extralParams?.roomType || '',
      deviceType: baseParams.deviceType || 'smart-home',
      openPercent: 50
    };

    console.info(`准备跳转到 ${item.name} 页面，参数:`, params);

    try {
      router.pushUrl({
        url: PAGE_MAP[item.name],
        params: params
      });
    } catch (error) {
      console.error('路由调用失败:', error);
    }
  }

  private getDeviceName(url: string): string {
    // 设备名称映射表
    const names: Record<string, string> = {
      'chuanglian': '窗帘',
      'deng': '灯光',
      'dianfengshan': '电风扇',
      'dianshi': '电视',
      'kongtiao': '空调',
      'reshuiqi': '热水器'
    };

    // 从URL提取关键部分
    const key = url.split('_').pop() || '';

    // 返回对应的中文名称或默认值
    return names[key] || '未知设备';
  }
}

export default BedroomPage;






