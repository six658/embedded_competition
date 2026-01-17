import 'package:flutter/material.dart';
import 'package:intl/intl.dart';
import '../l10n/app_localizations.dart';
import '../library/network.dart' show listDeviceMessages, createMessage;

Future<List<Message>> buildDeviceMessages() async {
  final Map<String, dynamic> data = await listDeviceMessages(); // 你的原始请求
  final List<dynamic> messagesJson = data['messages'] ?? [];
  return messagesJson
      .map(
        (msg) => Message(
          messageId: msg['message_id'] ?? '',
          name: msg['name'],
          message: msg['message']?.toString() ?? '',
          encoding: msg['encoding'] ?? '',
          payloadFormat: msg['payload_format'] ?? '',
          topic: msg['topic'],
          properties: msg['properties'],
          status: msg['status'] ?? '',
          errorInfo: msg['error_info'],
          createdTime: msg['created_time'] ?? '',
          finishedTime: msg['finished_time'],
        ),
      )
      .toList();
}

class MessageQueueLoader extends StatefulWidget {
  const MessageQueueLoader({super.key});

  @override
  State<MessageQueueLoader> createState() => _MessageQueueLoaderState();
}

class _MessageQueueLoaderState extends State<MessageQueueLoader> {
  late Future<List<Message>> _futureMessages;

  @override
  void initState() {
    super.initState();
    _futureMessages = buildDeviceMessages();
  }

  void refreshMessages() {
    setState(() {
      _futureMessages = buildDeviceMessages();
    });
  }

  @override
  Widget build(BuildContext context) {
    return FutureBuilder<List<Message>>(
      future: _futureMessages,
      builder: (context, snapshot) {
        if (snapshot.connectionState == ConnectionState.waiting) {
          return const Scaffold(
            body: Center(child: CircularProgressIndicator()),
          );
        } else if (snapshot.hasError) {
          return Scaffold(
            body: Center(child: Text('Error: ${snapshot.error}')),
          );
        } else if (snapshot.hasData) {
          return MessageQueueStatusPage(
            messages: snapshot.data!,
            onRefresh: refreshMessages, // 传递刷新方法
          );
        } else {
          return const Scaffold(
            body: Center(child: Text('No messages found.')),
          );
        }
      },
    );
  }
}

class MessageQueueStatusPage extends StatelessWidget {
  final List<Message> messages;
  final VoidCallback onRefresh;

  const MessageQueueStatusPage({
    super.key,
    required this.messages,
    required this.onRefresh,
  });

  static const Map<String, IconData> commandDictionary = {
    'on': Icons.power,
    'off': Icons.power_off,
    'status': Icons.info,
  };
  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: Text(AppLocalizations.of(context)!.messageQueueStatus)),
      body: ListView.builder(
        itemCount: messages.length,
        itemBuilder: (context, index) {
          final message = messages[index];
          return MessageCard(message: message);
        },
      ),
      bottomSheet: _buildBottomActionBar(context),
    );
  }

  Widget _buildBottomActionBar(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 8),
      decoration: BoxDecoration(
        color: Theme.of(context).colorScheme.surfaceContainerHigh,
        borderRadius: const BorderRadius.vertical(top: Radius.circular(16)),
        boxShadow: [
          BoxShadow(
            color: Colors.black.withOpacity(0.1),
            blurRadius: 8,
            offset: const Offset(0, -2),
          ),
        ],
      ),
      child: Row(
        mainAxisAlignment: MainAxisAlignment.spaceBetween,
        children: [
          Row(
            children: commandDictionary.entries.map((entry) {
              return Padding(
                padding: const EdgeInsets.symmetric(horizontal: 4.0),
                child: _buildActionButton(context, entry.key, entry.value),
              );
            }).toList(),
          ),
          FloatingActionButton(
            onPressed: () => _showSendMessageDialog(context),
            child: const Icon(Icons.send),
            mini: true,
          ),
        ],
      ),
    );
  }

  Widget _buildActionButton(BuildContext context, String text, IconData icon) {
    return ElevatedButton.icon(
      style: ElevatedButton.styleFrom(
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(20),
        ),
        padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
      ),
      onPressed: () async {
        await createMessage(text.toLowerCase());
        onRefresh();
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text('Command "$text" sent successfully')),
        );
      },
      icon: Icon(icon, size: 18),
      label: Text(text),
    );
  }

  void _showSendMessageDialog(BuildContext context) {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: Text(AppLocalizations.of(context)!.sendMessage),
          content: SendMessageForm(onSent: onRefresh),
        );
      },
    );
  }
}

