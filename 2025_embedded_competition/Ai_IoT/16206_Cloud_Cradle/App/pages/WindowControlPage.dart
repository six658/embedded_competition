import 'package:flutter/material.dart';
import 'dart:ui';
import '../library/network.dart' show createMessage,listDeviceMessages;
import '../l10n/app_localizations.dart';
import '../pages/main_page.dart' show DeviceData;

class WindowControlPage extends StatefulWidget {
  final DeviceData deviceData;

  const WindowControlPage({required this.deviceData, super.key});

  @override
  State<WindowControlPage> createState() => _WindowControlPageState();
}

class _WindowControlPageState extends State<WindowControlPage>
    with SingleTickerProviderStateMixin {
  bool _isProcessing = false;
  late AnimationController _animationController;
  late Animation<Color?> _windowColorAnimation;

  @override
  void initState() {
    super.initState();
    _animationController = AnimationController(
      vsync: this,
      duration: const Duration(milliseconds: 800),
    );

    _animationController.value = widget.deviceData.windowOpen ? 1.0 : 0.0;

    // Frosted glass color animation
    _windowColorAnimation = ColorTween(
      begin: Colors.blueGrey.withOpacity(0.3),
      end: Colors.lightBlueAccent.withOpacity(0.7),
    ).animate(CurvedAnimation(
      parent: _animationController,
      curve: Curves.easeInOutCubic,
    ));
  }

  @override
  void dispose() {
    _animationController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final localizations = AppLocalizations.of(context)!;
    final colorScheme = Theme.of(context).colorScheme;

    return Scaffold(
      appBar: AppBar(
        title: Text(localizations.windowControl),
        centerTitle: true,
        leading: IconButton(
          icon: const Icon(Icons.arrow_back),
          onPressed: () => Navigator.pop(context),
        ),
      ),
      body: SafeArea(
        child: Padding(
          padding: const EdgeInsets.all(16),
          child: Column(
            children: [
              // Single visual indicator card
              Card(
                elevation: 4,
                shape: RoundedRectangleBorder(
                  borderRadius: BorderRadius.circular(16),
                ),
                shadowColor: Theme.of(context).colorScheme.shadow.withOpacity(0.3),
                child: Container(
                  decoration: BoxDecoration(
                    gradient: LinearGradient(
                      begin: Alignment.topLeft,
                      end: Alignment.bottomRight,
                      colors: [
                        colorScheme.surfaceContainerHigh,
                        colorScheme.surfaceContainerHigh.withOpacity(0.8),
                      ],
                    ),
                    borderRadius: BorderRadius.circular(16),
                  ),
                  child: Padding(
                    padding: const EdgeInsets.all(24),
                    child: AnimatedBuilder(
                      animation: _windowColorAnimation,
                      builder: (context, child) {
                        return Container(
                          width: 200,
                          height: 150,
                          decoration: BoxDecoration(
                            borderRadius: BorderRadius.circular(16),
                            gradient: LinearGradient(
                              begin: Alignment.topLeft,
                              end: Alignment.bottomRight,
                              colors: [
                                _windowColorAnimation.value!,
                                _windowColorAnimation.value!.withOpacity(0.8),
                              ],
                            ),
                            boxShadow: [
                              BoxShadow(
                                color: _windowColorAnimation.value!
                                    .withOpacity(0.3),
                                blurRadius: 20,
                                spreadRadius: 2,
                              ),
                            ],
                          ),
                          child: Stack(
                            children: [
                              BackdropFilter(
                                filter: ImageFilter.blur(
                                  sigmaX: 10,
                                  sigmaY: 10,
                                ),
                                child: Container(
                                  decoration: BoxDecoration(
                                    color: Colors.white.withOpacity(0.1),
                                    borderRadius: BorderRadius.circular(16),
                                  ),
                                ),
                              ),
                              Center(
                                child: Column(
                                  mainAxisAlignment: MainAxisAlignment.center,
                                  children: [
                                    Icon(
                                      widget.deviceData.windowOpen
                                          ? Icons.window
                                          : Icons.window_outlined,
                                      size: 48,
                                      color: Colors.white.withOpacity(0.9),
                                    ),
                                    const SizedBox(height: 8),
                                    Text(
                                      widget.deviceData.windowOpen
                                          ? localizations.windowOpen
                                          : localizations.windowClosed,
                                      style: TextStyle(
                                        fontSize: 24,
                                        fontWeight: FontWeight.bold,
                                        color: Colors.white.withOpacity(0.9),
                                      ),
                                    ),
                                  ],
                                ),
                              ),
                            ],
                          ),
                        );
                      },
                    ),
                  ),
                ),
              ),
              const SizedBox(height: 32),

              // Control buttons - changed to vertical layout
              Padding(
                padding: const EdgeInsets.symmetric(horizontal: 8),
                child: Column(
                  children: [
                    SizedBox(
                      width: double.infinity,
                      child: FilledButton(
                        style: FilledButton.styleFrom(
                          padding: const EdgeInsets.symmetric(vertical: 16),
                          shape: RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(12),
                          ),
                          backgroundColor:
                              !widget.deviceData.windowOpen && !_isProcessing
                                  ? colorScheme.primary
                                  : colorScheme.surfaceVariant,
                        ),
                        onPressed: !widget.deviceData.windowOpen && !_isProcessing
                            ? () => _toggleWindowState(true)
                            : null,
                        child: Row(
                          mainAxisAlignment: MainAxisAlignment.center,
                          children: [
                            if (_isProcessing && !widget.deviceData.windowOpen)
                              Padding(
                                padding: const EdgeInsets.only(right: 8),
                                child: SizedBox(
                                  width: 20,
                                  height: 20,
                                  child: CircularProgressIndicator(
                                    strokeWidth: 2,
                                    color: colorScheme.onPrimary,
                                  ),
                                ),
                              ),
                            Icon(
                              Icons.open_in_full,
                              color: !widget.deviceData.windowOpen && !_isProcessing
                                  ? colorScheme.onPrimary
                                  : colorScheme.onSurfaceVariant,
                            ),
                            const SizedBox(width: 8),
                            Text(
                              localizations.windowOpen,
                              style: TextStyle(
                                fontSize: 16,
                                color: !widget.deviceData.windowOpen && !_isProcessing
                                    ? colorScheme.onPrimary
                                    : colorScheme.onSurfaceVariant,
                              ),
                            ),
                          ],
                        ),
                      ),
                    ),
                    const SizedBox(height: 16), // Changed from width to height
                    SizedBox(
                      width: double.infinity,
                      child: FilledButton(
                        style: FilledButton.styleFrom(
                          padding: const EdgeInsets.symmetric(vertical: 16),
                          shape: RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(12),
                          ),
                          backgroundColor:
                              widget.deviceData.windowOpen && !_isProcessing
                                  ? colorScheme.errorContainer
                                  : colorScheme.surfaceVariant,
                        ),
                        onPressed: widget.deviceData.windowOpen && !_isProcessing
                            ? () => _toggleWindowState(false)
                            : null,
                        child: Row(
                          mainAxisAlignment: MainAxisAlignment.center,
                          children: [
                            if (_isProcessing && widget.deviceData.windowOpen)
                              Padding(
                                padding: const EdgeInsets.only(right: 8),
                                child: SizedBox(
                                  width: 20,
                                  height: 20,
                                  child: CircularProgressIndicator(
                                    strokeWidth: 2,
                                    color: colorScheme.onErrorContainer,
                                  ),
                                ),
                              ),
                            Icon(
                              Icons.close_fullscreen,
                              color: widget.deviceData.windowOpen && !_isProcessing
                                  ? colorScheme.onErrorContainer
                                  : colorScheme.onSurfaceVariant,
                            ),
                            const SizedBox(width: 8),
                            Text(
                              localizations.windowClosed,
                              style: TextStyle(
                                fontSize: 16,
                                color: widget.deviceData.windowOpen && !_isProcessing
                                    ? colorScheme.onErrorContainer
                                    : colorScheme.onSurfaceVariant,
                              ),
                            ),
                          ],
                        ),
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }

  Future<void> _toggleWindowState(bool open) async {
    setState(() => _isProcessing = true);

    try {
      
      final newState = open ? 'openwindow' : 'closewindow';
      final msg=(await createMessage(newState));
      if(msg['result']['status']=='PENDING'){
        final msgid=msg['message_id'];
        int timeout=10;
        while (timeout-- > 0) {
          final msglist =  (await listDeviceMessages())['messages'];
          final msgState=msglist.where((m) => m['message_id'] == msgid);

          if (msgState.isNotEmpty) {
            print(msgState);
            if (msgState.first['status'] != 'PENDING') {
              print('Message processed successfully: $msgid');
               break; 
            } else if(widget.deviceData.onlineStatus==true){
              print('Waiting for message: $msgid');
          await Future.delayed(const Duration(seconds: 1));
            }
            else{
              print('Device offline, cannot process message: $msgid');
              return;
            }
          }
        }
        if (timeout <= 0) {
          print('Timeout waiting for message: $msgid');
          return;
        }
      }

      // Play color animation
      if (open) {
        await _animationController.forward();
      } else {
        await _animationController.reverse();
      }

      // Update local state
      widget.deviceData.setwindowOpen(open);

      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text(AppLocalizations.of(context)!.windowStatusUpdated),
            behavior: SnackBarBehavior.floating,
            shape: RoundedRectangleBorder(
              borderRadius: BorderRadius.circular(8),
            ),
          ),
        );
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text(AppLocalizations.of(context)!.operationFailed),
            backgroundColor: Theme.of(context).colorScheme.error,
            behavior: SnackBarBehavior.floating,
            shape: RoundedRectangleBorder(
              borderRadius: BorderRadius.circular(8),
            ),
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() => _isProcessing = false);
      }
    }
  }
}
