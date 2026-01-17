import 'package:flutter/material.dart';
import 'package:flutter/foundation.dart';
import '../widget/win_map.dart' show WinMapImagePage;
import '../widget/droid_map.dart' show MapImagePage;
import '../l10n/app_localizations.dart';
import 'package:provider/provider.dart';
import 'main_page.dart' show DeviceData;
import 'settings.dart' show getCachedSwitchValues;
class MyMapWidget extends StatelessWidget {
  const MyMapWidget({super.key});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final isLandscape =
        MediaQuery.of(context).orientation == Orientation.landscape;

    return Scaffold(
      // 增加渐变背景提升层次感
      body: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            colors: [
              colorScheme.surfaceContainerHighest.withOpacity(0.7),
              colorScheme.surface,
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
        ),
        child: Center(
          child: SingleChildScrollView(
            padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 32),
            child:
                isLandscape
                    ? Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      crossAxisAlignment: CrossAxisAlignment.center,
                      children: [
                        Expanded(
                          flex: 11,
                          child: Container(
                            margin: const EdgeInsets.only(right: 24),
                            decoration: BoxDecoration(
                              color: colorScheme.surface,
                              borderRadius: BorderRadius.circular(28),
                              boxShadow: [
                                BoxShadow(
                                  color: colorScheme.shadow.withOpacity(0.18),
                                  blurRadius: 28,
                                  offset: const Offset(0, 12),
                                ),
                                BoxShadow(
                                  color: colorScheme.primary.withOpacity(0.04),
                                  blurRadius: 4,
                                  offset: const Offset(0, 2),
                                ),
                              ],
                              border: Border.all(
                                color: colorScheme.primary.withOpacity(0.08),
                                width: 1.2,
                              ),
                            ),
                            clipBehavior: Clip.antiAlias,
                            child: AspectRatio(
                              aspectRatio: 1,
                              child: miniMapRatio(),
                            ),
                          ),
                        ),
                        // 分割线
                        Container(
                          width: 1.5,
                          height: 220,
                          margin: const EdgeInsets.symmetric(horizontal: 8),
                          decoration: BoxDecoration(
                            gradient: LinearGradient(
                              colors: [
                                colorScheme.primary.withAlpha((0.10 * 255).toInt()),
                                colorScheme.primary.withAlpha((0.02 * 255).toInt()),
                              ],
                              begin: Alignment.topCenter,
                              end: Alignment.bottomCenter,
                            ),
                          ),
                        ),
                        // Latitude & Longitude display
                        Expanded(
                          flex: 5,
                          child: Container(
                            padding: const EdgeInsets.symmetric(
                              vertical: 24,
                              horizontal: 36,
                            ),
                            decoration: BoxDecoration(
                              color: colorScheme.surfaceContainerHighest,
                              borderRadius: BorderRadius.circular(24),
                              boxShadow: [
                                BoxShadow(
                                  color: colorScheme.shadow.withOpacity(0.14),
                                  blurRadius: 18,
                                  offset: const Offset(0, 6),
                                ),
                              ],
                              border: Border.all(
                                color: colorScheme.primary.withOpacity(0.06),
                                width: 1,
                              ),
                            ),
                            child: _LatLngDisplay(),
                          ),
                        ),
                      ],
                    )
                    : Column(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        // Map with rounded corners and shadow
                        miniMapRatioRound(colorScheme: colorScheme),
                        const SizedBox(height: 20),
                        // 分割线
                        Container(
                          height: 1.5,
                          width: 120,
                          margin: const EdgeInsets.symmetric(vertical: 8),
                          decoration: BoxDecoration(
                            gradient: LinearGradient(
                              colors: [
                                colorScheme.primary.withAlpha((0.10 * 255).toInt()),
                                colorScheme.primary.withAlpha((0.02 * 255).toInt()),
                              ],
                              begin: Alignment.centerLeft,
                              end: Alignment.centerRight,
                            ),
                          ),
                        ),
                        // Latitude & Longitude display
                        Container(
                          padding: const EdgeInsets.symmetric(
                            vertical: 24,
                            horizontal: 36,
                          ),
                          decoration: BoxDecoration(
                            color: colorScheme.surfaceContainerHighest,
                            borderRadius: BorderRadius.circular(24),
                            boxShadow: [
                              BoxShadow(
                                color: colorScheme.shadow.withOpacity(0.14),
                                blurRadius: 18,
                                offset: const Offset(0, 6),
                              ),
                            ],
                            border: Border.all(
                              color: colorScheme.primary.withOpacity(0.06),
                              width: 1,
                            ),
                          ),
                          child: _LatLngDisplay(),
                        ),
                      ],
                    ),
          ),
        ),
      ),
    );
  }
}

class miniMapRatioRound extends StatelessWidget {
  const miniMapRatioRound({super.key, required this.colorScheme});

  final ColorScheme colorScheme;

  @override
  Widget build(BuildContext context) {
    return Container(
      margin: const EdgeInsets.only(bottom: 8),
      decoration: BoxDecoration(
        color: colorScheme.surface,
        borderRadius: BorderRadius.circular(28),
        boxShadow: [
          BoxShadow(
            color: colorScheme.shadow.withOpacity(0.18),
            blurRadius: 28,
            offset: const Offset(0, 12),
          ),
          BoxShadow(
            color: colorScheme.primary.withOpacity(0.04),
            blurRadius: 4,
            offset: const Offset(0, 2),
          ),
        ],
        border: Border.all(
          color: colorScheme.primary.withOpacity(0.08),
          width: 1.2,
        ),
      ),
      clipBehavior: Clip.antiAlias,
      child: miniMapRatio(),
    );
  }
}

class _LatLngDisplay extends StatelessWidget {
  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final data = Provider.of<DeviceData>(context, listen: false);
    
