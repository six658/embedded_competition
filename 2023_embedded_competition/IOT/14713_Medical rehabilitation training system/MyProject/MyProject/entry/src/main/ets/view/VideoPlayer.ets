import prompt from '@ohos.promptAction';
import { VideoSlider } from '../view/VideoPlaySlider';
import { prepared, finish, changeSliderTime } from '../model/VideoControll';
import {
  START_TIME,
  STRING_PERCENT,
  COMMON_NUM_DURATION,
  MESSAGE,
  ALL_PERCENT
} from '../common/constants/CommonConstants';

/**
 * video controller component
 */
@Component
export struct VideoPlayer {
  private source: string | Resource;
  private controller: VideoController;
  private previewUris: Resource = $r('app.media.preview');
  @Provide currentTime: number = 0;
  @Provide durationTime: number = 0;
  @Provide durationStringTime: string = START_TIME;
  @Provide currentStringTime: string = START_TIME;
  @Consume isPlay: boolean;
  @Consume isOpacity: boolean;
  @Consume flag: boolean;
  @Consume isLoading: boolean;
  @Consume progressVal: number;

  build() {
    Column() {
      Video({
        src: this.source,
        previewUri: this.previewUris,
        controller: this.controller
      })
        .width(ALL_PERCENT)
        .height(STRING_PERCENT.NINETY_PERCENT)
        .controls(false)
        .autoPlay(false)
        .objectFit(ImageFit.Contain)
        .loop(false)
        //实时获取视频播放当前时间戳
        .onUpdate((event) => {
          this.currentTime = event.time;
          this.currentStringTime = changeSliderTime(this.currentTime);
        })
        //回调获取视频总时长
        .onPrepared((event) => {
          prepared.call(this, event);
        })
        //视频播放结束
        .onFinish(() => {
          finish.call(this);
        })
        //视频播放出错
        .onError(() => {
          prompt.showToast({
            duration: COMMON_NUM_DURATION,
            message: MESSAGE
          });
        })
      VideoSlider({ controller: this.controller })
    }
  }
}