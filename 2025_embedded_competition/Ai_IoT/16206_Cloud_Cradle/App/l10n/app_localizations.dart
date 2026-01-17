import 'dart:async';

import 'package:flutter/foundation.dart';
import 'package:flutter/widgets.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:intl/intl.dart' as intl;

import 'app_localizations_en.dart';
import 'app_localizations_zh.dart';

// ignore_for_file: type=lint

/// Callers can lookup localized strings with an instance of AppLocalizations
/// returned by `AppLocalizations.of(context)`.
///
/// Applications need to include `AppLocalizations.delegate()` in their app's
/// `localizationDelegates` list, and the locales they support in the app's
/// `supportedLocales` list. For example:
///
/// ```dart
/// import 'l10n/app_localizations.dart';
///
/// return MaterialApp(
///   localizationsDelegates: AppLocalizations.localizationsDelegates,
///   supportedLocales: AppLocalizations.supportedLocales,
///   home: MyApplicationHome(),
/// );
/// ```
///
/// ## Update pubspec.yaml
///
/// Please make sure to update your pubspec.yaml to include the following
/// packages:
///
/// ```yaml
/// dependencies:
///   # Internationalization support.
///   flutter_localizations:
///     sdk: flutter
///   intl: any # Use the pinned version from flutter_localizations
///
///   # Rest of dependencies
/// ```
///
/// ## iOS Applications
///
/// iOS applications define key application metadata, including supported
/// locales, in an Info.plist file that is built into the application bundle.
/// To configure the locales supported by your app, you’ll need to edit this
/// file.
///
/// First, open your project’s ios/Runner.xcworkspace Xcode workspace file.
/// Then, in the Project Navigator, open the Info.plist file under the Runner
/// project’s Runner folder.
///
/// Next, select the Information Property List item, select Add Item from the
/// Editor menu, then select Localizations from the pop-up menu.
///
/// Select and expand the newly-created Localizations item then, for each
/// locale your application supports, add a new item and select the locale
/// you wish to add from the pop-up menu in the Value field. This list should
/// be consistent with the languages listed in the AppLocalizations.supportedLocales
/// property.
abstract class AppLocalizations {
  AppLocalizations(String locale) : localeName = intl.Intl.canonicalizedLocale(locale.toString());

  final String localeName;

  static AppLocalizations? of(BuildContext context) {
    return Localizations.of<AppLocalizations>(context, AppLocalizations);
  }

  static const LocalizationsDelegate<AppLocalizations> delegate = _AppLocalizationsDelegate();

  /// A list of this localizations delegate along with the default localizations
  /// delegates.
  ///
  /// Returns a list of localizations delegates containing this delegate along with
  /// GlobalMaterialLocalizations.delegate, GlobalCupertinoLocalizations.delegate,
  /// and GlobalWidgetsLocalizations.delegate.
  ///
  /// Additional delegates can be added by appending to this list in
  /// MaterialApp. This list does not have to be used at all if a custom list
  /// of delegates is preferred or required.
  static const List<LocalizationsDelegate<dynamic>> localizationsDelegates = <LocalizationsDelegate<dynamic>>[
    delegate,
    GlobalMaterialLocalizations.delegate,
    GlobalCupertinoLocalizations.delegate,
    GlobalWidgetsLocalizations.delegate,
  ];

  /// A list of this localizations delegate's supported locales.
  static const List<Locale> supportedLocales = <Locale>[
    Locale('en'),
    Locale('zh')
  ];

  /// No description provided for @appTitle.
  ///
  /// In en, this message translates to:
  /// **'Cloud Cradle'**
  String get appTitle;

  /// No description provided for @settings.
  ///
  /// In en, this message translates to:
  /// **'Settings'**
  String get settings;

  /// No description provided for @about.
  ///
  /// In en, this message translates to:
  /// **'About'**
  String get about;

  /// No description provided for @language.
  ///
  /// In en, this message translates to:
  /// **'Language'**
  String get language;

  /// No description provided for @home.
  ///
  /// In en, this message translates to:
  /// **'Home'**
  String get home;

  /// No description provided for @dashboard.
  ///
  /// In en, this message translates to:
  /// **'Dashboard'**
  String get dashboard;

  /// No description provided for @location.
  ///
  /// In en, this message translates to:
  /// **'Location'**
  String get location;

  /// No description provided for @deviceLog.
  ///
  /// In en, this message translates to:
  /// **'Device Log'**
  String get deviceLog;

  /// No description provided for @darkMode.
  ///
  /// In en, this message translates to:
  /// **'Dark Mode'**
  String get darkMode;

  /// No description provided for @darkModeDescription.
  ///
  /// In en, this message translates to:
  /// **'Enable dark theme for better night viewing'**
  String get darkModeDescription;

