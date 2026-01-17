import MusicTitleBar from '../view/MusicTitleBar'
@Entry
@Component
struct MuPage {
  @State message: string = 'Hello World'
  @State array:Array<MusicEntity>=[
    {name1:"歌名",name2:"歌名",name3:"歌名"},
    {name1:"歌名",name2:"歌名",name3:"歌名"},
    {name1:"歌名",name2:"歌名",name3:"歌名"}
 
  ]

  build() {
    Column() {
      Column() {
        Column() {
          MusicTitleBar({title:$r('app.string.music_title')})
          List() {
            ForEach(this.array,
            (item1: any, idx1: number) => {
            ListItem() {
              Column() {
                Flex() {
                  Image($r('app.media.music1'))
                    .width("30%")
                    .height("90%")
                    .borderRadius("20vp")
                    .objectFit(ImageFit.Fill)
                  Column() {
                    Text("歌名")
                      .width("100%")
                      .height("50%")
                      .fontColor("#ffffff")
                      .textAlign(TextAlign.Center)
                      .fontSize("18fp")
                      .fontWeight(FontWeight.Bold)
                    Button("播放")
                      .width("35%")
                      .height("40%")
                      .backgroundColor("#8cae61")
                      .fontColor("#337559")
                      .fontWeight(FontWeight.Bold)
                  }                  
                  .width("70%")
                  .height("100%")
                  .backgroundColor("#b0c892")
                }                
                .width("100%")
                .height("33.333%")
                .backgroundColor("#b0c892")
                Flex() {
                  Image($r('app.media.music2'))
                    .width("30%")
                    .height("90%")
                    .borderRadius("20vp")
                    .objectFit(ImageFit.Fill)
                  Column() {
                    Text("歌名")
                      .width("100%")
                      .height("50%")
                      .fontColor("#ffffff")
                      .textAlign(TextAlign.Center)
                      .fontSize("18fp")
                      .fontWeight(FontWeight.Bold)
                    Button("播放")
                      .width("35%")
                      .height("40%")
                      .backgroundColor("#8cae61")
                      .fontColor("#337559")
                      .fontWeight(FontWeight.Bold)
                  }                  
                  .width("70%")
                  .height("100%")
                  .backgroundColor("#b0c892")
                }                
                .width("100%")
                .height("33.333%")
                .backgroundColor("#b0c892")
                Flex() {
                  Image($r('app.media.music3'))
                    .width("30%")
                    .height("90%")
                    .borderRadius("20vp")
                    .objectFit(ImageFit.Fill)
                  Column() {
                    Text("歌名")
                      .width("100%")
                      .height("50%")
                      .fontColor("#ffffff")
                      .textAlign(TextAlign.Center)
                      .fontSize("18fp")
                      .fontWeight(FontWeight.Bold)
                    Button("播放")
                      .width("35%")
                      .height("40%")
                      .backgroundColor("#8cae61")
                      .fontColor("#337559")
                      .fontWeight(FontWeight.Bold)
                  }                  
                  .width("70%")
                  .height("100%")
                  .backgroundColor("#b0c892")
                }                
                .width("100%")
                .height("33.333%")
                .borderRadius("20vp")
                .backgroundColor("#b0c892")
              }              
              .width("100%")
              .height("100%")
              .alignItems(HorizontalAlign.Start)
            }            
            .width("100%")
            .height("45%")})
          }          
          .width("100%")
          .height("100%")
        }        
        .width("100%")
        .height("100%")
        .alignItems(HorizontalAlign.Start)
      }      
      .width("100%")
      .height("100%")
      .backgroundColor("#a2be80")
      .alignItems(HorizontalAlign.Start)
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }
}
//音乐列表实体类
export class MusicEntity{
  constructor(public name1:string,public name2:string,public name3:string) {
    this.name1 = name1
    this.name2 = name2
    this.name3 = name3
  }
}