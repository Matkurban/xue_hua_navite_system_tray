import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';

import 'pages/events/events_page.dart';
import 'pages/menu/menu_page.dart';
import 'pages/menu/menu_structure_page.dart';
import 'pages/tray/tray_page.dart';
import 'pages/window/window_page.dart';
import 'services/tray_demo_service.dart';
import 'shell/demo_shell.dart';

void main() {
  WidgetsFlutterBinding.ensureInitialized();
  Wire.put<TrayDemoService>(TrayDemoService());
  runApp(const SystemTrayExampleApp());
}

/// 雪花原生系统托盘多页面桌面示例应用。
class SystemTrayExampleApp extends StatefulWidget {
  const SystemTrayExampleApp({super.key});

  @override
  State<SystemTrayExampleApp> createState() => _SystemTrayExampleAppState();
}

class _SystemTrayExampleAppState extends State<SystemTrayExampleApp> {
  late final AdaptiveRouter _router;

  @override
  void initState() {
    super.initState();
    if (!Wire.isRegistered<TrayDemoService>()) {
      Wire.put<TrayDemoService>(TrayDemoService());
    }
    _router = AdaptiveRouter(
      initialLocation: '/tray',
      routes: <AdaptiveRouteBase>[
        AdaptiveShellRoute(
          builder:
              (BuildContext context, AdaptiveShellState shell, Widget child) {
                return DemoShell(shell: shell, child: child);
              },
          branches: <AdaptiveBranch>[
            AdaptiveBranch(
              routes: <AdaptiveRoute>[
                AdaptiveRoute(
                  path: '/tray',
                  title: (_) => '托盘与图标',
                  builder: (_, _) => const TrayPage(),
                ),
              ],
            ),
            AdaptiveBranch(
              routes: <AdaptiveRoute>[
                AdaptiveRoute(
                  path: '/menu',
                  title: (_) => '右键菜单',
                  builder: (_, _) => const MenuPage(),
                  routes: <AdaptiveRoute>[
                    AdaptiveRoute(
                      path: 'structure',
                      title: (_) => '菜单结构',
                      builder: (_, _) => const MenuStructurePage(),
                    ),
                  ],
                ),
              ],
            ),
            AdaptiveBranch(
              routes: <AdaptiveRoute>[
                AdaptiveRoute(
                  path: '/window',
                  title: (_) => '窗口与通知',
                  builder: (_, _) => const WindowPage(),
                ),
              ],
            ),
            AdaptiveBranch(
              routes: <AdaptiveRoute>[
                AdaptiveRoute(
                  path: '/events',
                  title: (_) => '能力与日志',
                  builder: (_, _) => const EventsPage(),
                ),
              ],
            ),
          ],
        ),
      ],
    );
  }

  @override
  void dispose() {
    _router.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp.router(
      title: '雪花系统托盘演示',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF2563EB),
          brightness: Brightness.light,
        ),
        useMaterial3: true,
      ),
      darkTheme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: const Color(0xFF3B82F6),
          brightness: Brightness.dark,
        ),
        useMaterial3: true,
      ),
      routerConfig: _router,
    );
  }
}
