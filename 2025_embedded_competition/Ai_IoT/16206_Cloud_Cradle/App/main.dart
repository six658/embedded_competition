import 'dart:io';
import 'dart:typed_data' show Int64List;

import 'package:device_info_plus/device_info_plus.dart';
import 'package:flutter/foundation.dart' show kIsWeb;
import 'package:flutter/material.dart';
import '../l10n/app_localizations.dart';
import 'package:flutter_local_notifications/flutter_local_notifications.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:animations/animations.dart';
import 'package:permission_handler/permission_handler.dart';
import 'package:provider/provider.dart';
import 'package:shared_preferences/shared_preferences.dart';

import 'pages/about_page.dart' show AboutPageView;
import 'pages/dashboard.dart' show DashboardScreen;
import 'pages/log_page.dart' show LogData, setGlobalLogData;
import 'pages/main_page.dart' show DeviceData, MainPage;
import 'pages/map_page.dart' show MyMapWidget;
import 'pages/settings.dart' show SettingsPage;

final GlobalKey<NavigatorState> navigatorKey = GlobalKey<NavigatorState>();

void main() async {
  final logData = LogData();
  setGlobalLogData(logData);
  WidgetsFlutterBinding.ensureInitialized();
  await requestNotificationPermission();
  initNotifications();
  final prefs = await SharedPreferences.getInstance();
  final darkMode = prefs.getBool('darkMode') ?? false;
  final seedColorValue = prefs.getInt('seedColor');
  final seedColor = seedColorValue != null ? Color(seedColorValue) : null;
  String? langCode = prefs.getString('languageCode');
  Locale? savedLocale = langCode != null ? Locale(langCode) : null;

  runApp(
    MultiProvider(
      providers: [
        ChangeNotifierProvider<DeviceData>(create: (context) => DeviceData()),
        ChangeNotifierProvider<ThemeProvider>(
          create: (context) => ThemeProvider(darkMode, seedColor: seedColor),
        ),
        ChangeNotifierProvider<LocaleProvider>(
          create: (context) => LocaleProvider()..setLocale(savedLocale),
        ),
        ChangeNotifierProvider<LogData>(
          create: (context) {
            return logData;
          },
        ),
      ],
      child: const MyApp(),
    ),
  );
}

class ThemeProvider with ChangeNotifier {
  bool _isDarkMode;
  Color _seedColor;

  ThemeProvider(this._isDarkMode, {Color? seedColor}) 
    : _seedColor = seedColor ?? Colors.deepOrange;

  bool get isDarkMode => _isDarkMode;
  Color get seedColor => _seedColor;

  ThemeMode get themeMode {
    return _isDarkMode ? ThemeMode.dark : ThemeMode.light;
  }

  Future<void> toggleTheme() async {
    final prefs = await SharedPreferences.getInstance();
    _isDarkMode = !_isDarkMode;
    prefs.setBool('darkMode', _isDarkMode);
    notifyListeners();
  }

  Future<void> setSeedColor(Color color) async {
    _seedColor = color;
    final prefs = await SharedPreferences.getInstance();
    prefs.setInt('seedColor', color.value);
    notifyListeners();
  }
}

class LocaleProvider with ChangeNotifier {
  Locale? _locale;

  Locale? get locale => _locale;

  void setLocale(Locale? locale) {
    if (_locale == locale) return;
    _locale = locale;
    notifyListeners();
  }
}

class MyApp extends StatelessWidget {
  const MyApp({super.key});

