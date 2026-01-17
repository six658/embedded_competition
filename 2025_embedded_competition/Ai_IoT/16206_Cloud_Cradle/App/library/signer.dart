import 'dart:convert';
import 'package:crypto/crypto.dart';
import 'package:intl/intl.dart';

const dateFormatPattern = "yyyyMMddTHHmmss'Z'";
const alg = "SDK-HMAC-SHA256";
const hxDate = "x-sdk-date";
const hHost = "host";
const hAuthorization = "Authorization";
const hContentSha256 = "x-sdk-content-sha256";

String urlEncode(String str) => Uri.encodeComponent(str).replaceAll('%7E', '~');
String urlDecode(String str) => Uri.decodeComponent(str);

String hexEncodeSHA256Hash(List<int> d) => sha256.convert(d).toString();

class HttpRequest {
  final String method;
  final String scheme;
  final String host;
  final String uri;
  final Map<String, List<String>> query;
  final Map<String, String> headers;
  final List<int> body;

  HttpRequest(
    String method,
    String url, {
    Map<String, String>? headers,
    String body = "",
  }) : method = method.toUpperCase(),
       scheme = Uri.parse(url).scheme,
       host = Uri.parse(url).host,
       uri = _normalizePath(Uri.parse(url).path),
       query = _parseQueryParameters(Uri.parse(url)),
       headers = headers ?? {},
       body = utf8.encode(body);

  static String _normalizePath(String path) =>
      path.isEmpty
          ? '/'
          : path.endsWith('/')
          ? path
          : '$path/';

  static Map<String, List<String>> _parseQueryParameters(Uri uri) {
    final params = <String, List<String>>{};
    final rawQuery = uri.query;
    if (rawQuery.isEmpty) return params;
    for (var pair in rawQuery.split('&')) {
      var idx = pair.indexOf('=');
      var key = idx == -1 ? pair : pair.substring(0, idx);
      var value = idx == -1 ? '' : pair.substring(idx + 1);
      params.putIfAbsent(key, () => []).add(value);
    }
    return params;
  }

  String buildUrl() {
    return Uri(
      scheme: scheme,
      host: host,
      path: uri,
      queryParameters: queryParameters,
    ).toString();
  }

  Map<String, String> get queryParameters =>
      query.map((k, v) => MapEntry(k, v.last));
}

String canonicalURI(HttpRequest req) => req.uri;

String canonicalQueryString(HttpRequest req) {
  final params =
      req.query.entries
          .map((entry) {
            final sortedValues = entry.value.toList()..sort();
            return sortedValues.map(
              (v) => '${urlEncode(entry.key)}=${urlEncode(v)}',
            );
          })
          .expand((e) => e)
          .toList()
        ..sort();
  return params.join('&');
}

String canonicalHeaders(HttpRequest req, List<String> signedHeaders) =>
    '${signedHeaders.map((h) => '$h:${req.headers[h]?.trim() ?? ''}').join('\n')}\n';

List<String> signedHeaders(HttpRequest req) =>
    req.headers.keys.map((k) => k.toLowerCase()).toList()..sort();

String canonicalRequest(HttpRequest req, List<String> signedHeaders) => [
  req.method,
  canonicalURI(req),
  canonicalQueryString(req),
  canonicalHeaders(req, signedHeaders),
  signedHeaders.join(';'),
  req.headers[hContentSha256] ?? hexEncodeSHA256Hash(req.body),
].join('\n');

String stringToSign(String canonicalRequest, DateTime time) {
  final formattedTime = DateFormat(dateFormatPattern).format(time.toUtc());
  return [
    alg,
    formattedTime,
    hexEncodeSHA256Hash(utf8.encode(canonicalRequest)),
  ].join('\n');
}

String signStringToSign(String stringToSign, String secretKey) {
  final hmac = Hmac(sha256, utf8.encode(secretKey));
  return hmac.convert(utf8.encode(stringToSign)).toString();
}

String authHeaderValue(
  String signature,
  String appKey,
  List<String> signedHeaders,
) =>
    '$alg Access=$appKey, SignedHeaders=${signedHeaders.join(';')}, Signature=$signature';

class Signer {
  final String key;
  final String secret;

  Signer({required this.key, required this.secret});

  void sign(HttpRequest req) {
    final time =
        req.headers[hxDate]?.let(
          (s) => DateFormat(dateFormatPattern).parse(s),
        ) ??
        DateTime.now().toUtc();

    req.headers
      ..putIfAbsent(hxDate, () => DateFormat(dateFormatPattern).format(time))
      ..putIfAbsent(hHost, () => req.host);

    final headerList = signedHeaders(req); 
    final canonicalReq = canonicalRequest(req, headerList); 
    final signature = signStringToSign(
      stringToSign(canonicalReq, time),
      secret,
    );
    req.headers[hAuthorization] = authHeaderValue(signature, key, headerList);
  }
}

extension _LetExtension<T> on T {
  R let<R>(R Function(T) block) => block(this);
}
