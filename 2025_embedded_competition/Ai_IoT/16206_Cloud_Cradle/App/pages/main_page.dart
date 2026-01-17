import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'dart:async';
import 'package:intl/intl.dart';
import '../l10n/app_localizations.dart';
import '../library/network.dart' show showDevice, showDeviceShadow;
import 'alert.dart' show AlertDetailsPage;
import 'log_page.dart' show add_log;
import '../library/network.dart' show createMessage;
import 'package:shared_preferences/shared_preferences.dart';
import '../main.dart' show navigatorKey;
import '../widget/InfoCard.dart' show InfoCard;
import 'map_page.dart' show MiniMap;
import '../pages/message_queue.dart' show MessageQueueLoader;
import '../pages/log_page.dart' show  LogPage;
import '../pages/dashboard.dart' show DashboardScreen;
import 'WindowControlPage.dart' show WindowControlPage;
DateTime? lastAlertTime;
Future<bool> cmpAlertTime(DateTime? alertTime) async {
  if (alertTime == null) return false;
  bool ret = true;
  final prefs = await SharedPreferences.getInstance();
  if (lastAlertTime == null) {
    try {
      lastAlertTime = DateTime.tryParse(prefs.getString('lastAlertTime')!);
    } catch (e) {
      print(e);
    }
    ret = (lastAlertTime == null) ? true : lastAlertTime!.isBefore(alertTime);
    await prefs.setString('lastAlertTime', alertTime.toString());
    lastAlertTime = alertTime;
    return ret;
  }
  ret = lastAlertTime!.isBefore(alertTime);
  lastAlertTime = alertTime;
  await prefs.setString('lastAlertTime', alertTime.toString());
  return ret;
}

class DeviceData extends ChangeNotifier {
  final List<double> _temperatureHistory = [];
  final List<double> _co2History = []; // Add this line for CO2 history
  List<double> get temperatureHistory => _temperatureHistory;
  List<double> get co2History => _co2History; // Add this getter
  double _temperature = 0.0;
  double _co2 = 0.0;
  double _latitude = 0.0;
  double _longitude = 0.0;
  bool _onlineStatus = false;
  bool _powerStatus = false;
  bool _lastOnlineStatus = false;
  String? _deviceId;
  DateTime? _lastVisitTime;
  int _adultCount = 0;
  int _childCount = 0;
  DateTime? lastBabyAlert;
  bool _windowOpen = false;
  final Map<String, InfoCard> _infoMap = {};
  Timer? _timer;
  final Duration _alertCooldown = Duration(minutes: 5); 
  DeviceData() {
    _timer = Timer.periodic(const Duration(seconds: 5), (timer) {
      updateData();
    });
    updateData();
  }

  @override
  void dispose() {
    _timer?.cancel();
    super.dispose();
  }
  bool debug = false;
  bool get onlineStatus => _onlineStatus|| debug;
  double get temperature => _temperature;
  double get co2 => _co2;
  String get latitude => _latitude.toStringAsFixed(6);
  String get deviceId => _deviceId??'N/A';
  String get longitude => _longitude.toStringAsFixed(6);
  DateTime? get lastVisitTime => _lastVisitTime;
  bool get powerStatus => _powerStatus;
  int get adultCount => _adultCount;
  int get childCount => _childCount;
  bool get windowOpen => _windowOpen;
  bool setwindowOpen(bool value) {
    if (_windowOpen != value) {
      _windowOpen = value;
      notifyListeners();
      return true;
    }
    return false;
  }
  List<InfoCard> get infoList => _infoMap.values.toList();
  Future<void> updatePowerState() async {
    if (_onlineStatus) {
      try {
        final properties =
            (await showDeviceShadow())['shadow'][0]['reported']['properties'];
        if (properties['status'] == 'on') {
          _powerStatus = true;
        } else {
          _powerStatus = false;
        }
      } catch (e) {
        print(e);
      }
    }
  }

