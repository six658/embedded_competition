import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'package:webview_flutter/webview_flutter.dart';
import '../pages/main_page.dart' show DeviceData;
import 'package:tuple/tuple.dart';

class MapImagePage extends StatefulWidget {
  const MapImagePage({super.key});

  @override
  State<MapImagePage> createState() => _MapImagePageState();
}

class _MapImagePageState extends State<MapImagePage> {
  late WebViewController _controller;
  bool _isLoading = true;
  bool _hasError = false;
  String? _lastLoadedLocation;

  @override
  void initState() {
    super.initState();
    _controller = WebViewController()
      ..setJavaScriptMode(JavaScriptMode.unrestricted)
      ..setBackgroundColor(Colors.transparent)
      ..setNavigationDelegate(
        NavigationDelegate(
          onProgress: (int progress) {
            debugPrint('WebView loading progress: $progress%');
          },
          onPageStarted: (String url) {
            setState(() {
              _isLoading = true;
              _hasError = false;
            });
          },
          onPageFinished: (String url) {
            setState(() {
              _isLoading = false;
            });
          },
          onWebResourceError: (WebResourceError error) {
            debugPrint('''
WebView error:
  code: ${error.errorCode}
  description: ${error.description}
  errorType: ${error.errorType}
  isForMainFrame: ${error.isForMainFrame}
''');
            setState(() {
              _isLoading = false;
              _hasError = true;
            });
          },
        ),
      );
  }

  void _loadMap(double latitude, double longitude) {
    final location = '$latitude,$longitude';
    if (_lastLoadedLocation == location) return;

    _lastLoadedLocation = location;
    final url =
        'https://m.amap.com/navi/?dest=$location&destName=Location&hideRouteIcon=1&key=85324716713541645194447277205894';

    setState(() {
      _isLoading = true;
      _hasError = false;
    });

    _controller.loadRequest(Uri.parse(url));
  }

  @override
  Widget build(BuildContext context) {
    return Selector<DeviceData, Tuple2<String, String>>(
      selector: (_, data) => Tuple2(data.latitude, data.longitude),
      builder: (context, latlng, child) {
        WidgetsBinding.instance.addPostFrameCallback((_) {
          _loadMap(double.parse(latlng.item1), double.parse(latlng.item2));
        });

        return Scaffold(
          body: Stack(
            children: [
              WebViewWidget(controller: _controller),
              if (_isLoading)
                const Center(child: CircularProgressIndicator()),
              if (_hasError)
                Center(
                  child: Column(
                    mainAxisAlignment: MainAxisAlignment.center,
                    children: [
                      const Icon(Icons.error_outline, size: 48, color: Colors.red),
                      const SizedBox(height: 16),
                      const Text('Failed to load map'),
                      const SizedBox(height: 16),
                      ElevatedButton(
                        onPressed: () {
                          _loadMap(
                            double.parse(latlng.item1),
                            double.parse(latlng.item2),
                          );
                        },
                        child: const Text('Retry'),
                      ),
                    ],
                  ),
                ),
            ],
          ),
        );
      },
    );
  }
}

