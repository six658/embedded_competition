import { SportPage } from './SportPage';
import { MePage } from './MePage';
import { DataPage } from './DataPage';

import { HomePage } from './HomePage';


//TODO 点击事件的冲突问题 子父控件 或者容器 同一位置出现两个点击事件
@Entry
@Component
struct Home {
  @State message: string = 'Hello World'
  @State selectPosition: number = 0
  //Tabs的控制器
  private controller: TabsController = new TabsController()

  @Builder HomeBuilder(index: number){
      Column() {
        Image((this.selectPosition == index)?$r('app.media.home_green'):$r('app.media.home'))
          .width(50)
          .height(50)
          .offset({ x: "0px", y: "21.83px" })
          .objectFit(ImageFit.Cover)
        Text("首页")
          .width("70%")
          .offset({ x: "-1px", y: "23px" })
          .fontColor((this.selectPosition == index ?"#337559":"#000000"))
          .textAlign(TextAlign.Center)
          .fontSize("15fp")
          .fontWeight(FontWeight.Bold)
      }
      .width("100%")
      .height("100%")
  }

  @Builder SportBuilder(index: number){
    Column() {
      Image((this.selectPosition == index)?$r('app.media.sport_green'):$r('app.media.sport'))
        .width(50)
        .height(50)
        .offset({ x: "0px", y: "21.83px" })
        .objectFit(ImageFit.Cover)
      Text("训练")
        .width("70%")
        .offset({ x: "-1px", y: "23px" })
        .fontColor((this.selectPosition == index ?"#337559":"#000000"))
        .textAlign(TextAlign.Center)
        .fontSize("15fp")
        .fontWeight(FontWeight.Bold)
    }
    .width("100%")
    .height("100%")
  }

  @Builder DataBuilder(index: number){
    Column() {
      Image((this.selectPosition == index)?$r('app.media.data_green'):$r('app.media.data'))
        .width(50)
        .height(50)
        .offset({ x: "0px", y: "21.83px" })
        .objectFit(ImageFit.Cover)
      Text("数据")
        .width("70%")
        .offset({ x: "-1px", y: "23px" })
        .fontColor((this.selectPosition == index ?"#337559":"#000000"))
        .textAlign(TextAlign.Center)
        .fontSize("15fp")
        .fontWeight(FontWeight.Bold)
    }
    .width("100%")
    .height("100%")
  }

  @Builder MeBuilder(index: number){
    Column() {
      Image((this.selectPosition == index)?$r('app.media.me_green'):$r('app.media.me'))
        .width(50)
        .height(50)
        .offset({ x: "0px", y: "21.83px" })
        .objectFit(ImageFit.Cover)
      Text("我的")
        .width("70%")
        .offset({ x: "-1px", y: "23px" })
        .fontColor((this.selectPosition == index ?"#337559":"#000000"))
        .textAlign(TextAlign.Center)
        .fontSize("15fp")
        .fontWeight(FontWeight.Bold)
    }
    .width("100%")
    .height("100%")
  }

//  //当Home按钮被点击的时候
//  public HomeClick(){
//    //通过 this.selectPosition 赋值
//    this.selectPosition = 0
//  }
//  //当Sport按钮被点击的时候
//  public SportClick(){
//    //通过 this.selectPosition 赋值
//    this.selectPosition = 1
//  }
//  //当Data按钮被点击的时候
//  public DataClick(){
//    //通过 this.selectPosition 赋值
//    this.selectPosition = 2
//  }
//  //当Me按钮被点击的时候
//  public MeClick(){
//    //通过 this.selectPosition 赋值
//    this.selectPosition = 3
//  }