  Future<void> updateData() async {
    try {
      final status = await showDevice();
      _onlineStatus = status['status'] != 'OFFLINE';
      //_onlineStatus = status['status'] == 'OFFLINE';
      _lastVisitTime = DateTime.parse(status['connection_status_update_time']);
      _deviceId = status['device_id'];
    } catch (e) {
      _onlineStatus = false;
      _lastVisitTime = null;
      _deviceId = 'N/A';
    }

    if (_onlineStatus != _lastOnlineStatus) {
      if (_onlineStatus) {
        add_log('device online');
      } else {
        add_log('device offline');
      }
      _lastOnlineStatus = _onlineStatus;
    }

    if (_onlineStatus) {
      try {
        final shadow = await showDeviceShadow();
        final properties = shadow['shadow'][0]['reported']['properties'];
        print('Device properties: $properties');
        final DateTime? alertTime = DateTime.tryParse(
          shadow['shadow'][1]['reported']['event_time'],
        );
        String? location = properties['location'];

        if (location != null && location.contains('|')) {
          var parts = location.split('|');
          if (parts.length == 2) {
            final lon = double.tryParse(parts[0]);
            final lat = double.tryParse(parts[1]);
            if (lon != null) _longitude = lon;
            if (lat != null) _latitude = lat;
          }
        }
         if (properties['People'] != null) {
          final people = properties['People'].split('|');
          _adultCount = int.tryParse(people[0]) ?? 0;
          _childCount = int.tryParse(people[1]) ?? 0;
        } else {
          _childCount = 0;
          _adultCount = 0;
        }
        if(_adultCount==0&&_childCount>0){
        if (await cmpAlertTime(alertTime)) {

                
                if (lastBabyAlert == null || 
                    DateTime.now().difference(lastBabyAlert!) > _alertCooldown) {
                      lastBabyAlert=DateTime.now();
          WidgetsBinding.instance.addPostFrameCallback((_) {
            if (navigatorKey.currentContext != null) {
              showModalBottomSheet(
                context: navigatorKey.currentContext!,
                builder: (context) => const AlertDetailsBottomSheet(),
                isScrollControlled: true,
                backgroundColor: Colors.transparent,
                shape: const RoundedRectangleBorder(
                  borderRadius: BorderRadius.vertical(top: Radius.circular(24)),
                ),
              );
              final localizations =
                  AppLocalizations.of(navigatorKey.currentContext!)!;
              final cardKey = localizations.importantAlert;

              if (!_infoMap.containsKey(cardKey)) {
                late InfoCard infoCard;
                infoCard = InfoCard(
                  title: localizations.importantAlert,
                  content: localizations.alertDetailsMsg,
                  icon: Icons.alarm,
                  onClose: () {
                    _infoMap.remove(cardKey);
                    notifyListeners();
                  },
                  onButtonPressed: () {
                     _infoMap.remove(cardKey);
                          notifyListeners();
                    Navigator.push(
                      navigatorKey.currentContext!,
                      MaterialPageRoute(
                        builder: (context) => Scaffold(
                          appBar: AppBar(
                            title: Text(localizations.location),
                          ),
                          body: const MiniMap(),
                        ),
                      ),
                    );
                  },
                  buttonText: localizations.showlocation,
                );
                _infoMap[cardKey] = infoCard;
                notifyListeners();
              }
            }
          });}
        }

          
        }
        
        if (properties['status'] == 'on') {
          _powerStatus = true;
        } else {
          _powerStatus = false;
        }

       
        if (_powerStatus) {
          if (properties['temperature'] != null) {
            final tempStr = properties['temperature'] as String;
            final temperature_copy = double.tryParse(tempStr);
            if (temperature_copy != null) {
              _temperature = temperature_copy / 100.0;
              _temperatureHistory.add(_temperature);

              if (_temperature > 26) {
                WidgetsBinding.instance.addPostFrameCallback((_) async {
                  final prefs = await SharedPreferences.getInstance();
                  final lastAlert = DateTime.tryParse(prefs.getString('lastTempAlert') ?? '');
                  
                  if (lastAlert == null || 
                      DateTime.now().difference(lastAlert) > _alertCooldown) {
                    if (navigatorKey.currentContext != null) {
                      final localizations =
                          AppLocalizations.of(navigatorKey.currentContext!)!;
                      final cardKey = localizations.temperatureAlert;
                      if (!_infoMap.containsKey(cardKey)) {
                        late InfoCard tempAlertCard;
                        tempAlertCard = InfoCard(
                          title: localizations.temperatureAlert,
                          content:
                              localizations.temperatureAlertMsg,
                          icon: Icons.warning_amber_rounded,
                          iconColor: Colors.deepOrange,
                          onClose: () async {
                            _infoMap.remove(cardKey);
                            notifyListeners();
                            final prefs = await SharedPreferences.getInstance();
                            await prefs.setString('lastTempAlert', DateTime.now().toString());
                          },
                          buttonText: localizations.details,
                          onButtonPressed: () {
                            _infoMap.remove(cardKey);
                            notifyListeners();
                              Navigator.push(
                              navigatorKey.currentContext!,
                              MaterialPageRoute(
                                builder: (context) => DashboardScreen(
                                  initialTabIndex: 0, // Temperature tab
                                  showBackButton: true,
                            ),
                          ),
                        );
                          },
                        );
                        _infoMap[cardKey] = tempAlertCard;
                        notifyListeners();
                      }
                    }
                  }
                });
              }
            } else {
              _temperature = 0.0;
            }
          } else {
            _temperature = 0.0;
          }
          if (properties != null && properties['co2'] != null) {
            _co2 = double.tryParse(properties['co2'].toString()) ?? 0.0;
            _co2History.add(_co2);

            if (_co2 > 1000) { // 1000ppm为报警阈值
              WidgetsBinding.instance.addPostFrameCallback((_) async {
                final prefs = await SharedPreferences.getInstance();
                final lastAlert = DateTime.tryParse(prefs.getString('lastCo2Alert') ?? '');
                
                if (lastAlert == null || 
                    DateTime.now().difference(lastAlert) > _alertCooldown) {
                  if (navigatorKey.currentContext != null) {
                    final localizations =
                        AppLocalizations.of(navigatorKey.currentContext!)!;
                    final cardKey = localizations.co2Alert;
                    if (!_infoMap.containsKey(cardKey)) {
                      late InfoCard co2AlertCard;
                      co2AlertCard = InfoCard(
                        title: localizations.co2Alert,
                        content: localizations.co2AlertMsg.replaceFirst('value', _co2.toStringAsFixed(0)),
                        icon: Icons.warning_amber_rounded,
                        iconColor: Colors.red,
                        onClose: () async {
                          _infoMap.remove(cardKey);
                          notifyListeners();
                          final prefs = await SharedPreferences.getInstance();
                          await prefs.setString('lastCo2Alert', DateTime.now().toString());
                        },
                        buttonText: localizations.details,
                        onButtonPressed: () {
                          _infoMap.remove(cardKey);
                          notifyListeners();
                          Navigator.push(
                            navigatorKey.currentContext!,
                            MaterialPageRoute(
                              builder: (context) => DashboardScreen(
                                initialTabIndex: 1, // CO2图表页
                                showBackButton: true,
                            ),
                          ),
                        );
                      },
                    );
                    _infoMap[cardKey] = co2AlertCard;
                    notifyListeners();
                  }
                }
              }});
            }
          } else {
            _co2 = 0.0;
          }
        }
      } catch (e) {
        _temperature = 0.0;
        _co2 = 0.0;
        _adultCount = 0;
        _childCount = 0;
      }
    } else {
      _temperature = 0.0;
      _co2 = 0.0;
      _adultCount = 0;
      _childCount = 0;
    }
    notifyListeners();
  }
}

