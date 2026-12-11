import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';

import '../services/tray_demo_service.dart';
import '../widgets/info_chip.dart';

/// 自适应桌面外壳：窄屏展示底部 NavigationBar，宽屏展示左侧 NavigationRail，
/// 顶栏实时显示托盘运行状态与快速初始化/销毁按钮。
class DemoShell extends StatelessWidget {
  const DemoShell({super.key, required this.shell, required this.child});

  final AdaptiveShellState shell;
  final Widget child;

  @override
  Widget build(BuildContext context) {
    final TrayDemoService service = Wire.find<TrayDemoService>();

    return Scaffold(
      appBar: AppBar(
        title: const Text('雪花系统托盘演示'),
        actions: <Widget>[
          SignalBuilder(
            builder: (BuildContext context) {
              final bool initialized = service.isTrayInitialized.value;
              final bool visible = service.isTrayVisible.value;
              return Row(
                mainAxisSize: MainAxisSize.min,
                children: <Widget>[
                  InfoChip(
                    label: '托盘：${service.trayStatusLabel.value}',
                    icon: initialized
                        ? (visible
                              ? Icons.check_circle_outline
                              : Icons.visibility_off_outlined)
                        : Icons.cancel_outlined,
                    active: initialized && visible,
                  ),
                  const SizedBox(width: 8),
                  if (initialized)
                    OutlinedButton.icon(
                      onPressed: service.destroyTray,
                      icon: const Icon(Icons.stop_circle_outlined, size: 18),
                      label: const Text('销毁托盘'),
                    )
                  else
                    FilledButton.icon(
                      onPressed: service.initializeTray,
                      icon: const Icon(Icons.play_arrow_rounded, size: 18),
                      label: const Text('初始化托盘'),
                    ),
                  const SizedBox(width: 12),
                ],
              );
            },
          ),
        ],
      ),
      body: shell.isCompact
          ? child
          : Row(
              children: <Widget>[
                NavigationRail(
                  selectedIndex: shell.currentIndex,
                  onDestinationSelected: (int index) {
                    shell.goBranch(
                      index,
                      initialLocation: index == shell.currentIndex,
                    );
                  },
                  labelType: NavigationRailLabelType.all,
                  destinations: const <NavigationRailDestination>[
                    NavigationRailDestination(
                      icon: Icon(Icons.desktop_windows_outlined),
                      selectedIcon: Icon(Icons.desktop_windows),
                      label: Text('托盘与图标'),
                    ),
                    NavigationRailDestination(
                      icon: Icon(Icons.menu_open_outlined),
                      selectedIcon: Icon(Icons.menu_open),
                      label: Text('右键菜单'),
                    ),
                    NavigationRailDestination(
                      icon: Icon(Icons.notifications_none_outlined),
                      selectedIcon: Icon(Icons.notifications),
                      label: Text('窗口与通知'),
                    ),
                    NavigationRailDestination(
                      icon: Icon(Icons.terminal_outlined),
                      selectedIcon: Icon(Icons.terminal),
                      label: Text('能力与日志'),
                    ),
                  ],
                ),
                const VerticalDivider(width: 1),
                Expanded(child: child),
              ],
            ),
      bottomNavigationBar: shell.isCompact
          ? NavigationBar(
              selectedIndex: shell.currentIndex,
              onDestinationSelected: (int index) {
                shell.goBranch(
                  index,
                  initialLocation: index == shell.currentIndex,
                );
              },
              destinations: const <NavigationDestination>[
                NavigationDestination(
                  icon: Icon(Icons.desktop_windows_outlined),
                  selectedIcon: Icon(Icons.desktop_windows),
                  label: '托盘与图标',
                ),
                NavigationDestination(
                  icon: Icon(Icons.menu_open_outlined),
                  selectedIcon: Icon(Icons.menu_open),
                  label: '右键菜单',
                ),
                NavigationDestination(
                  icon: Icon(Icons.notifications_none_outlined),
                  selectedIcon: Icon(Icons.notifications),
                  label: '窗口与通知',
                ),
                NavigationDestination(
                  icon: Icon(Icons.terminal_outlined),
                  selectedIcon: Icon(Icons.terminal),
                  label: '能力与日志',
                ),
              ],
            )
          : null,
    );
  }
}