  /// No description provided for @demoMode.
  ///
  /// In en, this message translates to:
  /// **'Demo Mode'**
  String get demoMode;

  /// No description provided for @demoModeDescription.
  ///
  /// In en, this message translates to:
  /// **'Enable demo mode for testing purposes'**
  String get demoModeDescription;

  /// No description provided for @demoModeEnabled.
  ///
  /// In en, this message translates to:
  /// **'Demo mode is enabled'**
  String get demoModeEnabled;

  /// No description provided for @system.
  ///
  /// In en, this message translates to:
  /// **'System'**
  String get system;

  /// No description provided for @selectLanguage.
  ///
  /// In en, this message translates to:
  /// **'Select Language'**
  String get selectLanguage;

  /// No description provided for @cancel.
  ///
  /// In en, this message translates to:
  /// **'Cancel'**
  String get cancel;

  /// No description provided for @ok.
  ///
  /// In en, this message translates to:
  /// **'OK'**
  String get ok;

  /// No description provided for @refreshData.
  ///
  /// In en, this message translates to:
  /// **'Refresh Data'**
  String get refreshData;

  /// No description provided for @connected.
  ///
  /// In en, this message translates to:
  /// **'Connected'**
  String get connected;

  /// No description provided for @disconnected.
  ///
  /// In en, this message translates to:
  /// **'Disconnected'**
  String get disconnected;

  /// No description provided for @lastUpdate.
  ///
  /// In en, this message translates to:
  /// **'Last Updated'**
  String get lastUpdate;

  /// No description provided for @deviceLocation.
  ///
  /// In en, this message translates to:
  /// **'Device Location'**
  String get deviceLocation;

  /// No description provided for @latitude.
  ///
  /// In en, this message translates to:
  /// **'Latitude'**
  String get latitude;

  /// No description provided for @longitude.
  ///
  /// In en, this message translates to:
  /// **'Longitude'**
  String get longitude;

  /// No description provided for @temperature.
  ///
  /// In en, this message translates to:
  /// **'Temperature'**
  String get temperature;

  /// No description provided for @humidity.
  ///
  /// In en, this message translates to:
  /// **'Humidity'**
  String get humidity;

  /// No description provided for @pressure.
  ///
  /// In en, this message translates to:
  /// **'Pressure'**
  String get pressure;

  /// No description provided for @co2.
  ///
  /// In en, this message translates to:
  /// **'CO₂'**
  String get co2;

  /// No description provided for @alertDetails.
  ///
  /// In en, this message translates to:
  /// **'Alert Details'**
  String get alertDetails;

  /// No description provided for @importantAlert.
  ///
  /// In en, this message translates to:
  /// **'Infant Left in Vehicle!'**
  String get importantAlert;

  /// No description provided for @criticalAlertMsg.
  ///
  /// In en, this message translates to:
  /// **'Critical alert requiring immediate attention'**
  String get criticalAlertMsg;

  /// No description provided for @details.
  ///
  /// In en, this message translates to:
  /// **'Details'**
  String get details;

  /// No description provided for @alertDetailsMsg.
  ///
  /// In en, this message translates to:
  /// **'Warning: Infant detected in vehicle. Immediate action required.'**
  String get alertDetailsMsg;

  /// No description provided for @dismiss.
  ///
  /// In en, this message translates to:
  /// **'Dismiss'**
  String get dismiss;

  /// No description provided for @acknowledge.
  ///
  /// In en, this message translates to:
  /// **'Acknowledge'**
  String get acknowledge;

  /// No description provided for @alertAcknowledged.
  ///
  /// In en, this message translates to:
  /// **'Alert Acknowledged'**
  String get alertAcknowledged;

  /// No description provided for @team.
  ///
  /// In en, this message translates to:
  /// **'Team'**
  String get team;

  /// No description provided for @version.
  ///
  /// In en, this message translates to:
  /// **'Version'**
  String get version;

  /// No description provided for @insufficientData.
  ///
  /// In en, this message translates to:
  /// **'Insufficient data available'**
  String get insufficientData;

  /// No description provided for @co2History.
  ///
  /// In en, this message translates to:
  /// **'CO₂ History'**
  String get co2History;

  /// No description provided for @messageQueue.
  ///
  /// In en, this message translates to:
  /// **'Message Queue'**
  String get messageQueue;

  /// No description provided for @shortcut.
  ///
  /// In en, this message translates to:
  /// **'Shortcut'**
  String get shortcut;

  /// No description provided for @showlocation.
  ///
  /// In en, this message translates to:
  /// **'Show Location'**
  String get showlocation;

  /// No description provided for @children.
  ///
  /// In en, this message translates to:
  /// **'Children'**
  String get children;