class AlertDetailsBottomSheet extends StatelessWidget {
  const AlertDetailsBottomSheet({super.key});

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.symmetric(horizontal: 8.0),
      child: ClipRRect(
        borderRadius: const BorderRadius.only(
          topLeft: Radius.circular(24),
          topRight: Radius.circular(24),
        ),
        child: Container(
          width: double.infinity,
          constraints: BoxConstraints(
            maxHeight: MediaQuery.of(context).size.height * 0.9,
          ),
          child: AlertDetailsPage(),
        ),
      ),
    );
  }
}

class MainPage extends StatelessWidget {
  const MainPage({super.key});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    return Scaffold(
      body: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            colors: [
              colorScheme.surfaceContainerHighest.withAlpha(70),
              colorScheme.surface,
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: RefreshIndicator(
          onRefresh: () async {
            await Provider.of<DeviceData>(context, listen: false).updateData();
          },
          child: LayoutBuilder(
            builder: (BuildContext context, BoxConstraints constraints) {
              return MainContent(constraints: constraints);
            },
          ),
        ),
      ),
    );
  }
}

class MainContent extends StatelessWidget {
  const MainContent({super.key, required this.constraints});

  final BoxConstraints constraints;

  @override
  Widget build(BuildContext context) {
    return CustomScrollView(
      slivers: [
        SliverPadding(
          padding: const EdgeInsets.all(16),
          sliver: SliverList(
            delegate: SliverChildListDelegate([
              Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                  if (deviceData.infoList.isNotEmpty) {
                    return Column(children: deviceData.infoList);
                  }
                  return const SizedBox.shrink();
                },
              ),

              Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                  return DeviceStatusCard(
                    deviceData: deviceData,
                    maxWidth: constraints.maxWidth,
                  );
                },
              ),

                   Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                                if (deviceData.onlineStatus) {
                  return WindowControlCard(deviceData: deviceData);
                }
                return const SizedBox.shrink();
                },
              ),
                   const SectionDivider(),
              Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                  return SensorDataList(deviceData: deviceData);
                },
              ),
              const SectionDivider(),
              Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                  return PeopleCountCard(
                    adultCount: deviceData.adultCount,
                    childCount: deviceData.childCount,
                  );
                },
              ),
              Consumer<DeviceData>(
                builder: (context, deviceData, child) {
                  return UpdateButton(deviceData: deviceData);
                },
              ),
         
            ]),
          ),
        ),
      ],
    );
  }
}