  @override
  Widget build(BuildContext context) {
    return Consumer2<ThemeProvider, LocaleProvider>(
      builder: (context, themeProvider, localeProvider, child) {
        return MaterialApp(
          navigatorKey: navigatorKey,
          title: 'cloudCradle',
          theme: ThemeData(
            colorScheme: ColorScheme.fromSeed(
              seedColor: themeProvider.seedColor,
              brightness: Brightness.light,
            ),
            useMaterial3: true,
            appBarTheme: const AppBarTheme(
              centerTitle: true,
              scrolledUnderElevation: 2,
            ),
            cardTheme: CardThemeData(
              elevation: 1,
              shape: RoundedRectangleBorder(
                borderRadius: BorderRadius.circular(12),
              ),
              surfaceTintColor: Colors.transparent,
            ),
          ),
          darkTheme: ThemeData(
            colorScheme: ColorScheme.fromSeed(
              seedColor: themeProvider.seedColor,
              brightness: Brightness.dark,
            ),
            useMaterial3: true,
            appBarTheme: const AppBarTheme(
              centerTitle: true,
              scrolledUnderElevation: 2,
            ),
            cardTheme: CardThemeData(
              elevation: 1,
              shape: RoundedRectangleBorder(
                borderRadius: BorderRadius.circular(12),
              ),
              surfaceTintColor: Colors.transparent,
            ),
          ),
          themeMode: themeProvider.themeMode,
          locale: localeProvider.locale,
          localizationsDelegates: const [
            AppLocalizations.delegate,
            GlobalMaterialLocalizations.delegate,
            GlobalWidgetsLocalizations.delegate,
            GlobalCupertinoLocalizations.delegate,
          ],
          supportedLocales: const [Locale('en'), Locale('zh')],
          home: const MyHomePage(),
        );
      },
    );
  }
}

class MyHomePage extends StatefulWidget {
  const MyHomePage({super.key});

  @override
  State<MyHomePage> createState() => _MyHomePageState();
}

class _MyHomePageState extends State<MyHomePage> {
  int _selectedIndex = 0;
  bool _hasCheckedConnection = false;

  @override
  void didChangeDependencies() {
    super.didChangeDependencies();
    final deviceData = Provider.of<DeviceData>(context, listen: false);
    if (!_hasCheckedConnection && !deviceData.onlineStatus) {
      _hasCheckedConnection = true;
      WidgetsBinding.instance.addPostFrameCallback((_) {
        Navigator.push(
          context,
          MaterialPageRoute(
            builder: (context) => OfflinePage(
              localizations: AppLocalizations.of(context)!,
            ),
          ),
        );
      });
    }
  }

  Widget _getPage(int index) {
    switch (index) {
      case 0:
        return const MainPage();
      case 1:
        return DashboardScreen(showBackButton: false); // Modified here
      case 2:
        return const MyMapWidget();
      default:
        throw UnimplementedError('no widget for $index');
    }
  }

  void _onItemTapped(int index) {
    setState(() {
      _selectedIndex = index;
    });
  }

