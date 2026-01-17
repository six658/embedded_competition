// ignore: unused_import
import 'package:intl/intl.dart' as intl;
import 'app_localizations.dart';

// ignore_for_file: type=lint

/// The translations for Chinese (`zh`).
class AppLocalizationsZh extends AppLocalizations {
  AppLocalizationsZh([String locale = 'zh']) : super(locale);

  @override
  String get appTitle => '云摇篮';

  @override
  String get settings => '设置';

  @override
  String get about => '关于';

  @override
  String get language => '语言';

  @override
  String get home => '首页';

  @override
  String get dashboard => '仪表盘';

  @override
  String get location => '位置';

  @override
  String get deviceLog => '设备日志';

  @override
  String get darkMode => '深色模式';

  @override
  String get darkModeDescription => '启用深色主题以获得更好的夜间观看体验';

  @override
  String get demoMode => '演示模式';

  @override
  String get demoModeDescription => '启用演示模式用于测试目的';

  @override
  String get demoModeEnabled => '演示模式已启用';

  @override
  String get system => '系统';

  @override
  String get selectLanguage => '选择语言';

  @override
  String get cancel => '取消';

  @override
  String get ok => '确定';

  @override
  String get refreshData => '刷新数据';

  @override
  String get connected => '已连接';

  @override
  String get disconnected => '未连接';

  @override
  String get lastUpdate => '最后更新';

  @override
  String get deviceLocation => '设备位置';

  @override
  String get latitude => '纬度';

  @override
  String get longitude => '经度';

  @override
  String get temperature => '温度';

  @override
  String get humidity => '湿度';

  @override
  String get pressure => '气压';

  @override
  String get co2 => '二氧化碳';

  @override
  String get alertDetails => '警报详情';

  @override
  String get importantAlert => '婴儿滞留警报！';

  @override
  String get criticalAlertMsg => '需要立即处理的严重警报';

  @override
  String get details => '详情';

  @override
  String get alertDetailsMsg => '警告：检测到婴儿滞留在车内，请立即处理！';

  @override
  String get dismiss => '关闭';

  @override
  String get acknowledge => '确认';

  @override
  String get alertAcknowledged => '警报已确认';

  @override
  String get team => '团队';

  @override
  String get version => '版本';

  @override
  String get insufficientData => '数据不足';

  @override
  String get co2History => '二氧化碳历史';

  @override
  String get messageQueue => '消息队列';

  @override
  String get shortcut => '快捷方式';

  @override
  String get showlocation => '显示位置';

  @override
  String get children => '儿童';

  @override
  String get adults => '成人';

  @override
  String get people => '人';

  @override
  String get noPeopleDetected => '未检测到人员';

  @override
  String get peopleCount => '人数统计';

  @override
  String get info => '信息';

  @override
  String get jump => '跳转';

  @override
  String get importantInfo => '重要通知';

  @override
  String get temperatureAlert => '高温警报';

  @override
  String get temperatureAlertMsg => '警告：检测到危险温度水平，请立即处理！';

  @override
  String get send => '发送';

  @override
  String get message => '消息';

  @override
  String get messageId => '消息ID';

  @override
  String get status => '状态';

  @override
  String get createdTime => '创建时间';

  @override
  String get finishedTime => '完成时间';

  @override
  String get errorInfo => '错误详情';

  @override
  String get sendMessage => '发送消息';

  @override
  String get refresh => '刷新';

  @override
  String get loading => '加载中';

  @override
  String get noMessages => '暂无消息';

  @override
  String get messageQueueStatus => '消息队列状态';

  @override
  String get temperatureHistory => '温度历史';

  @override
  String get chartView => '图表视图';

  @override
  String get dataView => '数据视图';

  @override
  String get currentValue => '当前值';

  @override
  String get averageValue => '平均值';

  @override
  String get maxValue => '最大值';

  @override
  String get minValue => '最小值';

  @override
  String get trend => '趋势';

  @override
  String get rising => '上升';

  @override
  String get falling => '下降';

  @override
  String get stable => '稳定';

  @override
  String get themeColor => '主题颜色';

  @override
  String get selectThemeColor => '选择主题颜色';

  @override
  String get sensorData => '传感器数据';

  @override
  String get locationUnavailable => '位置不可用';

  @override
  String get peoplePresence => '人员存在状态';

  @override
  String get present => '存在';

  @override
  String get absent => '不存在';

  @override
  String get deviceStatus => '设备状态';

  @override
  String get co2Alert => '二氧化碳浓度警报';

  @override
  String get co2AlertMsg => '警告：二氧化碳浓度已超过安全水平(value ppm)。请立即通风换气。';

  @override
  String get co2SafeLevel => '安全二氧化碳水平';

  @override
  String get co2WarningLevel => '二氧化碳偏高';

  @override
  String get co2DangerLevel => '危险二氧化碳水平';

  @override
  String get co2Unit => 'ppm';

  @override
  String get co2Threshold => '阈值';

  @override
  String get co2CurrentValue => '当前二氧化碳';

  @override
  String get co2Status => '二氧化碳状态';

  @override
  String get normal => '正常';

  @override
  String get warning => '警告';

  @override
  String get danger => '危险';

  @override
  String get windowControl => '车窗控制';

  @override
  String get windowStatus => '车窗状态';

  @override
  String get windowOpen => '车窗开启';

  @override
  String get windowClosed => '车窗关闭';

  @override
  String get windowOpenDescription => '车窗当前处于开启状态，车内空气流通';

  @override
  String get windowClosedDescription => '车窗当前处于关闭状态，保持车内温度';

  @override
  String get windowStatusUpdated => '车窗状态已更新';

  @override
  String get operationFailed => '操作失败，请重试';

  @override
  String get deviceOffline => '设备离线，请检查连接';
}