class SectionDivider extends StatelessWidget {
  const SectionDivider({super.key});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 12),
      child: Divider(
        thickness: 1.5,
        color: colorScheme.primary.withOpacity(0.08),
        indent: 12,
        endIndent: 12,
      ),
    );
  }
}

class DeviceStatusCard extends StatefulWidget {
  final DeviceData deviceData;
  final double maxWidth;

  const DeviceStatusCard({
    required this.deviceData,
    required this.maxWidth,
    super.key,
  });

  @override
  State<DeviceStatusCard> createState() => _DeviceStatusCardState();
}

class _DeviceStatusCardState extends State<DeviceStatusCard> {
  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final textTheme = Theme.of(context).textTheme;
    
    return GestureDetector(
      onTap: () => _showDeviceDetails(context),
      child: Card(
        elevation: 4,
        // 添加更明显的阴影效果
        shadowColor: Theme.of(context).colorScheme.shadow.withOpacity(0.3),
        // 添加3D效果
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(24),
          side: BorderSide(
            color: colorScheme.outlineVariant.withAlpha((0.2 * 255).toInt()),
            width: 1,
          ),
        ),
        child: Container(
          decoration: BoxDecoration(
            gradient: LinearGradient(
              begin: Alignment.topLeft,
              end: Alignment.bottomRight,
              colors: [
                colorScheme.surfaceContainerHigh,
                colorScheme.surfaceContainerHigh.withOpacity(0.9),
              ],
            ),
            borderRadius: BorderRadius.circular(24),
          ),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Row(
              children: [
                Container(
                  padding: const EdgeInsets.all(10),
                  decoration: BoxDecoration(
                    gradient: LinearGradient(
                      colors: [
                        widget.deviceData.onlineStatus
                            ? Colors.green.withOpacity(0.3)
                            : Colors.grey.withOpacity(0.3),
                        Colors.transparent,
                      ],
                      begin: Alignment.topLeft,
                      end: Alignment.bottomRight,
                    ),
                    shape: BoxShape.circle,
                    boxShadow: [
                      BoxShadow(
                        color: widget.deviceData.onlineStatus
                            ? Colors.green.withOpacity(0.2)
                            : Colors.grey.withOpacity(0.2),
                        blurRadius: 8,
                        spreadRadius: 2,
                      ),
                    ],
                  ),
                  child: Icon(
                    widget.deviceData.onlineStatus
                        ? Icons.cloud_done_rounded
                        : Icons.cloud_off_rounded,
                    color: widget.deviceData.onlineStatus
                        ? Colors.green
                        : Colors.grey,
                    size: 36,
                  ),
                ),
                const SizedBox(width: 16),
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text(
                        AppLocalizations.of(context)!.deviceStatus,
                        style: textTheme.titleLarge?.copyWith(
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      const SizedBox(height: 4),
                      Text(
                        widget.deviceData.onlineStatus
                            ? AppLocalizations.of(context)!.connected
                            : AppLocalizations.of(context)!.disconnected,
                        style: TextStyle(
                          color: widget.deviceData.onlineStatus
                              ? Colors.green
                              : Colors.grey,
                        ),
                      ),
                    ],
                  ),
                ),
                if (widget.deviceData.onlineStatus)
                  IconButton.filledTonal(
                    style: IconButton.styleFrom(
                      backgroundColor: widget.deviceData.powerStatus
                          ? colorScheme.primaryContainer
                          : colorScheme.surfaceContainerHigh,
                      foregroundColor: widget.deviceData.powerStatus
                          ? colorScheme.onPrimaryContainer
                          : colorScheme.onSurfaceVariant,
                    ),
                    isSelected: widget.deviceData.powerStatus,
                    icon: const Icon(Icons.power_settings_new),
                    onPressed: () async {
                      await createMessage(
                        widget.deviceData.powerStatus ? 'off' : 'on',
                      );
                      setState(() {
                        widget.deviceData._powerStatus =
                            !widget.deviceData._powerStatus;
                      });
                      await Future.delayed(const Duration(milliseconds: 1000));
                      await widget.deviceData.updatePowerState();
                    },
                  ),
              ],
            ),
          ),
        ),
      ),
    );
  }

  void _showDeviceDetails(BuildContext context) {
    final localizations = AppLocalizations.of(context)!;
    
    showModalBottomSheet(
      context: context,
      isScrollControlled: true,
      backgroundColor: Colors.transparent,
      builder: (context) => DraggableScrollableSheet(
        initialChildSize: 0.7,
        minChildSize: 0.5,
        maxChildSize: 0.9,
        builder: (context, scrollController) {
          return Container(
            decoration: BoxDecoration(
              color: Theme.of(context).colorScheme.surface,
              borderRadius: const BorderRadius.vertical(
                top: Radius.circular(24),
              ),
            ),
            padding: const EdgeInsets.all(24),
            child: Column(
              children: [
                Container(
                  width: 40,
                  height: 4,
                  decoration: BoxDecoration(
                    color: Theme.of(context).colorScheme.onSurface.withOpacity(0.2),
                    borderRadius: BorderRadius.circular(2),
                  ),
                ),
                const SizedBox(height: 16),
                Expanded(
                  child: SingleChildScrollView(
                    controller: scrollController,
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          'Device Details',
                          style: Theme.of(context).textTheme.headlineSmall?.copyWith(
                            fontWeight: FontWeight.bold,
                          ),
                        ),
                        const SizedBox(height: 16),
                        _buildDetailItem(
                          context,
                          'Device ID',
                          widget.deviceData.deviceId,
                          Icons.device_hub,
                        ),
                        const SizedBox(height: 16),
                        _buildDetailItem(
                          context,
                          'Last Update',
                          widget.deviceData.lastVisitTime != null
                              ? DateFormat('MMM dd, HH:mm')
                                  .format(widget.deviceData.lastVisitTime!.toLocal())
                              : 'N/A',
                          Icons.access_time,
                        ),
                        const SizedBox(height: 24),
                        FilledButton.icon(
                          icon: const Icon(Icons.bug_report),
                          label: Text(localizations.deviceLog),
                          onPressed: () {
                            Navigator.pop(context);
                            Navigator.push(
                              context,
                              MaterialPageRoute(
                                builder: (context) => const LogPage(),
                                fullscreenDialog: true,
                              ),
                            );
                          },
                        ),
                        const SizedBox(height: 12),
                        FilledButton.icon(
                          icon: const Icon(Icons.message),
                          label: Text(localizations.messageQueue),
                          onPressed: () {
                            Navigator.pop(context);
                            Navigator.push(
                              context,
                              MaterialPageRoute(
                                builder: (context) => const MessageQueueLoader(),
                                fullscreenDialog: true,
                              ),
                            );
                          },
                        ),
                      ],
                    ),
                  ),
                ),
              ],
            ),
          );
        },
      ),
    );
  }

  Widget _buildDetailItem(BuildContext context, String label, String value, IconData icon) {
    return Row(
      children: [
        Icon(icon, size: 24, color: Theme.of(context).colorScheme.primary),
        const SizedBox(width: 16),
        Expanded(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                label,
                style: TextStyle(
                  color: Theme.of(context).colorScheme.onSurfaceVariant,
                  fontSize: 14,
                ),
              ),
              const SizedBox(height: 4),
              Text(
                value,
                style: TextStyle(
                  color: Theme.of(context).colorScheme.onSurface,
                  fontSize: 18,
                  fontWeight: FontWeight.bold,
                ),
              ),
            ],
          ),
        ),
      ],
    );
  }
}

