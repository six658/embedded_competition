import router from '@ohos.router'
@Entry
@Component
export struct DataPage {
  @State message: string = '数据'

  build() {
    Column() {
      Column() {
        Row() {
          Text("数据记录")
            .width("100%")
            .height("100%")
            .offset({ x: "0px", y: "0" })
            .fontColor("#337559")
            .textAlign(TextAlign.Center)
            .fontSize("30fp")
            .fontWeight(FontWeight.Bolder)
        }        
        .width("100%")
        .height("10%")
        .alignItems(VerticalAlign.Bottom)
        Row() {
          Flex({ justifyContent: FlexAlign.Start, alignItems: ItemAlign.Center }) {
            Image($r('app.media.Donutchart'))
              .width("52%")
              .height("88.94%")
              .offset({ x: "65.7px", y: "0px" })
              .objectFit(ImageFit.Fill)
            Column() {
              Column() {
                Text("步数")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "30.94px" })
                  .fontColor("#5a7a5c")
                  .fontSize("12fp")
                  .fontWeight(600)
                Text("0步")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "-12.42px" })
                  .fontColor("#5a7a5c")
                  .textOverflow({ overflow: TextOverflow.Clip })
                  .decoration({ type: TextDecorationType.None })
                  .fontSize("15fp")
                  .fontWeight(FontWeight.Bold)
              }              
              .width("100%")
              .height("33%")
              Column() {
                Text("中高强度")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "30.94px" })
                  .fontColor("#5a7a5c")
                  .fontSize("12fp")
                  .fontWeight(600)
                Text("0分钟")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "-12.42px" })
                  .fontColor("#5a7a5c")
                  .textOverflow({ overflow: TextOverflow.Clip })
                  .decoration({ type: TextDecorationType.None })
                  .fontSize("15fp")
                  .fontWeight(FontWeight.Bold)
              }              
              .width("100%")
              .height("33%")
              Column() {
                Text("训练小时数")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "30.94px" })
                  .fontColor("#5a7a5c")
                  .fontSize("12fp")
                  .fontWeight(600)
                Text("0小时")
                  .width("100%")
                  .height("50%")
                  .offset({ x: "0px", y: "-12.42px" })
                  .fontColor("#5a7a5c")
                  .textOverflow({ overflow: TextOverflow.Clip })
                  .decoration({ type: TextDecorationType.None })
                  .fontSize("15fp")
                  .fontWeight(FontWeight.Bold)
              }              
              .width("100%")
              .height("33%")
            }            
            .width("35%")
            .height("85%")
            .offset({ x: "116.67px", y: "0px" })
          }          
          .width("100%")
          .height("100%")
        }        
        .width("100%")
        .height("30%")
        .alignItems(VerticalAlign.Center)
        Row() {
          Image($r('app.media.exercisedata'))
            .width("80%")
            .height("100%")
            .align(Alignment.Center)
            .offset({ x: "108px", y: "0" })
            .objectFit(ImageFit.Fill)
        }        
        .width("100%")
        .height("30%")
        .alignItems(VerticalAlign.Bottom)
        Column() {
          Row() {
            Text("建议:")
              .width("100%")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .fontSize("25fp")
              .fontWeight(FontWeight.Bolder)
          }          
          .width("100%")
          .height("50%")
          Row() {
            Text("降低强度")
              .width("100%")
              .height("100%")
              .fontColor("#337559")
              .textAlign(TextAlign.Center)
              .fontSize("15fp")
              .fontWeight(FontWeight.Bolder)
          }          
          .width("100%")
          .height("50%")
        }        
        .width("100%")
        .height("15%")
        .offset({ x: "0px", y: "40.91px" })
      }      
      .width("100%")
      .height("100%")
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }
  GoSetting(){
    router.push({ url: 'pages/Enter' })
  }
}