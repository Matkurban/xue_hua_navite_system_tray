import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_system_tray/xue_hua_navite_system_tray.dart';

import '../../services/tray_demo_service.dart';
import '../../widgets/info_chip.dart';
import '../../widgets/section_card.dart';

/// 平台能力清单、托盘屏幕坐标查询与实时原生事件流日志页。
class EventsPage extends StatelessWidget {
  const EventsPage({super.key});

  @override
  Widget build(BuildContext context) {
    final TrayDemoService service = Wire.find<TrayDemoService>();

    return ListView(
      padding: const EdgeInsets.all(16),
      children: <Widget>[
        SectionCard(
          title: '平台后端与能力支持清单',
          subtitle: '实时读取当前操作系统后端提供的 TrayCapabilities',
          icon: Icons.layers_outlined,
          trailing: TextButton.icon(
            onPressed: service.refreshBounds,
            icon: const Icon(Icons.my_location, size: 16),
            label: const Text('查询托盘坐标'),
          ),
          child: SignalBuilder(
            builder: (BuildContext context) {
              final TrayCapabilities? caps = service.capabilities.value;
              final TrayBounds? bounds = service.lastBounds.value;

              if (caps == null) {
                return const Text('正在读取平台能力...');
              }

              return Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: <Widget>[
                  Wrap(
                    spacing: 8,
                    runSpacing: 8,
                    children: <Widget>[
                      InfoChip(
                        label: '平台：${caps.platform}',
                        icon: Icons.computer_outlined,
                      ),
                      InfoChip(
                        label: '后端：${caps.backendName}',
                        icon: Icons.memory_outlined,
                      ),
                      _CapabilityTag(
                        label: '行内标题',
                        supported: caps.supportsInlineTitle,
                      ),
                      _CapabilityTag(
                        label: '模板图标',
                        supported: caps.supportsTemplateIcon,
                      ),
                      _CapabilityTag(
                        label: '系统符号',
                        supported: caps.supportsSystemSymbol,
                      ),
                      _CapabilityTag(
                        label: '图标坐标',
                        supported: caps.supportsIconBounds,
                      ),
                      _CapabilityTag(
                        label: '区分左右键',
                        supported: caps.supportsLeftRightClickDistinction,
                      ),
                      _CapabilityTag(
                        label: '双击事件',
                        supported: caps.supportsDoubleClick,
                      ),
                      _CapabilityTag(
                        label: '中键点击',
                        supported: caps.supportsMiddleClick,
                      ),
                      _CapabilityTag(
                        label: '菜单图标',
                        supported: caps.supportsMenuIcons,
                      ),
                      _CapabilityTag(
                        label: '菜单快捷键',
                        supported: caps.supportsMenuShortcuts,
                      ),
                      _CapabilityTag(
                        label: '菜单提示',
                        supported: caps.supportsMenuTooltips,
                      ),
                      _CapabilityTag(
                        label: '程序弹出菜单',
                        supported: caps.supportsProgrammaticMenuPopup,
                      ),
                      _CapabilityTag(
                        label: 'Dock 显隐切换',
                        supported: caps.supportsDockVisibilityToggle,
                      ),
                      _CapabilityTag(
                        label: '托盘通知',
                        supported: caps.supportsTrayNotification,
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  Text(
                    bounds == null
                        ? '托盘屏幕坐标（getBounds）：尚未查询或当前后端不支持'
                        : '托盘屏幕坐标（getBounds）：x=${bounds.x.toStringAsFixed(1)}, '
                              'y=${bounds.y.toStringAsFixed(1)}, '
                              'width=${bounds.width.toStringAsFixed(1)}, '
                              'height=${bounds.height.toStringAsFixed(1)}',
                    style: Theme.of(context).textTheme.bodySmall?.copyWith(
                      color: Theme.of(context).colorScheme.onSurfaceVariant,
                    ),
                  ),
                ],
              );
            },
          ),
        ),
        const SizedBox(height: 14),
        SignalBuilder(
          builder: (BuildContext context) {
            final List<String> logs = service.eventLogs.value;
            return SectionCard(
              title: '实时原生事件流日志（${service.eventCount.value}）',
              subtitle: '点击托盘图标、菜单项或通知后，原生回调事件将按时间倒序显示于此',
              icon: Icons.terminal_outlined,
              trailing: TextButton.icon(
                onPressed: logs.isEmpty ? null : service.clearLogs,
                icon: const Icon(Icons.delete_sweep_outlined, size: 16),
                label: const Text('清空日志'),
              ),
              child: logs.isEmpty
                  ? const Padding(
                      padding: EdgeInsets.symmetric(vertical: 28),
                      child: Center(
                        child: Text(
                          '暂无事件记录，试着点击系统托盘图标或菜单项。',
                          textAlign: TextAlign.center,
                        ),
                      ),
                    )
                  : Container(
                      constraints: const BoxConstraints(maxHeight: 360),
                      decoration: BoxDecoration(
                        color: Theme.of(context).colorScheme.surface,
                        borderRadius: BorderRadius.circular(10),
                        border: Border.all(
                          color: Theme.of(
                            context,
                          ).colorScheme.outlineVariant.withValues(alpha: 0.7),
                        ),
                      ),
                      child: ListView.separated(
                        shrinkWrap: true,
                        padding: const EdgeInsets.all(12),
                        itemCount: logs.length,
                        separatorBuilder: (_, _) => const Divider(height: 12),
                        itemBuilder: (BuildContext context, int index) {
                          return SelectableText(
                            logs[index],
                            style: const TextStyle(
                              fontFamily: 'monospace',
                              fontSize: 12.5,
                            ),
                          );
                        },
                      ),
                    ),
            );
          },
        ),
      ],
    );
  }
}

class _CapabilityTag extends StatelessWidget {
  const _CapabilityTag({required this.label, required this.supported});

  final String label;
  final bool supported;

  @override
  Widget build(BuildContext context) {
    return InfoChip(
      label: label,
      icon: supported ? Icons.check_rounded : Icons.remove_circle_outline,
      active: supported,
    );
  }
}
