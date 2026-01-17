import 'dart:convert';
import 'package:http/http.dart' as http;
import 'token.dart';

Future<String> post({
  required String url,
  Map<String, String>? headers,
  dynamic payload,
}) async {
  try {
    headers = headers ?? {};
    headers['x-auth-token'] = await getToken();
    final response = await http.post(
      Uri.parse(url),
      headers: headers,
      body: jsonEncode(payload),
    );

    if (response.statusCode >= 200 && response.statusCode < 300) {
     // print(response.body);
      return response.body;
    } else {
      throw Exception(
        'Request failed with status: ${response.statusCode}, body: ${response.body}',
      );
    }
  } catch (e) {
    throw Exception('Error during POST request: $e');
  }
}

Future<String> get(String url, Map<String, String>? headers) async {
  try {
    headers = headers ?? {};
    headers['x-auth-token'] = await getToken();
    final response = await http.get(Uri.parse(url), headers: headers);
    if (response.statusCode == 200) {
      return response.body;
    } else {
      return ''; 
    }
  } catch (e) {
    rethrow; 
  }
}

Future<Map<String, dynamic>> showDevice() async {
  final config = await loadConfig();
  return jsonDecode(
    await get(
      'https://${config['endpoint']}/v5/iot/${config['project_id']}/devices/${config['device_id']}',
      null,
    ),
  );
}

Future<Map<String, dynamic>> listDevices() async {
  final config = await loadConfig();
  return jsonDecode(
    await get(
      'https://${config['endpoint']}/v5/iot/${config['project_id']}/devices',
      null,
    ),
  );
}

Future<Map<String, dynamic>> listDeviceMessages() async {
  final config = await loadConfig();
  return jsonDecode(
    await get(
      'https://${config['endpoint']}/v5/iot/${config['project_id']}/devices/${config['device_id']}/messages',
      null,
    ),
  );
}

Future<Map<String, dynamic>> showDeviceShadow() async {
  final config = await loadConfig();
  return jsonDecode(
    await get(
      'https://${config['endpoint']}/v5/iot/${config['project_id']}/devices/${config['device_id']}/shadow',
      null,
    ),
  );
}

Future<Map<String, dynamic>> createMessage(String msg) async {
  final config = await loadConfig();
  return jsonDecode(
    await post(
      url:
          'https://${config['endpoint']}/v5/iot/${config['project_id']}/devices/${config['device_id']}/messages',
      payload: {"message": msg},
      headers: {'Content-Type': 'application/json'},
    ),
  );
}

// void main() async {
//   WidgetsFlutterBinding.ensureInitialized();
//   print(await listDeviceMessages());
// }
