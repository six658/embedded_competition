import { router } from '@kit.ArkUI';
import Want from'@ohos.app.ability.Want'
import { BusinessError } from '@kit.BasicServicesKit';
import { common } from '@kit.AbilityKit';
import emitter from '@ohos.events.emitter';
import { EventTypes, type DeviceStateEvent } from '../common/event_types';
import { getUserDevices } from '../common/api';
import BedroomPage from '../pages/BedroomPage';
import CameraPage from './CameraPage';
import ProfilePage from './ProfilePage'
import UserProfilePage from './UserProfilePage'
import RobotControlPage from './RobotControlPage'

interface GeneratedObjectLiteralInterface_1 {
  info: string;
}
class TabIcon {
  normal: Resource;
  selected: Resource;
  constructor(normal: Resource, selected: Resource) {
    this.normal = normal;
    this.selected = selected;
  }
}
@Entry
@Component
struct MainTabPage {
  @State currentIndex: number = 0
  @State isLoggedIn: boolean = false

  private tabIcons: TabIcon[] = [
    new TabIcon($r('app.media.robot_icon'), $r('app.media.robot_icon_selected')),
    new TabIcon($r('app.media.home_icon'), $r('app.media.home_icon_selected')),
    new TabIcon($r('app.media.camera_icon'), $r('app.media.camera_icon_selected')),
    new TabIcon($r('app.media.user_icon'), $r('app.media.user_icon_selected'))
  ];

  aboutToAppear() {
    this.checkLoginStatus();
  }

  private checkLoginStatus() {
    const token = AppStorage.get('token') as string;
    this.isLoggedIn = !!token;
  }

  build() {
    Column() {
      // 主体内容
      Stack() {
        if (this.currentIndex === 0) {
          RobotControlPage()
        } else if (this.currentIndex === 1) {
          Index()
        } else if (this.currentIndex === 2) {
          CameraPage()
        } else if (this.currentIndex === 3) {
          if (this.isLoggedIn) {
            UserProfilePage()
          } else {
            ProfilePage()
          }
        }
      }
      .width('100%')
      .layoutWeight(1)

      // 底部导航栏
      Row() {
        ForEach([0, 1, 2, 3], (idx: number) => {
          Column() {
            Image(this.currentIndex === idx ? this.tabIcons[idx].selected : this.tabIcons[idx].normal)
              .width(32)
              .height(32)
            Text(idx === 0 ? '机器人' : idx === 1 ? '首页' : idx === 2 ? '摄像头' : '我的')
              .fontSize(14)
              .fontColor(this.currentIndex === idx ? Color.Blue : Color.Grey)
          }
          .width('25%')
          .alignItems(HorizontalAlign.Center)
          .onClick(() => {
            this.currentIndex = idx
          })
        })
      }
      .height(60)
      .backgroundColor('#f8f8f8')
      .border({ width: 1, color: '#e0e0e0', style: BorderStyle.Solid })
      .width('100%')
    }
    .width('100%')
    .height('100%')
  }
}

@Component
struct Index {
  @State currentState: string = "0";
  @State isLoggedIn: boolean = false;
  @State deviceCount: number = 0;

  aboutToAppear() {
    this.checkLoginStatus();
    this.loadDeviceCount();
    
    emitter.on(EventTypes.DEVICE_STATE_CHANGED, (event: emitter.EventData) => {
      const eventData = event.data as DeviceStateEvent;
      if (eventData?.state) {
        this.currentState = eventData.state;
      }
    });
  }

  onDestroy() {
    emitter.off(EventTypes.DEVICE_STATE_CHANGED);
  }

  private checkLoginStatus() {
    const token = AppStorage.get('token') as string;
    this.isLoggedIn = !!token;
  }

  private async loadDeviceCount() {
    if (this.isLoggedIn) {
      // 如果已登录，调用API获取用户设备数量
      try {
        const res = await getUserDevices();
        if (res.success && res.data) {
          this.deviceCount = res.data.totalCount;
          this.currentState = this.deviceCount.toString();
        } else {
          // 如果API调用失败，使用默认值
          this.deviceCount = 0;
          this.currentState = "0";
        }
      } catch (error) {
        console.error('获取设备信息失败:', error);
        // 网络错误时使用默认值
        this.deviceCount = 0;
        this.currentState = "0";
      }
    } else {
      // 未登录状态，设备数量为0
      this.deviceCount = 0;
      this.currentState = "0";
    }
  }

