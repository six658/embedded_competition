import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import 'main_page.dart' show DeviceData;
import '../l10n/app_localizations.dart';
import '../widget/chart_widget.dart';

class DashboardScreen extends StatefulWidget {
  final int initialTabIndex;
  final bool showBackButton; // Add this parameter

  const DashboardScreen({
    super.key,
    this.initialTabIndex = 0,
    this.showBackButton = true, // Default to true
  });

  @override
  State<DashboardScreen> createState() => _DashboardScreenState();
}

class _DashboardScreenState extends State<DashboardScreen>
    with TickerProviderStateMixin {
  late TabController _tabController;

  @override
  void initState() {
    super.initState();
    _tabController = TabController(
      length: 2,
      vsync: this,
      initialIndex: widget.initialTabIndex,
    );
  }

  @override
  Widget build(BuildContext context) {
    final localizations = AppLocalizations.of(context)!;
    return Scaffold(
      appBar:!widget.showBackButton? AppBar(
        title: _buildTabBar(context, localizations)):AppBar(
        leading:  IconButton(
                icon: const Icon(Icons.arrow_back),
                onPressed: () => Navigator.pop(context),
              ),
        title: Text(localizations.dashboard),
      ),
      body: TabBarView(
        controller: _tabController,
        children: [
          _buildChartSection(
            context,
            localizations.temperature,
            localizations,
          ),
          _buildChartSection(context, localizations.co2, localizations),
        ],
      ),
    );
  }

  PreferredSizeWidget _buildTabBar(BuildContext context, AppLocalizations localizations) {
    final colorScheme = Theme.of(context).colorScheme;
    return TabBar(
      controller: _tabController,
      indicatorColor: colorScheme.primary,
      labelColor: colorScheme.onSurface,
      unselectedLabelColor: colorScheme.onSurface.withOpacity(0.6),
      tabs: [
        Tab(
          child: Row(
            mainAxisSize: MainAxisSize.min,
            children: [
              Icon(Icons.thermostat_rounded, color: colorScheme.primary),
              const SizedBox(width: 8),
              Consumer<DeviceData>(
                builder: (context, sensorData, _) => Text(
                  '${sensorData.temperature.toStringAsFixed(1)}°C',
                ),
              ),
            ],
          ),
        ),
        Tab(
          child: Row(
            mainAxisSize: MainAxisSize.min,
            children: [
              Icon(Icons.co2_rounded, color: colorScheme.secondary),
              const SizedBox(width: 8),
              Consumer<DeviceData>(
                builder: (context, sensorData, _) => Text(
                  '${sensorData.co2.toStringAsFixed(1)}ppm',
                ),
              ),
            ],
          ),
        ),
      ],
    );
  }

  Widget _buildChartSection(
    BuildContext context,
    String metric,
    AppLocalizations localizations,
  ) {
    return Padding(
      padding: const EdgeInsets.all(16.0),
      child: Column(
        children: [
          Expanded(
            child: LayoutBuilder(
              builder: (context, constraints) {
                return ConstrainedBox(
                  constraints: BoxConstraints(
                    minHeight: 300,
                    maxWidth: constraints.maxWidth,
                  ),
                  child: metric == localizations.temperature
                      ? _buildTemperatureChart(context)
                      : metric == localizations.co2
                          ? _buildCO2Chart(context)
                          : const SizedBox.shrink(),
                );
              },
            ),
          ),
          _buildSensorDetailsCard(context, metric),
        ],
      ),
    );
  }

  Widget _buildSensorDetailsCard(BuildContext context, String metric) {
    final deviceData = Provider.of<DeviceData>(context);
    final colorScheme = Theme.of(context).colorScheme;
    final localizations = AppLocalizations.of(context)!;

    final data = metric == localizations.temperature
        ? {
            'value': '${deviceData.temperature.toStringAsFixed(1)}°C',
            'icon': Icons.thermostat,
            'color': colorScheme.primary,
            'label': localizations.temperature,
          }
        : {
            'value': '${deviceData.co2.toStringAsFixed(1)}ppm',
            'icon': Icons.co2,
            'color': colorScheme.secondary,
            'label': localizations.co2,
          };

    return Card(
      margin: const EdgeInsets.only(top: 16),
      child: Padding(
        padding: const EdgeInsets.all(16.0),
        child: Row(
          children: [
            Icon(
              data['icon'] as IconData,
              color: data['color'] as Color,
              size: 32,
            ),
            const SizedBox(width: 16),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    data['label'] as String,
                    style: Theme.of(context).textTheme.bodyMedium?.copyWith(
                          color: colorScheme.onSurfaceVariant,
                        ),
                  ),
                  Text(
                    data['value'] as String,
                    style: Theme.of(context).textTheme.headlineSmall?.copyWith(
                          fontWeight: FontWeight.bold,
                        ),
                  ),
                ],
              ),
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildTemperatureChart(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final deviceData = Provider.of<DeviceData>(context);
    final List<double> tempHistory = deviceData.temperatureHistory;
    final localizations = AppLocalizations.of(context)!;

    if (tempHistory.isEmpty) {
      return _buildNoDataAvailable(context, localizations.insufficientData);
    }

    return SensorLineChart(
      values: tempHistory,
      lineColor: colorScheme.primary,
      unit: '°C',
      chartTitle: localizations.temperature,
    );
  }

  Widget _buildCO2Chart(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final deviceData = Provider.of<DeviceData>(context);
    final List<double> co2History = deviceData.co2History;
    final localizations = AppLocalizations.of(context)!;

    if (co2History.isEmpty) {
      return _buildNoDataAvailable(context, localizations.insufficientData);
    }

    return SensorLineChart(
      values: co2History,
      lineColor: colorScheme.secondary,
      unit: '',
      chartTitle: localizations.co2+'/ppm',
    );
  }

  Widget _buildNoDataAvailable(BuildContext context, String message) {
    final colorScheme = Theme.of(context).colorScheme;
    return Center(
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(Icons.warning, size: 40, color: colorScheme.error),
          const SizedBox(height: 10),
          Text(
            message,
            style: TextStyle(color: colorScheme.error, fontSize: 16),
            textAlign: TextAlign.center,
          ),
        ],
      ),
    );
  }
}

class ChartData {
  final String day;
  final double value;
  final Color color;

  ChartData(this.day, this.value, this.color);
}

class ChartCard extends StatelessWidget {
  final String title;
  final Widget child;
  final Color? color;

  const ChartCard({
    super.key, 
    required this.title, 
    required this.child,
    this.color,
  });

  @override
  Widget build(BuildContext context) {
    final colorScheme = Theme.of(context).colorScheme;
    final effectiveColor = color ?? colorScheme.primary;

    return Container(
      decoration: BoxDecoration(
        borderRadius: BorderRadius.circular(16),
        color: colorScheme.surface,
        border: Border.all(
          color: colorScheme.outlineVariant.withOpacity(0.2),
          width: 1,
        ),
      ),
      margin: const EdgeInsets.symmetric(vertical: 8),
      padding: const EdgeInsets.all(16.0),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          Text(
            title,
            style: TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.w600,
              color: effectiveColor,
            ),
          ),
          const SizedBox(height: 12),
          Expanded(
            child: Container(
              decoration: BoxDecoration(
                borderRadius: BorderRadius.circular(12),
                color: colorScheme.surfaceContainerHighest,
              ),
              padding: const EdgeInsets.all(12.0),
              child: child,
            ),
          ),
        ],
      ),
    );
  }
}

