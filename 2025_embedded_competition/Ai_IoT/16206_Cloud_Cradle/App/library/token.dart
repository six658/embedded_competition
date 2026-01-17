import 'dart:convert';
import 'package:flutter/services.dart';
import 'signer.dart';
import 'package:http/http.dart' as http;
import 'package:shared_preferences/shared_preferences.dart';
import 'package:encrypt/encrypt.dart' as encrypt;
import 'package:flutter/services.dart' show rootBundle;

Map<String, dynamic>? cacheConfig;
Future<Map<String, dynamic>> loadConfig() async {
  if (cacheConfig == null) {
    final keyStr = "Your encryption key";
    final ivStr ="Your iv";
    final key = encrypt.Key.fromUtf8(keyStr);
    final iv = encrypt.IV.fromUtf8(ivStr);
    final encrypter = encrypt.Encrypter(
      encrypt.AES(key, mode: encrypt.AESMode.cbc),
    );
    final encBytes = await rootBundle.load('assets/config.enc');
    final decrypted = encrypter.decryptBytes(
      encrypt.Encrypted(encBytes.buffer.asUint8List()),
      iv: iv,
    );
    cacheConfig = jsonDecode(utf8.decode(decrypted));
  }
  return cacheConfig!;
}

Future<String?> refreshToken() async {
  final config = await loadConfig();
  final sig = Signer(key: config['key'], secret: config['secret']);

  final req = HttpRequest(
    'POST',
    'https://${config['auth_endpoint']}/v3/auth/tokens',
    headers: {},
    body:
        "{\"auth\":{\"identity\":{\"methods\":[\"password\"],\"password\":{\"user\":{\"domain\":{\"name\":\"${config['admin_name']}\"},\"name\":\"${config['name']}\",\"password\":\"${config['password']}\"}}},\"scope\":{\"domain\":{\"id\":\"${config['instance_id']}\",\"name\":\"${config['admin_name']}\"}}}}",
  );

  sig.sign(req);
  final client = http.Client();
  try {
    final response = await client.post(
      Uri.parse('https://${config['auth_endpoint']}/v3/auth/tokens'),
      headers: req.headers,
      body: req.body,
    );
    return response.headers['x-subject-token'];
  } finally {
    client.close();
  }
}

Future<bool> validateToken(String token) async {
  final config = await loadConfig();
  final sig = Signer(key: config['key'], secret: config['secret']);
  final req = HttpRequest(
    'GET',
    'https://${config['auth_endpoint']}/v3/auth/tokens',
    headers: {'X-Auth-Token': token, 'X-Subject-Token': token},
    body: '',
  );

  sig.sign(req);
  final client = http.Client();
  try {
    final response = await client.get(
      Uri.parse('https://${config['auth_endpoint']}/v3/auth/tokens'),
      headers: req.headers,
    );
    final expiresAt = DateTime.parse(
      jsonDecode(response.body)['token']['expires_at'],
    );
    final currentTime = DateTime.now().toUtc();
    return expiresAt.isBefore(currentTime);
  } catch (e) {
    client.close();
    return true;
  } finally {
    client.close();
  }
}

String? cachedAuthenticationToken;
Future<String> getToken() async {
  if (cachedAuthenticationToken == null) {
    final prefs = await SharedPreferences.getInstance();
    String token = prefs.getString('hwCloudToken') ?? '';
    if (token.isEmpty) {
      cachedAuthenticationToken = await refreshToken() ?? '';
      await prefs.setString('hwCloudToken', cachedAuthenticationToken!);
    } else if (await validateToken(token)) {
      cachedAuthenticationToken = await refreshToken() ?? '';
      await prefs.setString('hwCloudToken', cachedAuthenticationToken!);
    } else {
      cachedAuthenticationToken = token;
    }
  }
  return cachedAuthenticationToken!;
}
