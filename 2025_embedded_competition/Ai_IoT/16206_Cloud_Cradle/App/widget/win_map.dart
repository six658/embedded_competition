import 'package:flutter/foundation.dart' show kDebugMode;
import 'package:flutter/material.dart';
import 'package:webview_windows/webview_windows.dart';
import 'package:provider/provider.dart';
import '../pages/main_page.dart' show DeviceData;
import 'package:tuple/tuple.dart';

class WinMapImagePage extends StatefulWidget {
  const WinMapImagePage({super.key});

  @override
  State<WinMapImagePage> createState() => _WinMapImagePageState();
}

class _WinMapImagePageState extends State<WinMapImagePage> {
  final _controller = WebviewController();
  bool _isInitialized = false;
  String? _lastLoadedLocation;

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addPostFrameCallback((_) {
      _initializeWebView();
    });
  }

  Future<void> _initializeWebView() async {
    try {
      await _controller.initialize();
      if (!mounted) return;
      setState(() {
        _isInitialized = true;
      });
    } catch (e) {
      if (kDebugMode) {
        print('Error initializing WebView: $e');
      }
    }
  }

  Future<void> _loadMap(String latitude, String longitude) async {
    final location = '$latitude,$longitude';
    if (_lastLoadedLocation == location) return;

    _lastLoadedLocation = location;
    await _controller.loadUrl(
      'https://m.amap.com/navi/?dest=$location&destName=Location&hideRouteIcon=1&key=85324716713541645194447277205894',
    );
  }

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Selector<DeviceData, Tuple2<String, String>>(
      selector: (_, data) => Tuple2(data.latitude, data.longitude),
      builder: (context, latlng, child) {
        if (_isInitialized) {
          _loadMap(latlng.item1, latlng.item2);
        }
        return Scaffold(
          body:
              _isInitialized
                  ? Webview(_controller)
                  : const Center(child: CircularProgressIndicator()),
        );
      },
    );
  }
}
