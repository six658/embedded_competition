import router from '@ohos.router';

@Entry
@Component
struct ACPage {
  @State temperature: number = 24;
  @State mode: string = 'cool';
  @State isOn: boolean = false;

  build() {
    Column() {
      // 顶部导航
      Row() {
        Button() {
          Image($r('app.media.ic_public_back'))
            .width(24)
            .height(24)
        }
        .width(40)
        .height(40)
        .backgroundColor('transparent')
        .onClick(() => {
          router.back();
        })

        Text('空调控制')
          .fontSize(20)
          .fontWeight(FontWeight.Bold)
          .layoutWeight(1)
          .textAlign(TextAlign.Center)

        Blank()
          .width(40)
      }
      .width('100%')
      .padding({ left: 20, right: 20, top: 60, bottom: 20 })

      // 主要内容
      Column() {
        // 空调图标
        Image($r('app.media.jiajukongzhi_kongtiao'))
          .width(120)
          .height(120)
          .fillColor(this.isOn ? '#4CAF50' : '#9E9E9E')
          .margin({ top: 60, bottom: 40 })

        // 开关状态
        Text(this.isOn ? '已开启' : '已关闭')
          .fontSize(24)
          .fontWeight(FontWeight.Bold)
          .fontColor(this.isOn ? '#4CAF50' : '#9E9E9E')
          .margin({ bottom: 40 })

        // 开关按钮
        Toggle({ type: ToggleType.Switch, isOn: this.isOn })
          .onChange((isOn: boolean) => {
            this.isOn = isOn;
          })
          .margin({ bottom: 40 })

        // 控制选项
        if (this.isOn) {
          Column() {
            // 温度控制
            Row() {
              Button('-')
                .width(50)
                .height(50)
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .backgroundColor('#F5F5F5')
                .borderRadius(25)
                .onClick(() => {
                  if (this.temperature > 16) this.temperature--;
                })
              
              Text(`${this.temperature}°C`)
                .fontSize(32)
                .fontWeight(FontWeight.Bold)
                .margin({ left: 20, right: 20 })
              
              Button('+')
                .width(50)
                .height(50)
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .backgroundColor('#F5F5F5')
                .borderRadius(25)
                .onClick(() => {
                  if (this.temperature < 30) this.temperature++;
                })
            }
            .width('100%')
            .justifyContent(FlexAlign.Center)
            .margin({ bottom: 30 })

            // 模式选择
            Row() {
              ForEach(['cool', 'heat', 'auto'], (modeType: string) => {
                Button(this.getModeText(modeType))
                  .width(80)
                  .height(40)
                  .fontSize(14)
                  .fontWeight(FontWeight.Medium)
                  .backgroundColor(this.mode === modeType ? '#4CAF50' : '#F5F5F5')
                  .fontColor(this.mode === modeType ? Color.White : '#333333')
                  .borderRadius(20)
                  .margin({ right: 15 })
                  .onClick(() => {
                    this.mode = modeType;
                  })
              })
            }
            .width('100%')
            .justifyContent(FlexAlign.Center)
          }
          .width('100%')
          .margin({ top: 20 })
        }
      }
      .width('100%')
      .layoutWeight(1)
      .justifyContent(FlexAlign.Center)
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }

  private getModeText(mode: string): string {
    const modeMap: Record<string, string> = {
      'cool': '制冷',
      'heat': '制热',
      'auto': '自动'
    };
    return modeMap[mode] || mode;
  }
}

export default ACPage; 