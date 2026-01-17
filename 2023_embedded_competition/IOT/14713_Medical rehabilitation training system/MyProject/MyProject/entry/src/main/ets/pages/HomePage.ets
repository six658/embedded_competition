import router from '@ohos.router'
import CommonConstants from '../common/constants/CommonConstants'
@Entry
@Component
export struct HomePage {
  @State GoldButtonWidthSize:number=45
  @State GoldButtonHeightSize:number=45
  //有两个值 true false
  @State flag:boolean = true
  //轮播图
  //如果是1播放一次，-1无限次循环
  @State iteration: number = 1
  //初始状态
  @State state:AnimationStatus = AnimationStatus.Initial
  //false从前往后播 true从后往前
  @State reverse:boolean = false

  @State message: string = '首页'
  @State array:Array<classEntity>=[
    {name1:"久坐臀腿激活",msg1:"碎片时间，臀腿即刻改变",name2:"久坐臀腿激活",msg2:"碎片时间，臀腿即刻改变",name3:"久坐臀腿激活",msg3:"碎片时间，臀腿即刻改变"},
    {name1:"久坐臀腿激活",msg1:"碎片时间，臀腿即刻改变",name2:"久坐臀腿激活",msg2:"碎片时间，臀腿即刻改变",name3:"久坐臀腿激活",msg3:"碎片时间，臀腿即刻改变"},
 
  ]

  //当组件显示的时候
  aboutToAppear(){
    this.state = AnimationStatus.Running//running
    this.iteration = -1//无限次循环
  }
  