class SensorDataList extends StatelessWidget {
  final DeviceData deviceData;

  const SensorDataList({required this.deviceData, super.key});

  @override
  Widget build(BuildContext context) {
    final localizations = AppLocalizations.of(context)!;
    final sensorData = [
      {
        'icon': Icons.thermostat,
        'label': localizations.temperature,
        'value': '${deviceData.temperature.toStringAsFixed(1)}°C',
        'color': Colors.deepOrange,
        'tabIndex': 0,
      },
      {
        'icon': Icons.co2,
        'label': localizations.co2,
        'value': '${deviceData.co2.toStringAsFixed(1)} ppm',
        'color': Colors.green,
        'tabIndex': 1,
      },
    ];

    return ListView.builder(
      shrinkWrap: true,
      physics: const NeverScrollableScrollPhysics(),
      itemCount: sensorData.length,
      itemBuilder: (context, index) {
        final data = sensorData[index];
        return SensorListTile(
          icon: data['icon'] as IconData,
          label: data['label'] as String,
          value: data['value'] as String,
          color: data['color'] as Color,
          onTap: () {
            Navigator.push(
              context,
              MaterialPageRoute(
                builder: (context) => DashboardScreen(
                  initialTabIndex: data['tabIndex'] as int,
                  showBackButton: true, // Keep back button when coming from home
                ),
              ),
            );
          },
        );
      },
    );
  }
}