  /// No description provided for @adults.
  ///
  /// In en, this message translates to:
  /// **'Adults'**
  String get adults;

  /// No description provided for @people.
  ///
  /// In en, this message translates to:
  /// **'people'**
  String get people;

  /// No description provided for @noPeopleDetected.
  ///
  /// In en, this message translates to:
  /// **'No people detected'**
  String get noPeopleDetected;

  /// No description provided for @peopleCount.
  ///
  /// In en, this message translates to:
  /// **'People Count'**
  String get peopleCount;

  /// No description provided for @info.
  ///
  /// In en, this message translates to:
  /// **'Information'**
  String get info;

  /// No description provided for @jump.
  ///
  /// In en, this message translates to:
  /// **'Navigate'**
  String get jump;

  /// No description provided for @importantInfo.
  ///
  /// In en, this message translates to:
  /// **'Important Notice'**
  String get importantInfo;

  /// No description provided for @temperatureAlert.
  ///
  /// In en, this message translates to:
  /// **'High Temperature Alert'**
  String get temperatureAlert;

  /// No description provided for @temperatureAlertMsg.
  ///
  /// In en, this message translates to:
  /// **'Warning: Dangerous temperature level detected. Please take immediate action.'**
  String get temperatureAlertMsg;

  /// No description provided for @send.
  ///
  /// In en, this message translates to:
  /// **'Send'**
  String get send;

  /// No description provided for @message.
  ///
  /// In en, this message translates to:
  /// **'Message'**
  String get message;

  /// No description provided for @messageId.
  ///
  /// In en, this message translates to:
  /// **'Message ID'**
  String get messageId;

  /// No description provided for @status.
  ///
  /// In en, this message translates to:
  /// **'Status'**
  String get status;

  /// No description provided for @createdTime.
  ///
  /// In en, this message translates to:
  /// **'Created Time'**
  String get createdTime;

  /// No description provided for @finishedTime.
  ///
  /// In en, this message translates to:
  /// **'Completed Time'**
  String get finishedTime;

  /// No description provided for @errorInfo.
  ///
  /// In en, this message translates to:
  /// **'Error Details'**
  String get errorInfo;

  /// No description provided for @sendMessage.
  ///
  /// In en, this message translates to:
  /// **'Send Message'**
  String get sendMessage;

  /// No description provided for @refresh.
  ///
  /// In en, this message translates to:
  /// **'Refresh'**
  String get refresh;

  /// No description provided for @loading.
  ///
  /// In en, this message translates to:
  /// **'Loading'**
  String get loading;

  /// No description provided for @noMessages.
  ///
  /// In en, this message translates to:
  /// **'No messages available'**
  String get noMessages;

  /// No description provided for @messageQueueStatus.
  ///
  /// In en, this message translates to:
  /// **'Message Queue Status'**
  String get messageQueueStatus;

  /// No description provided for @temperatureHistory.
  ///
  /// In en, this message translates to:
  /// **'Temperature History'**
  String get temperatureHistory;

  /// No description provided for @chartView.
  ///
  /// In en, this message translates to:
  /// **'Chart View'**
  String get chartView;

  /// No description provided for @dataView.
  ///
  /// In en, this message translates to:
  /// **'Data View'**
  String get dataView;

  /// No description provided for @currentValue.
  ///
  /// In en, this message translates to:
  /// **'Current Value'**
  String get currentValue;

  /// No description provided for @averageValue.
  ///
  /// In en, this message translates to:
  /// **'Average'**
  String get averageValue;

  /// No description provided for @maxValue.
  ///
  /// In en, this message translates to:
  /// **'Maximum'**
  String get maxValue;

  /// No description provided for @minValue.
  ///
  /// In en, this message translates to:
  /// **'Minimum'**
  String get minValue;

  /// No description provided for @trend.
  ///
  /// In en, this message translates to:
  /// **'Trend'**
  String get trend;

  /// No description provided for @rising.
  ///
  /// In en, this message translates to:
  /// **'Increasing'**
  String get rising;

  /// No description provided for @falling.
  ///
  /// In en, this message translates to:
  /// **'Decreasing'**
  String get falling;

  /// No description provided for @stable.
  ///
  /// In en, this message translates to:
  /// **'Stable'**
  String get stable;

  /// No description provided for @themeColor.
  ///
  /// In en, this message translates to:
  /// **'Theme Color'**
  String get themeColor;

  /// No description provided for @selectThemeColor.
  ///
  /// In en, this message translates to:
  /// **'Select theme color'**
  String get selectThemeColor;

  /// No description provided for @sensorData.
  ///
  /// In en, this message translates to:
  /// **'Sensor Data'**
  String get sensorData;

  /// No description provided for @locationUnavailable.
  ///
  /// In en, this message translates to:
  /// **'Location unavailable'**
  String get locationUnavailable;