  @override
  Widget build(BuildContext context) {
    final localizations = AppLocalizations.of(context)!;
    final screenWidth = MediaQuery.of(context).size.width;
    final isPortrait =
        MediaQuery.of(context).orientation == Orientation.portrait ||
        screenWidth < 600;

    return Scaffold(
      appBar: AppBar(
        title: Text(localizations.appTitle),
        centerTitle: true,
        actions: [
          PopupMenuButton<String>(
            icon: const Icon(Icons.more_vert),
            onSelected: (String item) {
              if (item == 'settings') {
                Navigator.push(
                  context,
                  MaterialPageRoute(builder: (context) => const SettingsPage()),
                );
              } else if (item == 'about') {
                Navigator.push(
                  context,
                  MaterialPageRoute(
                    builder: (context) => const AboutPageView(),
                  ),
                );
              }
            },
            itemBuilder: (BuildContext context) {
              return [
                PopupMenuItem<String>(
                  value: 'settings',
                  child: Row(
                    children: [
                      const Icon(Icons.settings),
                      const SizedBox(width: 8),
                      Text(localizations.settings),
                    ],
                  ),
                ),
                PopupMenuItem<String>(
                  value: 'about',
                  child: Row(
                    children: [
                      const Icon(Icons.info),
                      const SizedBox(width: 8),
                      Text(localizations.about),
                    ],
                  ),
                ),
              ];
            },
          ),
        ],
      ),
      body:
          isPortrait
              ? PageTransitionSwitcher(
                duration: const Duration(milliseconds: 300),
                transitionBuilder: (
                  Widget child,
                  Animation<double> primaryAnimation,
                  Animation<double> secondaryAnimation,
                ) {
                  return FadeThroughTransition(
                    animation: primaryAnimation,
                    secondaryAnimation: secondaryAnimation,
                    child: child,
                  );
                },
                child: _getPage(_selectedIndex),
              )
              : Row(
                children: [
                  NavigationRail(
                    selectedIndex: _selectedIndex,
                    onDestinationSelected: _onItemTapped,
                    labelType: NavigationRailLabelType.all,
                    destinations: [
                      NavigationRailDestination(
                        icon: Icon(
                          _selectedIndex == 0
                              ? Icons.home
                              : Icons.home_outlined,
                        ),
                        selectedIcon: const Icon(Icons.home),
                        label: Text(localizations.home),
                      ),
                      NavigationRailDestination(
                        icon: Icon(
                          _selectedIndex == 1?Icons.analytics:Icons.analytics_outlined,
                        ),
                        selectedIcon: const Icon(Icons.analytics),
                        label: Text(localizations.dashboard),
                      ),
                      NavigationRailDestination(
                        icon: Icon(
                          _selectedIndex == 2
                              ?  Icons.map
                          : Icons.map_outlined,
                        ),
                        selectedIcon: const Icon(Icons.map),
                        label: Text(localizations.location),
                      ),
                    ],
                  ),
                  const VerticalDivider(thickness: 1, width: 1),
                  Expanded(child: _getPage(_selectedIndex)),
                ],
              ),
      bottomNavigationBar:
          isPortrait
              ? NavigationBar(
                onDestinationSelected: _onItemTapped,
                selectedIndex: _selectedIndex,
                destinations: [
                  NavigationDestination(
                    icon: Icon(
                      _selectedIndex == 0 ? Icons.home_filled : Icons.home_outlined,
                    ),
                    selectedIcon: Icon(Icons.home_filled),
                    label: localizations.home,
                  ),
                  NavigationDestination(
                    icon: Icon(
                      _selectedIndex == 1 ? Icons.analytics : Icons.analytics_outlined,
                    ),
                    selectedIcon: Icon(Icons.analytics),
                    label: localizations.dashboard,
                  ),
                  NavigationDestination(
                    icon: Icon(
                      _selectedIndex == 2
                          ? Icons.map
                          : Icons.map_outlined,
                    ),
                    selectedIcon: Icon(Icons.map),
                    label: localizations.location,
                  ),
                ],
              )
              : const SizedBox.shrink(),
    );}
   
  
}

class OfflinePage extends StatefulWidget {
  const OfflinePage({
    super.key,
    required this.localizations,
  });

  final AppLocalizations localizations;

  @override
  State<OfflinePage> createState() => _OfflinePageState();
}

class _OfflinePageState extends State<OfflinePage> {
  late DeviceData _deviceData;
  bool _isClosing = false;

  @override
  void initState() {
    super.initState();
    _deviceData = Provider.of<DeviceData>(context, listen: false);
    _deviceData.addListener(_handleStatusChange);
  }

  @override
  void dispose() {
    _deviceData.removeListener(_handleStatusChange);
    super.dispose();
  }