    return FutureBuilder<bool>(
      future: getCachedSwitchValues('demoMode'),
      builder: (context, snapshot) {
        final isLocationAvailable = snapshot.hasData && 
            data.latitude != "0.000000" && 
            data.longitude != "0.000000" &&
            snapshot.data == false;

        if (!isLocationAvailable) {
          return Icon(
            Icons.location_off_rounded,
            size: 40,
            color: colorScheme.error,
          );
        }

        return Row(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Container(
              decoration: BoxDecoration(
                color: colorScheme.primary.withAlpha((0.10 * 255).toInt()),
                shape: BoxShape.circle,
                boxShadow: [
                  BoxShadow(
                    color: colorScheme.primary.withAlpha((0.12 * 255).toInt()),
                    blurRadius: 8,
                    offset: const Offset(0, 2),
                  ),
                ],
              ),
              padding: const EdgeInsets.all(8),
              child: Icon(
                Icons.location_on_rounded,
                color: colorScheme.primary,
                size: 32,
              ),
            ),
            const SizedBox(width: 18),
            Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  AppLocalizations.of(context)!.latitude,
                  style: TextStyle(
                    fontSize: 13,
                    color: colorScheme.primary,
                    fontWeight: FontWeight.w600,
                    letterSpacing: 0.5,
                  ),
                ),
                Container(
                  margin: const EdgeInsets.only(top: 2, bottom: 10),
                  padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
                  decoration: BoxDecoration(
                    color: colorScheme.primary.withAlpha((0.06 * 255).toInt()),
                    borderRadius: BorderRadius.circular(8),
                  ),
                  child: Text(
                    data.latitude,
                    style: TextStyle(
                      fontSize: 18,
                      color: colorScheme.onSurface,
                      fontWeight: FontWeight.bold,
                      letterSpacing: 0.2,
                    ),
                  ),
                ),
                Text(
                  AppLocalizations.of(context)!.longitude,
                  style: TextStyle(
                    fontSize: 13,
                    color: colorScheme.primary,
                    fontWeight: FontWeight.w600,
                    letterSpacing: 0.5,
                  ),
                ),
                Container(
                  margin: const EdgeInsets.only(top: 2),
                  padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
                  decoration: BoxDecoration(
                    color: colorScheme.primary.withAlpha((0.06 * 255).toInt()),
                    borderRadius: BorderRadius.circular(8),
                  ),
                  child: Text(
                    data.longitude,
                    style: TextStyle(
                      fontSize: 18,
                      color: colorScheme.onSurface,
                      fontWeight: FontWeight.bold,
                      letterSpacing: 0.2,
                    ),
                  ),
                ),
              ],
            ),
          ],
        );
      },
    );
  }
}

class miniMapRatio extends StatelessWidget {
  const miniMapRatio({super.key});

  @override
  Widget build(BuildContext context) {
    return AspectRatio(aspectRatio: 1, child: MiniMap());
  }
}

Widget? mapWidget;

class MiniMap extends StatelessWidget {
  const MiniMap({super.key});

  @override
  Widget build(BuildContext context) {
    final deviceData = Provider.of<DeviceData>(context);
    final currentLocation = '${deviceData.latitude},${deviceData.longitude}';
    
    // 检查位置是否可用
    final isLocationAvailable = deviceData.latitude != "0.000000" && deviceData.longitude != "0.000000";
    
    return FutureBuilder<bool>(
      future: getCachedSwitchValues('demoMode'),
      builder: (context, snapshot) {
        if (snapshot.hasData && snapshot.data == true) {
          return Center(
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Icon(
                  Icons.warning_amber_rounded,
                  size: 48,
                  color: Theme.of(context).colorScheme.primary,
                ),
                const SizedBox(height: 16),
                Text(
                  AppLocalizations.of(context)!.demoModeEnabled,
                  style: TextStyle(
                    color: Theme.of(context).colorScheme.primary,
                    fontSize: 18,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ],
            ),
          );
        }
        
        if (!isLocationAvailable) {
          return Center(
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Icon(
                  Icons.location_off_rounded,
                  size: 48,
                  color: Theme.of(context).colorScheme.error,
                ),
                const SizedBox(height: 16),
                Text(
                  AppLocalizations.of(context)!.locationUnavailable,
                  style: TextStyle(
                    color: Theme.of(context).colorScheme.error,
                    fontSize: 18,
                    fontWeight: FontWeight.bold,
                  ),
                ),
              ],
            ),
          );
        }
        
        return LayoutBuilder(
          builder: (BuildContext context, BoxConstraints constraints) {
            return _MapCache(
              location: currentLocation,
              builder: (context) {
                if (defaultTargetPlatform == TargetPlatform.windows) {
                  return const WinMapImagePage();
                } else if (defaultTargetPlatform == TargetPlatform.android) {
                  return const MapImagePage();
                } else {
                  return const Center(child: Text('Unsupported platform'));
                }
              },
            );
          },
        );
      },
    );
  }
}

class _MapCache extends StatefulWidget {
  final String location;
  final WidgetBuilder builder;

  const _MapCache({
    required this.location,
    required this.builder,
  });

  @override
  State<_MapCache> createState() => _MapCacheState();
}

class _MapCacheState extends State<_MapCache> {
  final Map<String, Widget> _cache = {};
  String? _currentKey;

  @override
  Widget build(BuildContext context) {
    final newKey = widget.location;
    
    if (_currentKey != newKey) {
      _currentKey = newKey;
      if (!_cache.containsKey(newKey)) {
        _cache[newKey] = KeyedSubtree(
          key: ValueKey(newKey),
          child: widget.builder(context),
        );
      }
    }

    return _cache[newKey]!;
  }
}