  build() {
    Column() {
      Tabs({barPosition:BarPosition.End,controller:this.controller}){
        //首页
        TabContent(){
          HomePage({})
//          Row(){
//            Text("首页").fontSize(35)
//          }.width("100%")
        }.tabBar(this.HomeBuilder(0))
        //训练
        TabContent(){
          SportPage({})
//          Row(){
//            Text("训练").fontSize(35)
//          }.width("100%")
        }.tabBar(this.SportBuilder(1))
        //数据
        TabContent(){
          DataPage({})
//          Row(){
//            Text("数据").fontSize(35)
//          }.width("100%")
        }.tabBar(this.DataBuilder(2))
        //我的
        TabContent(){
          MePage({})
//          Row(){
//            Text("我的").fontSize(35)
//          }.width("100%")
        }.tabBar(this.MeBuilder(3))

      }
      .vertical(false) //导航栏设置横向
      .barHeight(80)
      .barWidth("100%")
      .onChange((index:number)=>{
        this.selectPosition = index
      }).width("100%")
      .backgroundColor("#a2be80")

//      Flex({ direction: FlexDirection.Column, justifyContent: FlexAlign.End }) {
//        Flex() {
//          Row() {
//            Image($r('app.media.fengmian'))
//              .width("15.4%")
//              .height("70.91%")
//              .offset({ x: "240.65px", y: "0px" })
//              .borderRadius("50vp")
//            Text("首页")
//              .width("200vp")
//              .height("60vp")
//              .offset({ x: "73px", y: "0px" })
//              .fontColor("#337559")
//              .textAlign(TextAlign.Center)
//              .fontSize("25fp")
//              .fontWeight(FontWeight.Bold)
//          }
//          .width("100%")
//          .height("75.81vp")
//          .alignItems(VerticalAlign.Center)
//        }
//        .width("100%")
//        .height("100vp")
//        .flexGrow(1)

//        Row() {
//          //首页
//          Column() {
//            Image((this.selectPosition == 0)?$r('app.media.home_green'):$r('app.media.home'))
//              .width("60%")
//              .height("60%")
//              .offset({ x: "0px", y: "21.83px" })
//              .objectFit(ImageFit.Cover)
//            Text("首页")
//              .width("70%")
//              .height("30%")
//              .offset({ x: "-1px", y: "23px" })
//              .fontColor((this.selectPosition == 0 ?"#337559":"#000000"))
//              .textAlign(TextAlign.Center)
//              .fontSize("13fp")
//              .fontWeight(FontWeight.Bold)
//          }
//          .width("25%")
//          .height("100%")
//          .onClick(this.HomeClick.bind(this))
//          //训练
//          Column() {
//            Image((this.selectPosition == 1)?$r('app.media.sport_green'):$r('app.media.sport'))
//              .width("60%")
//              .height("60%")
//              .offset({ x: "0px", y: "21.83px" })
//              .objectFit(ImageFit.Contain)
//            Text("训练")
//              .width("70%")
//              .height("30%")
//              .offset({ x: "0px", y: "23px" })
//              .fontColor((this.selectPosition == 1 ?"#337559":"#000000"))
//              .textAlign(TextAlign.Center)
//              .fontSize("13fp")
//              .fontWeight(FontWeight.Bold)
//          }
//          .width("25%")
//          .height("100%")
//          .onClick(this.SportClick.bind(this))
//
//          //数据
//          Column() {
//            Image((this.selectPosition == 2)?$r('app.media.data_green'):$r('app.media.data'))
//              .width("60%")
//              .height("60%")
//              .offset({ x: "0px", y: "21.83px" })
//              .objectFit(ImageFit.Cover)
//            Text("数据")
//              .width("70%")
//              .height("30%")
//              .offset({ x: "0px", y: "23px" })
//              .fontColor((this.selectPosition == 2 ?"#337559":"#000000"))
//              .textAlign(TextAlign.Center)
//              .fontSize("13fp")
//              .fontWeight(FontWeight.Bold)
//          }
//          .width("25%")
//          .height("100%")
//          .onClick(this.DataClick.bind(this))
//
//          //我的
//          Column() {
//            Image((this.selectPosition == 3)?$r('app.media.me_green'):$r('app.media.me'))
//              .width("60%")
//              .height("60%")
//              .offset({ x: "0px", y: "21.83px" })
//              .objectFit(ImageFit.Fill)
//            Text("我的")
//              .width("70%")
//              .height("30%")
//              .offset({ x: "0px", y: "23px" })
//              .fontColor((this.selectPosition == 3 ?"#337559":"#000000"))
//              .textAlign(TextAlign.Center)
//              .fontSize("13fp")
//              .fontWeight(FontWeight.Bold)
//          }
//          .width("25%")
//          .height("100%")
//          .onClick(this.MeClick.bind(this))
//
//        }
//        .width("100%")
//        .height("10%")
//        .backgroundColor("#a2be80")
//        .alignItems(VerticalAlign.Center)
//      }
//      .width("100%")
//      .height("100%")
    }
    .width("100%")
    .height("100%")
  }
}
