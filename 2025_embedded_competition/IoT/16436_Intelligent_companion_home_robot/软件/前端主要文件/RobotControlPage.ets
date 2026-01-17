import { request } from '../common/api';

@Entry
@Component
struct RobotControlPage {
  @State moveStatus: string = '未开始';
  @State isStarted: boolean = false;
  @State isLoading: boolean = false;
  @State errorMsg: string = '';

  private statusColor(): string {
    return this.isStarted ? '#43cea2' : '#ffb347';
  }

  private statusText(): string {
    return this.isStarted ? '已启动' : '未开始';
  }

  // 启动/停止切换
  private toggleStart() {
    this.isStarted = !this.isStarted;
    this.moveStatus = this.isStarted ? '已启动' : '未开始';
  }

  // 机器人移动指令
  private async sendMoveCommand(direction: string) {
    if (!this.isStarted) return;
    this.isLoading = true;
    this.errorMsg = '';
    try {
      // TODO: 替换为实际后端接口
      // await request<any>('/api/robot/move', 'POST', { direction });
      this.moveStatus = direction;
    } catch (e) {
      this.errorMsg = '指令发送失败';
    } finally {
      this.isLoading = false;
    }
  }

  build() {
    Column() {
      // 顶部大面积渐变背景和头像
      Column() {
        Blank()
          .width('100%')
          .height(220)
          .linearGradient({
            direction: GradientDirection.Bottom,
            colors: [['#667eea', 0.0], ['#764ba2', 1.0]]
          })
        // 头像发光
        Column() {
          Blank()
            .width(140)
            .height(140)
            .borderRadius(70)
            .backgroundColor('rgba(102,126,234,0.13)')
            .margin({ top: -120 })
          Image($r('app.media.robot_avatar'))
            .width(110)
            .height(110)
            .objectFit(ImageFit.Cover)
            .borderRadius(55)
            .shadow({ radius: 24, color: 'rgba(102,126,234,0.18)', offsetX: 0, offsetY: 8 })
            .margin({ top: -130, bottom: 10 })
          // 状态标签
          Row() {
            Image(this.isStarted ? $r('app.media.robot_start') : $r('app.media.robot_stop'))
              .width(18)
              .height(18)
              .margin({ right: 4 })
            Text(this.statusText())
              .fontSize(15)
              .fontWeight(FontWeight.Medium)
              .fontColor('#fff')
          }
          .padding({ left: 12, right: 12, top: 2, bottom: 2 })
          .backgroundColor(this.statusColor())
          .borderRadius(12)
          .margin({ bottom: 8 })
          // 发光分割线
          Blank()
            .width(60)
            .height(3)
            .backgroundColor('rgba(255,255,255,0.25)')
            .borderRadius(2)
            .margin({ bottom: 8 })
        }
        .alignItems(HorizontalAlign.Center)
      }
      .width('100%')
      .backgroundColor('#fff')

      // 标题与副标题
      Text('机器人移动控制')
        .fontSize(24)
        .fontWeight(FontWeight.Bold)
        .fontColor('#222')
        .margin({ top: 12, bottom: 2 })
      Text('当前动作：' + this.moveStatus)
        .fontSize(15)
        .fontColor('#888')
        .margin({ bottom: 18 })

      // 控制区大圆盘
      Column() {
        // 上
        Row() {
          Blank().width(60)
          Button() {
            Image($r('app.media.robot_up'))
              .width(32)
              .height(32)
          }
          .backgroundColor('#fff')
          .borderRadius(20)
          .shadow({ radius: 10, color: 'rgba(102,126,234,0.13)', offsetX: 0, offsetY: 2 })
          .onClick(() => this.sendMoveCommand('前进'))
          Blank().width(60)
        }
        .alignItems(VerticalAlign.Center)
        // 中
        Row() {
          Button() {
            Image($r('app.media.robot_left'))
              .width(32)
              .height(32)
          }
          .backgroundColor('#fff')
          .borderRadius(20)
          .shadow({ radius: 10, color: 'rgba(102,126,234,0.13)', offsetX: 0, offsetY: 2 })
          .onClick(() => this.sendMoveCommand('左转'))
          Blank().width(18)
          Button() {
            Image(this.isStarted ? $r('app.media.robot_stop') : $r('app.media.robot_start'))
              .width(38)
              .height(38)
          }
          .backgroundColor(this.isStarted ? '#ffb347' : '#43cea2')
          .borderRadius(24)
          .shadow({ radius: 16, color: this.isStarted ? 'rgba(255,179,71,0.18)' : 'rgba(67,206,162,0.18)', offsetX: 0, offsetY: 6 })
          .onClick(() => this.toggleStart())
          Blank().width(18)
          Button() {
            Image($r('app.media.robot_right'))
              .width(32)
              .height(32)
          }
          .backgroundColor('#fff')
          .borderRadius(20)
          .shadow({ radius: 10, color: 'rgba(102,126,234,0.13)', offsetX: 0, offsetY: 2 })
          .onClick(() => this.sendMoveCommand('右转'))
        }
        .alignItems(VerticalAlign.Center)
        // 下
        Row() {
          Blank().width(60)
          Button() {
            Image($r('app.media.robot_down'))
              .width(32)
              .height(32)
          }
          .backgroundColor('#fff')
          .borderRadius(20)
          .shadow({ radius: 10, color: 'rgba(102,126,234,0.13)', offsetX: 0, offsetY: 2 })
          .onClick(() => this.sendMoveCommand('后退'))
          Blank().width(60)
        }
        .alignItems(VerticalAlign.Center)
      }
      .width(240)
      .padding(24)
      .backgroundColor('rgba(102,126,234,0.06)')
      .borderRadius(120)
      .margin({ top: 10, bottom: 28 })
      .alignItems(HorizontalAlign.Center)

      // 错误提示
      if (this.errorMsg) {
        Row() {
          Image($r('app.media.robot_stop'))
            .width(18)
            .height(18)
            .margin({ right: 6 })
          Text(this.errorMsg)
            .fontSize(14)
            .fontColor('#FF3B30')
        }
        .padding({ left: 16, right: 16, top: 8, bottom: 8 })
        .backgroundColor('#fff')
        .borderRadius(10)
        .shadow({ radius: 6, color: 'rgba(255,59,48,0.08)', offsetX: 0, offsetY: 2 })
        .margin({ bottom: 12 })
        .alignItems(VerticalAlign.Center)
      }
      Blank().height(30)
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#f8f8f8')
  }
}

export default RobotControlPage; 