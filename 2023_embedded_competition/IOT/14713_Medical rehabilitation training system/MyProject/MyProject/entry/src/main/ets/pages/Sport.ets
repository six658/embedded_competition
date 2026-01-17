@Entry
@Component
export struct SportPage {
  @State ChangeValue:string = "";
  @State SearchValue:string = "";
  controller:SearchController = new SearchController()
  @State message: string = '训练'
//  @State SportsData: any = []

  build() {
    Column() {
      Column() {
        Row() {
          //搜索  //监听 输入时候的文字 及 点击搜索时候的文字
          Search({value:this.ChangeValue,placeholder:"请输入训练名称",controller:this.controller})
            .searchButton("搜索")
            .width("100%")
            .height("40vp")
            .backgroundColor(Color.White)
            .placeholderColor(Color.Gray)
            .placeholderFont({size:15,weight:390})
            .textFont({size:15,weight:390})
            .onChange((value:string)=>{
              this.ChangeValue = value
            })//监听 输入时候的文字
            .onSubmit((value:string)=>{1111
              this.SearchValue = value
            })//监听 点击搜索时候的文字
        }        
        .width("100%")
        .height("10%")
        Column() {
          Row() {
            Text("我的训练")
              .width("200vp")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .fontSize("25fp")
              .fontWeight(FontWeight.Bolder)
          }          
          .width("100%")
          .height("8%")
          //康复训练列表
          List() {
//            ForEach(this.SportsData,(item)=>{
              ListItem() {
                Row() {
                  Image($r('app.media.tuntui'))
                    .width("40%")
                    .height("95%")
                    .offset({ x: "43.38px", y: "7px" })
                    .borderRadius("25vp")
                    .objectFit(ImageFit.Fill)
                  Column() {
                    Text("臀腿训练")
                      .width("100%")
                      .height("50%")
                      .fontColor("#337559")
                      .margin({ left: "10vp" })
                      .fontSize("15fp")
                      .fontWeight(500)
                    Text("碎片时间,臀腿即刻改变")
                      .width("100%")
                      .height("50%")
                      .fontColor("#337559")
                      .margin({ left: "10vp" })
                      .fontSize("15fp")
                      .fontWeight(500)
                  }
                  .width("55%")
                  .height("100%")
                  .offset({ x: "42.76px", y: "0px" })
                }
                .width("100%")
                .height("100%")
              }
              .width("100%")
              .height("100vp")
              .borderRadius("15vp")
              .backgroundColor("rgba(162,190,128,0.66)")
              .margin({ bottom: "5vp" })
//            })
            ListItem() {
              Row() {
                Image($r('app.media.jianjing'))
                  .width("40%")
                  .height("95%")
                  .offset({ x: "43.38px", y: "7px" })
                  .borderRadius("25vp")
                  .objectFit(ImageFit.Fill)
                Column() {
                  Text("肩颈放松")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .margin({ left: "10vp" })
                    .fontSize("15fp")
                    .fontWeight(500)
                  Text("快速缓解由低头引起的肩颈不适")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .margin({ left: "10vp" })
                    .fontSize("15fp")
                    .fontWeight(500)
                }
                .width("55%")
                .height("100%")
                .offset({ x: "42.76px", y: "0px" })
              }
              .width("100%")
              .height("100%")
            }
            .width("100%")
            .height("100vp")
            .borderRadius("15vp")
            .backgroundColor("rgba(162,190,128,0.66)")
            .margin({ bottom: "5vp" })

          }          
          .width("100%")
          .height("92%")
        }        
        .width("100%")
        .height("90%")
        .backgroundColor("#ffffff")
      }      
      .width("100%")
      .height("100%")
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }
}