class SensorListTile extends StatelessWidget {
  final IconData icon;
  final String label;
  final String value;
  final Color color;
  final VoidCallback? onTap;

  const SensorListTile({
    required this.icon,
    required this.label,
    required this.value,
    required this.color,
    this.onTap,
    super.key,
  });

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    
    // Determine status based on value
    final (statusText, statusColor) = _getStatus(label, value);
    return GestureDetector(
      onTap: onTap,
      child: Card(
        elevation: 2, // 增加阴影高度
        shadowColor: Theme.of(context).colorScheme.shadow.withOpacity(0.2),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(16),
          side: BorderSide(
            color: colorScheme.outlineVariant.withAlpha((0.1 * 255).toInt()),
            width: 1,
          ),
        ),
        // 添加3D效果
        child: Container(
          decoration: BoxDecoration(
            gradient: LinearGradient(
              begin: Alignment.topLeft,
              end: Alignment.bottomRight,
              colors: [
                colorScheme.surfaceContainerLow,
                colorScheme.surfaceContainerLow.withOpacity(0.9),
              ],
            ),
            borderRadius: BorderRadius.circular(16),
          ),
          child: Padding(
            padding: const EdgeInsets.symmetric(vertical: 16, horizontal: 16),
            child: Row(
              crossAxisAlignment: CrossAxisAlignment.center,
              children: [
                // Icon container
                Container(
                  padding: const EdgeInsets.all(12),
                  decoration: BoxDecoration(
                    color: color.withAlpha((0.1 * 255).toInt()),
                    shape: BoxShape.circle,
                    boxShadow: [
                      BoxShadow(
                        color: color.withOpacity(0.2),
                        blurRadius: 6,
                        spreadRadius: 1,
                      ),
                    ],
                  ),
                  child: Icon(icon, color: color, size: 24),
                ),
                const SizedBox(width: 16),
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Row(
                        children: [
                          Text(
                            label,
                            style: TextStyle(
                              fontSize: 16,
                              fontWeight: FontWeight.w500,
                              color: colorScheme.onSurfaceVariant,
                            ),
                          ),
                          const SizedBox(width: 8),
                          if (statusText != null)
                            Container(
                              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
                              decoration: BoxDecoration(
                                color: statusColor.withOpacity(0.1),
                                borderRadius: BorderRadius.circular(12),
                                border: Border.all(
                                  color: statusColor.withOpacity(0.3),
                                  width: 1,
                                ),
                              ),
                              child: Text(
                                statusText,
                                style: TextStyle(
                                  fontSize: 12,
                                  fontWeight: FontWeight.bold,
                                  color: statusColor,
                                ),
                              ),
                            ),
                        ],
                      ),
                      const SizedBox(height: 4),
                      Text(
                        value,
                        style: TextStyle(
                          fontSize: 24,
                          fontWeight: FontWeight.bold,
                          color: colorScheme.onSurface,
                        ),
                      ),
                    ],
                  ),
                ),
                Icon(
                  Icons.chevron_right,
                  color: colorScheme.onSurfaceVariant,
                  size: 24,
                ),
              ],
            ),
          ),
        ),
      ),
    );
  }

  (String?, Color) _getStatus(String label, String value) {
    final numValue = double.tryParse(value.replaceAll(RegExp(r'[^0-9.]'), '')) ?? 0;
    final localizations = AppLocalizations.of(navigatorKey.currentContext!)!;
    final deviceData = Provider.of<DeviceData>(navigatorKey.currentContext!, listen: false);
    
    if (!deviceData.onlineStatus) {
      return (localizations.disconnected, Colors.grey);
    }

    if (label.contains(localizations.temperature)) {
      if (numValue > 34) return (localizations.danger, Colors.red);
      if (numValue > 26) return (localizations.warning, Colors.orange);
      return (localizations.normal, Colors.green);
    } else if (label.contains(localizations.co2)) {
      if (numValue > 1500) return (localizations.danger, Colors.red);
      if (numValue > 1000) return (localizations.warning, Colors.orange);
      return (localizations.normal, Colors.green);
    }
    
    return (null, Colors.transparent);
  }
}

