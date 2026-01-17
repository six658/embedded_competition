import 'package:flutter/material.dart';
import 'package:intl/intl.dart';
import 'package:provider/provider.dart';
import '../l10n/app_localizations.dart';
class LogEntry {
  final String message;
  final DateTime timestamp;

  LogEntry({required this.message, required this.timestamp});
}

class LogPage extends StatelessWidget {
  const LogPage({super.key});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    return Scaffold(
      appBar: AppBar(
        title: Text(AppLocalizations.of(context)!.deviceLog),
        centerTitle: true,
        backgroundColor: colorScheme.surface,
        elevation: 0,
      ),
      body: Consumer<LogData>(
        builder: (context, logData, child) {
          if (logData.appLog.isEmpty) {
            return Center(
              child: Text(
                AppLocalizations.of(context)!.noMessages,
                style: TextStyle(
                  color: colorScheme.onSurfaceVariant,
                  fontSize: 18,
                ),
              ),
            );
          }
          return ListView.separated(
            padding: const EdgeInsets.symmetric(vertical: 16, horizontal: 12),
            itemCount: logData.appLog.length,
            separatorBuilder: (context, index) => const SizedBox(height: 12),
            itemBuilder: (context, index) {
              final logEntry =
                  logData.appLog[logData.appLog.length - 1 - index];
              return Card(
                elevation: 1,
                color: colorScheme.surfaceContainerHighest,
                shape: RoundedRectangleBorder(
                  borderRadius: BorderRadius.circular(16),
                ),
                child: ListTile(
                  leading: Icon(Icons.event_note, color: colorScheme.primary),
                  title: Text(
                    logEntry.message,
                    style: TextStyle(
                      fontWeight: FontWeight.w600,
                      color: colorScheme.onSurface,
                    ),
                  ),
                  subtitle: Text(
                    DateFormat(
                      'yyyy-MM-dd HH:mm:ss',
                    ).format(logEntry.timestamp),
                    style: TextStyle(color: colorScheme.onSurfaceVariant),
                  ),
                  contentPadding: const EdgeInsets.symmetric(
                    vertical: 12,
                    horizontal: 20,
                  ),
                ),
              );
            },
          );
        },
      ),
    );
  }
}

class LogData extends ChangeNotifier {
  List<LogEntry> appLog = [
    LogEntry(message: "Application started", timestamp: DateTime.now()),
  ];

  void addLog(String event, DateTime? timestamp) {
    appLog.add(
      LogEntry(message: event, timestamp: timestamp ?? DateTime.now()),
    );
    notifyListeners();
  }
}

LogData? globalLogData;

void setGlobalLogData(LogData logData) {
  globalLogData = logData;
}

void add_log(String event, [DateTime? timestamp]) {
  globalLogData?.addLog(event, timestamp ?? DateTime.now());
}
