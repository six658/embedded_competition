import { COMMON_NUM_MINUTE, COMMON_NUM_DOUBLE, ZERO_STR, SPLIT, STACK_STYLE } from '../common/constants/CommonConstants';

//video component prepared callback
export function prepared(event) {
  //获取视频资源时长，单位（秒）
  this.durationTime = event.duration;
  // 转成mm:ss类型，计算其mm 和 ss
  let second: number = event.duration % COMMON_NUM_MINUTE;
  let min: number = parseInt((event.duration / COMMON_NUM_MINUTE).toString());
  let head = min < COMMON_NUM_DOUBLE ? `${ZERO_STR}${min}` : min;
  let end = second < COMMON_NUM_DOUBLE ? `${ZERO_STR}${second}` : second;
  this.durationStringTime = `${head}${SPLIT}${end}`;
  this.flag = true;
};

// video component finish callback
export function finish() {
  // 结束播放后修改isPlay 重新渲染控制图标,控制图标显形
  this.isPlay = false;
  this.isOpacity = false;
};

// video slider component onchange callback
export function sliderOnchange(value: number, mode: SliderChangeMode) {
  this.currentTime = parseInt(value.toString());
  this.controller.setCurrentTime(parseInt(value.toString()), SeekMode.Accurate);
  if (mode === SliderChangeMode.Begin) {
    this.isOpacity = false;
  }
  if (mode === SliderChangeMode.Moving) {
    this.isOpacity = false;
  }
  if (mode === SliderChangeMode.End) {
    this.isOpacity = true;
  }
};

// get video  string of current time
// @param  the number of current time
//@return the string of current time
export function changeSliderTime(value: number): string {
  let second: number = value % COMMON_NUM_MINUTE;
  let min: number = parseInt((value / COMMON_NUM_MINUTE).toString());
  let head = min < COMMON_NUM_DOUBLE ? `${ZERO_STR}${min}` : min;
  let end = second < COMMON_NUM_DOUBLE ? `${ZERO_STR}${second}` : second;
  let nowTime = `${head}${SPLIT}${end}`;
  return nowTime;
};

//icon onclick callback
export function iconOnclick() {
  if (this.isPlay) {
    this.controller.pause()
    this.isPlay = false;
    this.isOpacity = false;
    return;
  }
  if(this.flag) {
    this.controller.start();
    this.isPlay = true;
    this.isOpacity = true;
  } else {
    let that = this;
    that.isLoading = true;
    // 视频加载未完成，显示加载动作
    let intervalLoading = setInterval(function() {
      if (that.progressVal >= STACK_STYLE.PROGRESS_TOTAL) {
        that.progressVal = 0;
      } else {
        that.progressVal += STACK_STYLE.PROGRESS_STEP;
      }
    }, STACK_STYLE.MILLI_SECONDS)
    // 定时任务判断视频加载是否完成
    let intervalFlag = setInterval(function() {
      if (that.flag) {
        that.controller.start();
        that.isPlay = true;
        that.isOpacity = true;
        that.isLoading = false;
        clearInterval(intervalFlag);
        clearInterval(intervalLoading);
      }
    }, STACK_STYLE.MILLI_SECONDS);
  }
};