  build() {
    Column() {
      Column() {

        Row() {
          Column() {
            Image($r('app.media.sun'))
              .width("20.38%")
              .height("70%")
              .offset({ x: "392.78px", y: "52px" })
              .borderRadius("50vp")
            Column() {
              Text("你好！")
                .width("100%")
                .height("60%")
                .offset({ x: "0px", y: "21.99px" })
                .fontColor("#337559")
                .fontSize("30fp")
                .fontWeight(FontWeight.Bolder)
              Text("欢迎来到医疗康复训练系统")
                .width("100%")
                .height("40%")
                .fontColor("#337559")
                .fontSize("15fp")
                .fontWeight(FontWeight.Bold)
            }            
            .width("67.22%")
            .height("92.43vp")
            .offset({ x: "-81.51px", y: "-208px" })
            .alignItems(HorizontalAlign.End)
          }          
          .width("100%")
          .height("100%")
        }
        .width("100%")
        .height("15%")

        //轮播图
        // Image($r('app.media.lunbotu'))
        //   .width("100%")
        //   .height("20%")
        //   .objectFit(ImageFit.Fill)
        ImageAnimator()
          .images(
          [
            {
              src:"/res/banner01.png",
              duration:3000//时间
              // width:"100%",
              // height:"100%"

            },
            {
              src:"/res/banner02.jpg",
              duration:3000//时间
              // width:"100%",
              // height:"100%"
            },
            {
              src:"/res/banner04.jpg",
              duration:3000//时间
              // width:"100%",
              // height:"100%"
            }

          ]
        )
        .state(this.state)
        .reverse(this.reverse)
        .iterations(this.iteration)
        .fixedSize(true)//设置图片跟随容器的大小，优先级高
        .width("100%")
        .height("20%")




        Row() {
          //定制食谱
          Column() {
            Image($r('app.media.food'))
              .width(this.GoldButtonWidthSize)
              .height(this.GoldButtonHeightSize)
              .offset({ x: "0px", y: "44.67px" })
              .objectFit(ImageFit.Fill)
              .onClick(this.onTestClick.bind(this))
              .animation({//属性动画
                duration:1000,//播放时间
                curve:Curve.EaseOut,//值的变化状态
                delay:300,//延迟播放
                iterations:1,//播放的次数
                playMode:PlayMode.Normal//播放的形式
              })
            Text("定制食谱")
              .width("100%")
              .height("30vp")
              .offset({ x: "0px", y: "28px" })
              .fontColor("#337559")
              .textAlign(TextAlign.Center)
              .fontSize("13fp")
              .fontWeight(500)
          }          
          .width("25%")
          .height("100%")
          .alignItems(HorizontalAlign.Center)



          //健康头条
          Column() {
            Image($r('app.media.headline'))
              .width(45)
              .height(45)
              .offset({ x: "0px", y: "44.67px" })
              .objectFit(ImageFit.Fill)

            Text("健康头条")
              .width("100%")
              .height("30vp")
              .offset({ x: "0px", y: "28px" })
              .fontColor("#337559")
              .textAlign(TextAlign.Center)
              .fontSize("13fp")
              .fontWeight(500)
          }          
          .width("25%")
          .height("100%")
          .alignItems(HorizontalAlign.Center)


          //康复课程
          Column() {
            Image($r('app.media.class'))
              .width(45)
              .height(45)
              .offset({ x: "0px", y: "44.67px" })
              .objectFit(ImageFit.Fill)
              .onClick(()=>{
                router.pushUrl({
                  url: CommonConstants.VIDEO_URL
                })
              })

            Text("康复课程")
              .width("100%")
              .height("30vp")
              .offset({ x: "0px", y: "28px" })
              .fontColor("#337559")
              .textAlign(TextAlign.Center)
              .fontSize("13fp")
              .fontWeight(500)
          }          
          .width("25%")
          .height("100%")
          .alignItems(HorizontalAlign.Center)


          //助眠音乐
          Column() {
            Image($r('app.media.music'))
              .width(45)
              .height(45)
              .offset({ x: "0px", y: "44.67px" })
              .objectFit(ImageFit.Fill)
              .onClick(()=>{
                router.pushUrl({
                  url: CommonConstants.MUSIC_URL
                })
              })

            Text("助眠音乐")
              .width("100%")
              .height("30vp")
              .offset({ x: "0px", y: "28px" })
              .fontColor("#337559")
              .textAlign(TextAlign.Center)
              .fontSize("13fp")
              .fontWeight(500)

          }          
          .width("25%")
          .height("100%")
          .alignItems(HorizontalAlign.Center)
        }        
        .width("100%")
        .height("10%")


        Row() {
          Text("康复好课")
            .width("200vp")
            .height("100%")
            .offset({ x: "-4.5vp", y: "0vp" })
            .fontColor("#337559")
            .margin({ left: "20vp" })
            .textAlign(TextAlign.Start)
            .fontSize("18fp")
            .fontWeight(FontWeight.Bold)
          Row()
            .width("40%")
            .height("100%")
        }        
        .width("100%")
        .height("5%")

        //康复好课列表
        List() {
          ForEach(this.array,
          (item1: any, idx1: number) => {
          ListItem() {
            Column() {

              Flex({ justifyContent: FlexAlign.Start, alignItems: ItemAlign.Center }) {
                Image($r('app.media.tuntui'))
                  .width("40%")
                  .height("75%")
                  .offset({ x: "17.82px", y: "0px" })
                  .borderRadius("15vp")
                  .objectFit(ImageFit.Fill)
                Column() {
                  Text("臀腿训练")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                  Text("碎片时间,臀腿即刻改变")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                }                
                .width("58.45%")
                .height("76.78vp")
                .offset({ x: "45.63px", y: "0px" })
              }              
              .width("100%")
              .height("33%")
              .offset({ x: "0px", y: "0px" })

              Flex({ justifyContent: FlexAlign.Start, alignItems: ItemAlign.Center }) {
                Image($r('app.media.jianjing'))
                  .width("40%")
                  .height("75%")
                  .offset({ x: "17.82px", y: "0px" })
                  .borderRadius("15vp")
                  .objectFit(ImageFit.Fill)
                Column() {
                  Text("肩颈酸痛缓解")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                  Text("快速缓解由低头引起的肩颈不适")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                }                
                .width("58.45%")
                .height("76.78vp")
                .offset({ x: "45.63px", y: "0px" })
              }              
              .width("100%")
              .height("33%")
              .offset({ x: "0px", y: "0px" })

              Flex({ justifyContent: FlexAlign.Start, alignItems: ItemAlign.Center }) {
                Image($r('app.media.xiaozhong'))
                  .width("40%")
                  .height("75%")
                  .offset({ x: "17.82px", y: "0px" })
                  .borderRadius("15vp")
                Column() {
                  Text("消肿操")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                  Text("睡前一遍，消除水肿")
                    .width("100%")
                    .height("50%")
                    .fontColor("#337559")
                    .fontSize("15fp")
                }                
                .width("58.45%")
                .height("76.78vp")
                .offset({ x: "45.63px", y: "0px" })
              }              
              .width("100%")
              .height("33%")
            }            
            .width("100%")
            .height("100%")
          }          
          .width("100%")
          .height("100%")})
        }        
        .width("100%")
        .height("50%")
        .backgroundColor("#ffffff")
        .listDirection(Axis.Horizontal)
      }      
      .width("100%")
      .height("100%")
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }

  //事件的绑定 记得添加@Entry
  onTestClick(){
    //对应的操作
    console.error("点击了呢---")
    if(this.flag)
    {
      this.GoldButtonWidthSize = 60
      this.GoldButtonHeightSize = 60
    }
    else
    {
      this.GoldButtonWidthSize = 45
      this.GoldButtonHeightSize = 45
    }
    this.flag = !this.flag



//    //操作光标
//    //返回第几个字符之后
//    this.controller.caretPosition(1)
  }
}
//推荐课程列表的实体类
export class classEntity{
  constructor(public name1:string,public name2:string,public name3:string,public msg1:string,public msg2:string,public msg3:string) {
    this.name1 = name1
    this.name2 = name2
    this.name3 = name3
    this.msg1 = msg1
    this.msg2 = msg2
    this.msg3 = msg3
    }
}