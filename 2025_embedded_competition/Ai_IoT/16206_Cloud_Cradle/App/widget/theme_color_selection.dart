import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../l10n/app_localizations.dart';
import '../main.dart' show ThemeProvider;

class ThemeColorSelectionPage extends StatefulWidget {
  const ThemeColorSelectionPage({super.key});

  @override
  State<ThemeColorSelectionPage> createState() => _ThemeColorSelectionPageState();
}

class _ThemeColorSelectionPageState extends State<ThemeColorSelectionPage> {
  static const _gridPadding = EdgeInsets.all(16);
  static const _crossAxisCount = 4;
  static const _gridSpacing = 16.0;
  static const _borderWidth = 3.0;

  final List<Color> colorOptions = [
    Colors.deepOrange,
    Colors.blue,
    Colors.green,
    Colors.purple,
    Colors.pink,
    Colors.teal,
    Colors.indigo,
    Colors.amber,
    Colors.cyan,
    Colors.lime,
    Colors.red,
    Colors.brown,
    Colors.blueGrey,
    Colors.orange,
    Colors.lightBlue,
    Colors.lightGreen, 
  ];

  @override
  Widget build(BuildContext context) {
    final themeProvider = Provider.of<ThemeProvider>(context, listen: false);
    final localizations = AppLocalizations.of(context)!;
    
    return Scaffold(
      appBar: AppBar(title: Text(localizations.themeColor)),
      body: GridView.builder(
        padding: _gridPadding,
        gridDelegate: const SliverGridDelegateWithFixedCrossAxisCount(
          crossAxisCount: _crossAxisCount,
          crossAxisSpacing: _gridSpacing,
          mainAxisSpacing: _gridSpacing,
        ),
        itemCount: colorOptions.length,
        itemBuilder: (context, index) {
          final color = colorOptions[index];
          return GestureDetector(
            onTap: () {
              themeProvider.setSeedColor(color);
              Navigator.pop(context);
            },
            child: Container(
              decoration: BoxDecoration(
                color: color,
                shape: BoxShape.circle,
                border: Border.all(
                  color: themeProvider.seedColor == color 
                    ? Theme.of(context).colorScheme.onSurface 
                    : Colors.transparent,
                  width: _borderWidth,
                ),
              ),
            ),
          );
        },
      ),
    );
  }
}