class PeopleCountCard extends StatelessWidget {
  final int adultCount;
  final int childCount;

  const PeopleCountCard({
    required this.adultCount,
    required this.childCount,
    super.key,
  });

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final localizations = AppLocalizations.of(context)!;
    final hasAdults = adultCount > 0;
    final hasChildren = childCount > 0;

    return Card(
      elevation: 6, // 增加阴影高度
      shadowColor: colorScheme.primary.withOpacity(0.15),
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(24),
      ),
      // 添加3D效果
      child: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
            colors: [
              colorScheme.surfaceContainerLow,
              colorScheme.surfaceContainerLow.withOpacity(0.9),
            ],
          ),
          borderRadius: BorderRadius.circular(24),
        ),
        child: Padding(
          padding: const EdgeInsets.all(24),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(
                localizations.peoplePresence,
                style: Theme.of(context).textTheme.titleLarge?.copyWith(
                  fontWeight: FontWeight.bold,
                  color: colorScheme.onSurface,
                ),
              ),
              const SizedBox(height: 18),
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceAround,
                children: [
                  PeoplePresenceItem(
                    icon: Icons.person,
                    present: hasAdults,
                    label: localizations.adults,
                    activeColor: Colors.blue,
                    inactiveColor: Colors.grey,
                  ),
                  PeoplePresenceItem(
                    icon: Icons.child_care,
                    present: hasChildren,
                    label: localizations.children,
                    activeColor: Colors.orange,
                    inactiveColor: Colors.grey,
                  ),
                ],
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class PeoplePresenceItem extends StatelessWidget {
  final IconData icon;
  final bool present;
  final String label;
  final Color activeColor;
  final Color inactiveColor;
  
  const PeoplePresenceItem({
    required this.icon,
    required this.present,
    required this.label,
    required this.activeColor,
    required this.inactiveColor,
    super.key,
  });

  @override
  Widget build(BuildContext context) {
    final color = present ? activeColor : inactiveColor;
     final localizations =AppLocalizations.of(navigatorKey.currentContext!)!;
    final statusText = present ? localizations.present : localizations.absent;
    
    return Column(
      children: [
        // 增强立体效果
        Material(
          elevation: 6,
          shape: const CircleBorder(),
          child: Container(
            decoration: BoxDecoration(
              color: color.withAlpha((0.13 * 255).toInt()),
              shape: BoxShape.circle,
              boxShadow: [
                BoxShadow(
                  color: color.withAlpha((0.10 * 255).toInt()),
                  blurRadius: 8,
                  offset: const Offset(0, 2),
                ),
              ],
            ),
            padding: const EdgeInsets.all(10),
            child: Icon(icon, size: 40, color: color),
          ),
        ),
        const SizedBox(height: 8),
        Column(
          children: [
            Text(
              label,
              style: TextStyle(
                fontSize: 16,
                color: Theme.of(context).colorScheme.onSurfaceVariant,
              ),
            ),
            const SizedBox(height: 4),
            Container(
              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
              decoration: BoxDecoration(
                color: color.withAlpha(0x10),
                borderRadius: BorderRadius.circular(12),
                border: Border.all(
                  color: color.withAlpha(0x30),
                  width: 1,
                ),
              ),
              child: Text(
                statusText,
                style: TextStyle(
                  fontSize: 14,
                  fontWeight: FontWeight.bold,
                  color: color,
                ),
              ),
            ),
          ],
        ),
      ],
    );
  }
}

class UpdateButton extends StatelessWidget {
  final DeviceData deviceData;

  const UpdateButton({required this.deviceData, super.key});

  @override
  Widget build(BuildContext context) {
    return FilledButton.icon(
      icon: const Icon(Icons.refresh),
      label: Text(AppLocalizations.of(context)!.refreshData),
      style: FilledButton.styleFrom(
        padding: const EdgeInsets.symmetric(vertical: 16),
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(12)),
      ),
      onPressed: () {
        deviceData.updateData();
      },
    );
  }
}

