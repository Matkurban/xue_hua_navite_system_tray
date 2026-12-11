import 'dart:io';

import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_system_tray/xue_hua_navite_system_tray.dart';

import '../../services/tray_demo_service.dart';
import '../../widgets/info_chip.dart';
import '../../widgets/section_card.dart';

class WindowPageController extends WireController {
  final TrayDemoService service = Wire.find<TrayDemoService>();

  late final TextEditingController notifTitleInput;
  late final TextEditingController notifBodyInput;

  @override
  void onInit() {
    super.onInit();
    notifTitleInput = TextEditingController(text: service.notifTitle.value);
    notifBodyInput = TextEditingController(text: service.notifBody.value);
    autoDispose(notifTitleInput.dispose);
    autoDispose(notifBodyInput.dispose);
  }
}

/// 窗口控制与系统通知测试页。
class WindowPage extends WireView<WindowPageController> {
  const WindowPage({super.key});

  @override
  WindowPageController wire() => WindowPageController();

  @override
  Widget build(BuildContext context) {
    final WindowPageController ctrl = controllerOf(context);
    final TrayDemoService service = ctrl.service;

    return ListView(
      padding: const EdgeInsets.all(16),
      children: <Widget>[
        SectionCard(
          title: '主窗口与 Dock 图标控制',
          subtitle: '测试最小化隐藏到托盘、恢复聚焦窗口、可见性查询及 macOS Dock 图标切换',
          icon: Icons.web_asset_outlined,
          child: SignalBuilder(
            builder: (BuildContext context) {
              final bool visible = service.isMainWindowVisible.value;
              final bool dockVisible = service.isDockVisible.value;

              return Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: <Widget>[
                  Wrap(
                    spacing: 10,
                    runSpacing: 10,
                    children: <Widget>[
                      FilledButton.tonalIcon(
                        key: const ValueKey('btn_minimize_window'),
                        onPressed: service.hideMainWindow,
                        icon: const Icon(Icons.minimize),
                        label: const Text('最小化隐藏到托盘'),
                      ),
                      FilledButton.icon(
                        key: const ValueKey('btn_show_window'),
                        onPressed: service.showMainWindow,
                        icon: const Icon(Icons.open_in_browser),
                        label: const Text('显示并聚焦主窗口'),
                      ),
                      OutlinedButton.icon(
                        onPressed: service.checkMainWindowVisible,
                        icon: const Icon(Icons.visibility_outlined),
                        label: const Text('检测当前窗口可见状态'),
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  InfoChip(
                    label: '当前主窗口状态：${visible ? "可见" : "已隐藏"}',
                    icon: visible
                        ? Icons.check_circle_outline
                        : Icons.hide_source,
                    active: visible,
                  ),
                  if (Platform.isMacOS) ...<Widget>[
                    const Divider(height: 24),
                    SwitchListTile(
                      contentPadding: EdgeInsets.zero,
                      title: const Text('显示 macOS Dock 图标'),
                      subtitle: const Text(
                        '关闭后应用切换为菜单栏纯托盘模式（NSApplication.ActivationPolicy.accessory）',
                      ),
                      value: dockVisible,
                      onChanged: service.setDockIconVisible,
                    ),
                  ],
                ],
              );
            },
          ),
        ),
        const SizedBox(height: 14),
        SectionCard(
          title: '托盘系统通知测试',
          subtitle: '输入通知标题与正文，选择图标级别与提示音开关后发送原生桌面通知',
          icon: Icons.notifications_active_outlined,
          child: SignalBuilder(
            builder: (BuildContext context) {
              final TrayNotificationIconType iconType =
                  service.notifIconType.value;
              final bool playSound = service.notifPlaySound.value;
              final String? lastResult = service.lastNotifResult.value;

              return Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: <Widget>[
                  TextField(
                    controller: ctrl.notifTitleInput,
                    decoration: const InputDecoration(
                      labelText: '通知标题',
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                  const SizedBox(height: 12),
                  TextField(
                    controller: ctrl.notifBodyInput,
                    maxLines: 2,
                    decoration: const InputDecoration(
                      labelText: '通知内容',
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: <Widget>[
                      Expanded(
                        child:
                            DropdownButtonFormField<TrayNotificationIconType>(
                              initialValue: iconType,
                              decoration: const InputDecoration(
                                labelText: '通知图标级别（Windows 生效）',
                                border: OutlineInputBorder(),
                                isDense: true,
                              ),
                              items:
                                  const <
                                    DropdownMenuItem<TrayNotificationIconType>
                                  >[
                                    DropdownMenuItem(
                                      value: TrayNotificationIconType.info,
                                      child: Text('info — 信息提示'),
                                    ),
                                    DropdownMenuItem(
                                      value: TrayNotificationIconType.warning,
                                      child: Text('warning — 警告'),
                                    ),
                                    DropdownMenuItem(
                                      value: TrayNotificationIconType.error,
                                      child: Text('error — 错误'),
                                    ),
                                    DropdownMenuItem(
                                      value: TrayNotificationIconType.none,
                                      child: Text('none — 无图标'),
                                    ),
                                  ],
                              onChanged: (TrayNotificationIconType? next) {
                                if (next != null) {
                                  service.notifIconType.value = next;
                                }
                              },
                            ),
                      ),
                      const SizedBox(width: 12),
                      FilterChip(
                        selected: playSound,
                        label: const Text('播放提示音'),
                        avatar: Icon(
                          playSound ? Icons.volume_up : Icons.volume_off,
                          size: 16,
                        ),
                        onSelected: (bool next) {
                          service.notifPlaySound.value = next;
                        },
                      ),
                    ],
                  ),
                  const SizedBox(height: 14),
                  Row(
                    children: <Widget>[
                      FilledButton.icon(
                        onPressed: () => service.sendNotification(
                          title: ctrl.notifTitleInput.text,
                          message: ctrl.notifBodyInput.text,
                        ),
                        icon: const Icon(Icons.send_rounded),
                        label: const Text('发送系统通知'),
                      ),
                      if (lastResult != null) ...<Widget>[
                        const SizedBox(width: 12),
                        Expanded(
                          child: Text(
                            '上次结果：$lastResult',
                            style: Theme.of(context).textTheme.bodySmall,
                          ),
                        ),
                      ],
                    ],
                  ),
                ],
              );
            },
          ),
        ),
      ],
    );
  }
}