  context=getContext(this)as common.UIAbilityContext
  build() {
    Stack() {
      // 顶部渐变品牌区
      Column() {
        // 渐变背景
        Blank().height(0) // 仅用于撑开渐变
      }
      .width('100%')
      .height(220)
      .linearGradient({
        direction: GradientDirection.Bottom,
        colors: [['#667eea', 0.0], ['#764ba2', 1.0]]
      })
      .position({ x: 0, y: 0 })
      .zIndex(0)

      // 主体内容
      Column() {
        // 顶部品牌与欢迎
        Stack() {
          // 背景图片
          Image($r('app.media.index_bg'))
            .width('100%')
            .height(240)
            .objectFit(ImageFit.Cover)
            .borderRadius(40)
          // 居中大标题
          Column() {
            Text('星宇智家')
              .fontSize(36)
              .fontWeight(FontWeight.Bold)
              .fontColor('#fff')
              .textShadow({ radius: 10, color: 'rgba(255, 140, 0, 0.25)', offsetX: 0, offsetY: 2 })
              .letterSpacing(2)
              .margin({ bottom: 0 })
          }
          .alignItems(HorizontalAlign.Center)
          .justifyContent(FlexAlign.Center)
          .width('100%')
          .height(240)
        }
        .width('100%')
        .height(240)
        .zIndex(1)

        // 房间快捷入口卡片
        Scroll() {
          Row() {
            this.renderRoomCard('卧室', $r('app.media.jiajukongzhi_chuanglian'), '#667eea', () => {
              router.pushUrl({ url: 'pages/BedroomPage' })
            })
            this.renderRoomCard('客厅', $r('app.media.jiajukongzhi_dianshi'), '#ffb347', () => {
              router.pushUrl({ url: 'pages/LivingRoomPage' })
            })
            this.renderRoomCard('厨房', $r('app.media.jiajukongzhi_reshuiqi'), '#43cea2', () => {
              router.pushUrl({ url: 'pages/KitchenPage' })
            })
          }
        }
        .width('100%')
        .margin({ top: 24, bottom: 16 })
        .scrollBar(BarState.Off)
        .edgeEffect(EdgeEffect.Fade)
        .zIndex(1)

        // 常用功能区块
        Row() {
          this.renderFuncButton('全部设备', $r('app.media.quanbu'), '#667eea', () => {
            router.pushUrl({ url: 'pages/AllDevicesPage' })
          })
          this.renderFuncButton('添加设备', $r('app.media.jiahao'), '#43cea2', () => {
            router.pushUrl({ url: 'pages/AddDevicePage' })
          })
          this.renderFuncButton('场景联动', $r('app.media.changjingguanli'), '#ffb347', () => {})
        }
        .width('100%')
        .padding({ left: 24, right: 24 })
        .margin({ bottom: 16 })
        .zIndex(1)

        // 状态展示
        Row() {
          Column() {
            Text('家中设备在线')
              .fontSize(14)
              .fontColor('#666')
            Text(this.currentState)
              .fontSize(22)
              .fontWeight(FontWeight.Bold)
              .fontColor('#667eea')
          }
          .padding(16)
          .backgroundColor('#f5f6fa')
          .borderRadius(16)
          .layoutWeight(1)
          .margin({ right: 8 })

          Column() {
            Text('最新消息')
              .fontSize(14)
              .fontColor('#666')
            Text('暂无')
              .fontSize(22)
              .fontWeight(FontWeight.Bold)
              .fontColor('#ffb347')
          }
          .padding(16)
          .backgroundColor('#f5f6fa')
          .borderRadius(16)
          .layoutWeight(1)
          .margin({ left: 8 })
        }
        .width('100%')
        .padding({ left: 24, right: 24 })
        .zIndex(1)

        // 占位
        Blank().height(40)
      }
      .width('100%')
      .zIndex(2)
    }
    .width('100%')
    .height('100%')
  }

  @Builder
  private renderRoomCard(name: string, icon: Resource, color: string, onClick: () => void) {
    Button() {
      Column() {
        Image(icon)
          .width(40)
          .height(40)
          .fillColor(color)
          .margin({ bottom: 8 })
        Text(name)
          .fontSize(16)
          .fontWeight(FontWeight.Medium)
          .fontColor('#333')
      }
      .alignItems(HorizontalAlign.Center)
      .padding(16)
    }
    .backgroundColor('#fff')
    .borderRadius(18)
    .shadow({ radius: 8, color: 'rgba(102,126,234,0.08)', offsetX: 0, offsetY: 2 })
    .margin({ left: 20, right: 0 })
    .onClick(onClick)
    .width(110)
    .height(120)
  }

  @Builder
  private renderFuncButton(label: string, icon: Resource, color: string, onClick: () => void) {
    Button() {
      Column() {
        Image(icon)
          .width(28)
          .height(28)
          .fillColor(color)
          .margin({ bottom: 6 })
        Text(label)
          .fontSize(14)
          .fontColor('#333')
      }
      .alignItems(HorizontalAlign.Center)
      .padding(10)
    }
    .backgroundColor('#fff')
    .borderRadius(14)
    .shadow({ radius: 6, color: 'rgba(102,126,234,0.06)', offsetX: 0, offsetY: 2 })
    .margin({ right: 12 })
    .onClick(onClick)
    .width(90)
    .height(80)
  }
}
