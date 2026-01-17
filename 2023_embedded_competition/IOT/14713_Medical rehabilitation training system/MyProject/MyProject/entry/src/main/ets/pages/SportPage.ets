import { getSportData } from '../net/ApiServer'
@Entry
@Component
export struct SportPage {
  //搜索
  @State ChangeValue:string = "";
  @State SearchValue:string = "";
  controller:SearchController = new SearchController()//搜索控制器
  @State message: string = 'Hello World'
  @State SportsData:any = []
  @State array:Array<sportEntity>=[
    {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"}
    // {name:"肩颈酸痛缓解",msg:"快速缓解由低头引起的肩颈不适"},
    // {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"},
    // {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"},
    // {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"},
    // {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"},
    // {name:"久坐臀腿激活",msg:"碎片时间，臀腿即刻改变"}

  ]

  getSportListData(){
    getSportData(1,{
      onSuccess:(value)=>{
        this.SportsData = value.SportData
        console.error("请求成功了--->>>"+this.SportsData[1].name)
        console.error("请求成功了--->>>"+this.SportsData[1].content)
      }
    })
  }
//当自定义组件显示的时候
  aboutToAppear(){
    //当自定义组件显示的时候发起请求
    this.getSportListData()
  }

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
              //监听 输入时候的文字
            .onChange((value:string)=>{
              this.ChangeValue = value
            })
              //监听 点击搜索时候的文字
            .onSubmit((value:string)=>{
              this.SearchValue = value
            })
        }        
        .width("100%")
        .height("10%")

        Column() {
          Row() {
            Text("我的训练")
              .width("50%")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .fontSize("25fp")
              .fontWeight(FontWeight.Bolder)
          }          
          .width("100%")
          .height("7%")
          
          //训练列表
          List() {
            ForEach(this.array,
              (item1: any, idx1: number)=>{
              ListItem() {
                Row() {
                  Image($r('app.media.tuntui'))
                    .width("40%")
                    .height("90%")
                    .offset({ x: "31.93px", y: "-17px" })
                    .borderRadius("20vp")
                    .objectFit(ImageFit.Fill)
                  Column() {
                    Text("臀腿训练")
                      .width("100%")
                      .height("50%")
                      .offset({ x: "0px", y: "12.63px" })
                      .fontColor("#337559")
                      .fontSize("15fp")
                    Text("臀腿训练，即刻开始")
                      .width("100%")
                      .height("50%")
                      .offset({ x: "0px", y: "-11.23px" })
                      .fontColor("#337559")
                      .fontSize("15fp")
                  }
                  .width("55%")
                  .height("100%")
                  .offset({ x: "54px", y: "0px" })
                }
                .width("100%")
                .height("100%")
                .alignItems(VerticalAlign.Bottom)
              }
              .width("100%")
              .height("100vp")
              .borderRadius("20vp")
              .backgroundColor("#ffffff")
            })

          }          
          .width("100%")
          .height("93%")
        }        
        .width("100%")
        .height("90%")
      }      
      .width("100%")
      .height("100%")
      .alignItems(HorizontalAlign.End)
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }
}
export class sportEntity{
  constructor(public name:string,public msg:string) {
    this.name = name
    this.msg = msg
  }
}