class SendMessageForm extends StatefulWidget {
  final VoidCallback? onSent;
  const SendMessageForm({super.key, this.onSent});

  @override
  _SendMessageFormState createState() => _SendMessageFormState();
}

class _SendMessageFormState extends State<SendMessageForm> {
  final _formKey = GlobalKey<FormState>();
  String? _message;

  @override
  Widget build(BuildContext context) {
    return Form(
      key: _formKey,
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: <Widget>[
          TextFormField(
            decoration: const InputDecoration(labelText: 'Message'),
            validator: (value) {
              if (value == null || value.isEmpty) {
                return 'Please enter a message';
              }
              return null;
            },
            onSaved: (value) {
              _message = value;
            },
          ),
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceAround,
            children: [
              ElevatedButton(
                onPressed: () {
                  Navigator.of(context).pop();
                },
                child: const Text('Cancel'),
              ),
              FilledButton(
                onPressed: () async {
                  if (_formKey.currentState!.validate()) {
                    _formKey.currentState!.save();
                    await createMessage(_message!);
                    Navigator.of(context).pop();
                    widget.onSent?.call(); // 发送成功后刷新
                  }
                },
                child: const Text('Send'),
              ),
            ],
          ),
        ],
      ),
    );
  }
}

class MessageCard extends StatelessWidget {
  final Message message;

  const MessageCard({super.key, required this.message});

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final bool isError = message.errorInfo != null;
    
    return Card(
      margin: const EdgeInsets.all(8.0),
      elevation: 2,
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(16),
        side: BorderSide(
          color: isError 
              ? colorScheme.error.withOpacity(0.2)
              : colorScheme.outlineVariant.withOpacity(0.1),
          width: 1,
        ),
      ),
      child: Container(
        decoration: BoxDecoration(
          gradient: LinearGradient(
            colors: [
              isError
                  ? colorScheme.errorContainer.withOpacity(0.05)
                  : colorScheme.surfaceContainerLow.withOpacity(0.5),
              colorScheme.surface,
            ],
            begin: Alignment.topLeft,
            end: Alignment.bottomRight,
          ),
          borderRadius: BorderRadius.circular(16),
        ),
        child: Padding(
          padding: const EdgeInsets.all(16.0),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                children: [
                  Icon(
                    isError ? Icons.error_outline : Icons.message,
                    color: isError ? colorScheme.error : colorScheme.primary,
                    size: 20,
                  ),
                  const SizedBox(width: 8),
                  Text(
                    'Message ID: ${message.messageId}',
                    style: TextStyle(
                      fontWeight: FontWeight.bold,
                      color: isError ? colorScheme.error : colorScheme.onSurface,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 8.0),
              Text('Message: ${message.message}'),
              const SizedBox(height: 8.0),
              Text('Status: ${message.status}'),
              const SizedBox(height: 8.0),
              Text(
                'Created Time: ${formatDateTime(message.createdTime) ?? "N/A"}',
              ),
              const SizedBox(height: 8.0),
              Text(
                'Finished Time: ${formatDateTime(message.finishedTime) ?? "N/A"}',
              ),
              if (message.errorInfo != null) ...[
                const SizedBox(height: 8.0),
                Text('Error Info: ${message.errorInfo}'),
              ],
            ],
          ),
        ),
      ),
    );
  }

  String? formatDateTime(String? dateTimeString) {
    if (dateTimeString == null) {
      return null;
    }
    try {
      final dateTime = DateTime.parse(dateTimeString);
      return DateFormat('yyyy-MM-dd HH:mm:ss').format(dateTime.toLocal());
    } catch (e) {
      return null;
    }
  }
}

class Message {
  final String messageId;
  final String? name;
  final String message;
  final String encoding;
  final String payloadFormat;
  final String? topic;
  final String? properties;
  final String status;
  final String? errorInfo;
  final String createdTime;
  final String? finishedTime;

  const Message({
    required this.messageId,
    required this.name,
    required this.message,
    required this.encoding,
    required this.payloadFormat,
    required this.topic,
    required this.properties,
    required this.status,
    required this.errorInfo,
    required this.createdTime,
    required this.finishedTime,
  });
}