  /// No description provided for @peoplePresence.
  ///
  /// In en, this message translates to:
  /// **'People Presence'**
  String get peoplePresence;

  /// No description provided for @present.
  ///
  /// In en, this message translates to:
  /// **'Present'**
  String get present;

  /// No description provided for @absent.
  ///
  /// In en, this message translates to:
  /// **'Absent'**
  String get absent;

  /// No description provided for @deviceStatus.
  ///
  /// In en, this message translates to:
  /// **'Device Status'**
  String get deviceStatus;

  /// No description provided for @co2Alert.
  ///
  /// In en, this message translates to:
  /// **'High CO₂ Alert'**
  String get co2Alert;

  /// No description provided for @co2AlertMsg.
  ///
  /// In en, this message translates to:
  /// **'Warning: CO₂ concentration exceeds safe levels (value ppm). Please ventilate the area.'**
  String get co2AlertMsg;

  /// No description provided for @co2SafeLevel.
  ///
  /// In en, this message translates to:
  /// **'Safe CO₂ Level'**
  String get co2SafeLevel;

  /// No description provided for @co2WarningLevel.
  ///
  /// In en, this message translates to:
  /// **'Elevated CO₂'**
  String get co2WarningLevel;

  /// No description provided for @co2DangerLevel.
  ///
  /// In en, this message translates to:
  /// **'Dangerous CO₂'**
  String get co2DangerLevel;

  /// No description provided for @co2Unit.
  ///
  /// In en, this message translates to:
  /// **'ppm'**
  String get co2Unit;

  /// No description provided for @co2Threshold.
  ///
  /// In en, this message translates to:
  /// **'Threshold'**
  String get co2Threshold;

  /// No description provided for @co2CurrentValue.
  ///
  /// In en, this message translates to:
  /// **'Current CO₂'**
  String get co2CurrentValue;

  /// No description provided for @co2Status.
  ///
  /// In en, this message translates to:
  /// **'CO₂ Status'**
  String get co2Status;

  /// No description provided for @normal.
  ///
  /// In en, this message translates to:
  /// **'Normal'**
  String get normal;

  /// No description provided for @warning.
  ///
  /// In en, this message translates to:
  /// **'Warning'**
  String get warning;

  /// No description provided for @danger.
  ///
  /// In en, this message translates to:
  /// **'Danger'**
  String get danger;

  /// No description provided for @windowControl.
  ///
  /// In en, this message translates to:
  /// **'Window Control'**
  String get windowControl;

  /// No description provided for @windowStatus.
  ///
  /// In en, this message translates to:
  /// **'Window Status'**
  String get windowStatus;

  /// No description provided for @windowOpen.
  ///
  /// In en, this message translates to:
  /// **'Window Open'**
  String get windowOpen;

  /// No description provided for @windowClosed.
  ///
  /// In en, this message translates to:
  /// **'Window Closed'**
  String get windowClosed;

  /// No description provided for @windowOpenDescription.
  ///
  /// In en, this message translates to:
  /// **'Windows are currently open for ventilation'**
  String get windowOpenDescription;

  /// No description provided for @windowClosedDescription.
  ///
  /// In en, this message translates to:
  /// **'Windows are currently closed to maintain temperature'**
  String get windowClosedDescription;

  /// No description provided for @windowStatusUpdated.
  ///
  /// In en, this message translates to:
  /// **'Window status updated'**
  String get windowStatusUpdated;

  /// No description provided for @operationFailed.
  ///
  /// In en, this message translates to:
  /// **'Operation failed, please try again'**
  String get operationFailed;

  /// No description provided for @deviceOffline.
  ///
  /// In en, this message translates to:
  /// **'Device offline, please check connection'**
  String get deviceOffline;
}

class _AppLocalizationsDelegate extends LocalizationsDelegate<AppLocalizations> {
  const _AppLocalizationsDelegate();

  @override
  Future<AppLocalizations> load(Locale locale) {
    return SynchronousFuture<AppLocalizations>(lookupAppLocalizations(locale));
  }

  @override
  bool isSupported(Locale locale) => <String>['en', 'zh'].contains(locale.languageCode);

  @override
  bool shouldReload(_AppLocalizationsDelegate old) => false;
}

AppLocalizations lookupAppLocalizations(Locale locale) {


  // Lookup logic when only language code is specified.
  switch (locale.languageCode) {
    case 'en': return AppLocalizationsEn();
    case 'zh': return AppLocalizationsZh();
  }

  throw FlutterError(
    'AppLocalizations.delegate failed to load unsupported locale "$locale". This is likely '
    'an issue with the localizations generation tool. Please file an issue '
    'on GitHub with a reproducible sample app and the gen-l10n configuration '
    'that was used.'
  );
}
