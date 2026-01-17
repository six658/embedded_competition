import 'package:flutter/material.dart';
import 'package:shared_preferences/shared_preferences.dart';
import '../l10n/app_localizations.dart';
import 'dart:async';
import 'package:provider/provider.dart';
import '../main.dart' show ThemeProvider;
import '../widget/language_selection.dart';
import '../widget/theme_color_selection.dart';
import 'alert.dart' show AlertDetailsPage;
import '../main.dart' show showNotification;
// Constants
const _appBarExpandedHeight = 200.0;
const _settingsPadding = EdgeInsets.all(16);
const _spacingBetweenItems = 16.0;
const _cardBorderRadius = 12.0;

enum SettingItem {
  darkMode(
    key: 'darkMode',
    icon: Icons.dark_mode,
  ),
  demoMode(
    key: 'demoMode',
    icon: Icons.visibility,
  ),
;

  final String key;
  final IconData icon;

  const SettingItem({
    required this.key,
    required this.icon,
  });

  String getTitle(BuildContext context) {
    switch (this) {
      case SettingItem.darkMode:
        return AppLocalizations.of(context)!.darkMode;
      case SettingItem.demoMode:
        return AppLocalizations.of(context)!.demoMode;
    }
  }

  String getDescription(BuildContext context) {
    switch (this) {
      case SettingItem.darkMode:
        return AppLocalizations.of(context)!.darkModeDescription;
      case SettingItem.demoMode:
        return AppLocalizations.of(context)!.demoModeDescription;
    }
  }
}

class _SwitchItem extends StatelessWidget {
  final IconData icon;
  final String title;
  final String subtitle;
  final bool value;
  final ValueChanged<bool?> onChanged;

  const _SwitchItem({
    required this.icon,
    required this.title,
    required this.subtitle,
    required this.value,
    required this.onChanged,
  });

  @override
  Widget build(BuildContext context) {
    return SwitchListTile(
      secondary: Icon(icon, color: Theme.of(context).colorScheme.primary),
      title: Text(title, style: Theme.of(context).textTheme.titleMedium),
      subtitle: Text(subtitle, style: Theme.of(context).textTheme.bodySmall),
      value: value,
      onChanged: onChanged,
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(_cardBorderRadius),
      ),
    );
  }
}

class SettingsPage extends StatefulWidget {
  const SettingsPage({super.key});

  @override
  State<SettingsPage> createState() => _SettingsPageState();
}
Map<String,bool> cachedSwitchValues={};
Future<bool> getCachedSwitchValues(String key) async {
  if(cachedSwitchValues.containsKey(key)) {
    return cachedSwitchValues[key]!;
  }
  final prefs = await SharedPreferences.getInstance();
  final value = prefs.getBool(key) ?? false;
  cachedSwitchValues[key] = value;
  return value;
}
class _SettingsPageState extends State<SettingsPage> {
  late SharedPreferences prefs;
  final Map<String, bool> switchValues = {};

  @override
  void initState() {
    super.initState();
    
    _loadPreferences();
  }

  Future<void> _loadPreferences() async {
    prefs = await SharedPreferences.getInstance();
    setState(() {
      for (final item in SettingItem.values) {
        if (cachedSwitchValues != null && cachedSwitchValues!.containsKey(item.key)) {
          switchValues[item.key] = cachedSwitchValues![item.key]!;
        } else {
          switchValues[item.key] = prefs.getBool(item.key) ?? false;
        }
      }
    });
  }