class WindowControlCard extends StatelessWidget {
  final DeviceData deviceData;

  const WindowControlCard({required this.deviceData, super.key});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final localizations = AppLocalizations.of(context)!;
    
    return GestureDetector(
      onTap: () {
        Navigator.push(
          context,
          MaterialPageRoute(
            builder: (context) => WindowControlPage(deviceData: deviceData),
          ),
        );
      },
      child: Card(
        elevation: 4,
        shadowColor: Theme.of(context).colorScheme.shadow.withOpacity(0.3),
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(24),
          side: BorderSide(
            color: colorScheme.outlineVariant.withAlpha((0.2 * 255).toInt()),
            width: 1,
          ),
        ),
        child: Container(
          decoration: BoxDecoration(
            gradient: LinearGradient(
              begin: Alignment.topLeft,
              end: Alignment.bottomRight,
              colors: [
                colorScheme.surfaceContainerHigh,
                colorScheme.surfaceContainerHigh.withOpacity(0.9),
              ],
            ),
            borderRadius: BorderRadius.circular(24),
          ),
          child: Padding(
            padding: const EdgeInsets.all(16),
            child: Row(
              children: [
                Container(
                  padding: const EdgeInsets.all(10),
                  decoration: BoxDecoration(
                    gradient: LinearGradient(
                      colors: [
                        (deviceData.windowOpen ? Colors.blue : Colors.grey).withOpacity(0.3),
                        Colors.transparent,
                      ],
                      begin: Alignment.topLeft,
                      end: Alignment.bottomRight,
                    ),
                    shape: BoxShape.circle,
                    boxShadow: [
                      BoxShadow(
                        color: (deviceData.windowOpen ? Colors.blue : Colors.grey).withOpacity(0.2),
                        blurRadius: 8,
                        spreadRadius: 2,
                      ),
                    ],
                  ),
                  child: Icon(
                    deviceData.windowOpen ? Icons.window_outlined : Icons.window,
                    color: deviceData.windowOpen ? Colors.blue : Colors.grey,
                    size: 36,
                  ),
                ),
                const SizedBox(width: 16),
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: [
                      Text(
                        localizations.windowControl,
                        style: Theme.of(context).textTheme.titleLarge?.copyWith(
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      const SizedBox(height: 4),
                      Text(
                        deviceData.windowOpen 
                            ? localizations.windowOpen 
                            : localizations.windowClosed,
                        style: TextStyle(
                          color: deviceData.windowOpen 
                              ? Colors.blue 
                              : Colors.grey,
                        ),
                      ),
                    ],
                  ),
                ),
                Icon(
                  Icons.chevron_right,
                  color: colorScheme.onSurfaceVariant,
                ),
              ],
            ),
          ),
        ),
      ),
    );
  }
}