  void _handleStatusChange() {
    if (_deviceData.onlineStatus && !_isClosing && mounted) {
      _isClosing = true;
      WidgetsBinding.instance.addPostFrameCallback((_) {
        if (mounted) {
          Navigator.maybePop(context);
        }
      });
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: Text(widget.localizations.appTitle),
        centerTitle: true,
        actions: [
          PopupMenuButton<String>(
            icon: const Icon(Icons.more_vert),
            onSelected: (String item) {
              if (item == 'settings') {
                Navigator.push(
                  context,
                  MaterialPageRoute(builder: (context) => const SettingsPage()),
                );
              } else if (item == 'about') {
                Navigator.push(
                  context,
                  MaterialPageRoute(
                    builder: (context) => const AboutPageView(),
                  ),
                );
              }
            },
            itemBuilder: (BuildContext context) {
              return [
                PopupMenuItem<String>(
                  value: 'settings',
                  child: Row(
                    children: [
                      const Icon(Icons.settings),
                      const SizedBox(width: 8),
                      Text(widget.localizations.settings),
                    ],
                  ),
                ),
                PopupMenuItem<String>(
                  value: 'about',
                  child: Row(
                    children: [
                      const Icon(Icons.info),
                      const SizedBox(width: 8),
                      Text(widget.localizations.about),
                    ],
                  ),
                ),
              ];
            },
          ),
        ],
      ),
      backgroundColor: Theme.of(context).colorScheme.surfaceContainer,
      body: Center(
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            CircleAvatar(
              radius: 40,
              child: Icon(
                Icons.link_off_rounded,
                color: Theme.of(context).colorScheme.primary,
              ),
            ),
            const SizedBox(height: 24),
            Text(
              widget.localizations.deviceOffline,
              style: Theme.of(context).textTheme.headlineSmall?.copyWith(
                    color: Theme.of(context).colorScheme.onSurface,
                  ),
            ),
            const SizedBox(height: 16),
            ElevatedButton.icon(
              onPressed: () {
                _deviceData.updateData();
              },
              icon: const Icon(Icons.refresh),
              label: Text(widget.localizations.refreshData),
            ),
            const SizedBox(height: 16),
            ElevatedButton.icon(
              onPressed: () => Navigator.pop(context),
              icon: const Icon(Icons.close),
              label: Text(widget.localizations.dismiss),
            ),
          ],
        ),
      ),
    );
  }
}

final FlutterLocalNotificationsPlugin flutterLocalNotificationsPlugin =
    FlutterLocalNotificationsPlugin();

void initNotifications() async {
  const AndroidInitializationSettings initializationSettingsAndroid =
      AndroidInitializationSettings('@mipmap/ic_launcher');
  const DarwinInitializationSettings initializationSettingsIOS =
      DarwinInitializationSettings();
  const WindowsInitializationSettings initializationSettingsWindows =
      WindowsInitializationSettings(
        appName: 'cloudCradle',
        appUserModelId: 'com.cloud.Cradle.cloudCradle',
        guid: '202a4070-a652-4625-abe8-c792012a8fa3',
        iconPath: 'ic_launcher',
      );
  const InitializationSettings initializationSettings = InitializationSettings(
    android: initializationSettingsAndroid,
    iOS: initializationSettingsIOS,
    windows: initializationSettingsWindows,
  );
  await flutterLocalNotificationsPlugin.initialize(initializationSettings);
}

Future<void> showNotification(String title, String body) async {
  final AndroidNotificationDetails androidPlatformChannelSpecifics =
      AndroidNotificationDetails(
        'cloudCradle',
        'cloudCradle Notifications',
        importance: Importance.max,
        priority: Priority.high,
        icon: '@mipmap/ic_launcher',
        playSound: true,
        vibrationPattern: Int64List.fromList([0, 1000, 500, 1000]),
      );
  final NotificationDetails platformChannelSpecifics = NotificationDetails(
    android: androidPlatformChannelSpecifics,
  );
  await flutterLocalNotificationsPlugin.show(
    0,
    title,
    body,
    platformChannelSpecifics,
  );
}

Future<void> requestNotificationPermission() async {
  if (kIsWeb) return; // Web端直接返回
  if (Platform.isAndroid) {
    final androidInfo = await DeviceInfoPlugin().androidInfo;
    if (androidInfo.version.sdkInt >= 33) {
      var status = await Permission.notification.status;
      if (!status.isGranted) {
        await Permission.notification.request();
      }
    }
  }
}