  Future<void> _savePreference(String key, bool value) async {
    if (key == 'darkMode') {
      if (!mounted) return;
      await Provider.of<ThemeProvider>(context, listen: false).toggleTheme();
    } else {
      await prefs.setBool(key, value);
    }
  }

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    
    return Scaffold(
      body: CustomScrollView(
        slivers: [
          _buildAppBar(context, colorScheme),
          _buildSettingsList(context),
        ],
      ),
    );
  }

  SliverAppBar _buildAppBar(BuildContext context, ColorScheme colorScheme) {
    return SliverAppBar(
      expandedHeight: _appBarExpandedHeight,
      flexibleSpace: FlexibleSpaceBar(
        centerTitle: true,
        title: Text(AppLocalizations.of(context)!.settings),
        background: Container(
          decoration: BoxDecoration(
            gradient: LinearGradient(
              colors: [
                colorScheme.primaryContainer.withAlpha((0.3 * 255).toInt()),
                colorScheme.surface,
              ],
              begin: Alignment.topCenter,
              end: Alignment.bottomCenter,
            ),
          ),
        ),
      ),
    );
  }

  SliverPadding _buildSettingsList(BuildContext context) {
    return SliverPadding(
      padding: _settingsPadding,
      sliver: SliverList(
        delegate: SliverChildListDelegate([
          _buildLanguageSetting(context),
          const SizedBox(height: _spacingBetweenItems),
          _buildThemeColorSetting(context),
          const SizedBox(height: _spacingBetweenItems),
          ..._buildSwitchSettings(context),
          if(cachedSwitchValues.containsKey('demoMode') && cachedSwitchValues['demoMode']!)
          _buildDebugOptions(context),
        ]),
      ),
    );
  }

  Widget _buildLanguageSetting(BuildContext context) {
    return _buildSettingCard(
      context,
      icon: Icons.translate,
      title: AppLocalizations.of(context)!.language,
      subtitle: AppLocalizations.of(context)!.selectLanguage,
      trailing: const Icon(Icons.chevron_right),
      onTap: () => _navigateToPage(const LanguageSelectionPage()),
    );
  }

  Widget _buildThemeColorSetting(BuildContext context) {
    return _buildSettingCard(
      context,
      icon: Icons.palette,
      title: AppLocalizations.of(context)!.themeColor,
      subtitle: AppLocalizations.of(context)!.selectThemeColor,
      trailing: const Icon(Icons.chevron_right),
      onTap: () => _navigateToPage(const ThemeColorSelectionPage()),
    );
  }

  List<Widget> _buildSwitchSettings(BuildContext context) {
    return SettingItem.values.map((item) => _SwitchItem(
      icon: item.icon,
      title: item.getTitle(context),
      subtitle: item.getDescription(context),
      value: switchValues[item.key] ?? false,
      onChanged: (value) {
        if (value != null) {
          setState(() {
            switchValues[item.key] = value;
            cachedSwitchValues[item.key] = value;
            _savePreference(item.key, value);
          });
        }
      },
    )).toList();
  }
  Widget _buildDebugOptions(BuildContext context) {
    Map<String, Function> debugOptions = {
      'sendNotification': () async {
        showNotification(
          '警告',
          '婴儿滞留在车内',
        );
      },
      'showAlert': () async {
        if (mounted) {
          // Wrap the bottom sheet in a Material widget with constrained size
        _navigateToPage(const AlertDetailsPage());
        }
      },
    };
    return Column(
      children: debugOptions.entries.map((entry) {
        return ListTile(
          title: Text(entry.key),
          trailing: Icon(Icons.chevron_right),
          onTap: () async {
            await entry.value();
          },
        );
      }).toList(),
    );
  }
  void _navigateToPage(Widget page) {
    if (!mounted) return;
    Navigator.push(context, MaterialPageRoute(builder: (_) => page));
  }

  Widget _buildSettingCard(
    BuildContext context, {
    required IconData icon,
    required String title,
    required String subtitle,
    required Widget trailing,
    required VoidCallback onTap,
  }) {
    final colorScheme = Theme.of(context).colorScheme;
    return ListTile(
      leading: Icon(icon, color: colorScheme.primary),
      title: Text(title, style: Theme.of(context).textTheme.titleMedium),
      subtitle: Text(subtitle, style: Theme.of(context).textTheme.bodySmall),
      trailing: trailing,
      onTap: onTap,
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(12),
      ),
    );
  }
}