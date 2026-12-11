import 'dart:io';

import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_file_operations/xue_hua_file_operations.dart';

import '../../services/tray_demo_service.dart';
import '../../widgets/feedback_banner.dart';
import '../../widgets/section_card.dart';

class TrayPageController extends WireController {
  final TrayDemoService service = Wire.find<TrayDemoService>();

  late final TextEditingController titleInput;
  late final TextEditingController toolTipInput;

  @override
  void onInit() {
    super.onInit();
    titleInput = TextEditingController(text: service.inlineTitle.value);
    toolTipInput = TextEditingController(text: service.toolTip.value);
    autoDispose(titleInput.dispose);
    autoDispose(toolTipInput.dispose);
  }
}

/// 托盘与图标管理页：生命周期控制、内置/内存图标切换、本地选图及行内标题/提示配置。
class TrayPage extends WireView<TrayPageController> {
  const TrayPage({super.key});

  @override
  TrayPageController wire() => TrayPageController();

  @override
  Widget build(BuildContext context) {
    final TrayPageController ctrl = controllerOf(context);
    final TrayDemoService service = ctrl.service;

    return ListView(
      padding: const EdgeInsets.all(16),
      children: <Widget>[
        SectionCard(
          title: '托盘生命周期',
          subtitle: '快速初始化、临时隐藏或彻底销毁系统托盘图标',
          icon: Icons.power_settings_new_rounded,
          child: SignalBuilder(
            builder: (BuildContext context) {
              final bool visible = service.isTrayVisible.value;
              final bool initialized = service.isTrayInitialized.value;
              return Wrap(
                spacing: 10,
                runSpacing: 10,
                children: <Widget>[
                  FilledButton.icon(
                    key: const ValueKey('btn_init_tray'),
                    onPressed: service.initializeTray,
                    icon: const Icon(Icons.play_arrow_rounded),
                    label: const Text('初始化 / 重置托盘'),
                  ),
                  OutlinedButton.icon(
                    key: const ValueKey('btn_toggle_tray_visible'),
                    onPressed: initialized ? service.toggleTrayVisible : null,
                    icon: Icon(
                      visible ? Icons.visibility_off : Icons.visibility,
                    ),
                    label: Text(visible ? '隐藏托盘图标' : '显示托盘图标'),
                  ),
                  OutlinedButton.icon(
                    key: const ValueKey('btn_destroy_tray'),
                    onPressed: initialized ? service.destroyTray : null,
                    icon: const Icon(Icons.delete_outline),
                    label: const Text('销毁托盘'),
                  ),
                ],
              );
            },
          ),
        ),
        const SizedBox(height: 14),
        SectionCard(
          title: '托盘图标来源',
          subtitle: '支持系统内置符号、应用内置 Asset、内存绘制角标与本地图片文件',
          icon: Icons.image_outlined,
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: <Widget>[
              Wrap(
                spacing: 8,
                runSpacing: 8,
                children: <Widget>[
                  _IconPresetChip(
                    icon: Icons.auto_awesome,
                    label: '系统默认图标',
                    onPressed: service.applySystemDefaultIcon,
                  ),
                  _IconPresetChip(
                    icon: Icons.bolt,
                    label: '系统警示图标',
                    onPressed: service.applySystemAlertIcon,
                  ),
                  _IconPresetChip(
                    icon: Icons.photo_library_outlined,
                    label: '内置 Asset（tray_logo.png）',
                    onPressed: service.applyAssetLogoIcon,
                  ),
                  _IconPresetChip(
                    icon: Icons.looks_one_outlined,
                    label: '内存绘制角标（XH）',
                    onPressed: () => service.applyGeneratedBadgeIcon(
                      const Color(0xFF2563EB),
                      'XH',
                    ),
                  ),
                  _IconPresetChip(
                    icon: Icons.notifications_active_outlined,
                    label: '内存绘制红点（9+）',
                    onPressed: () => service.applyGeneratedBadgeIcon(
                      const Color(0xFFDC2626),
                      '9+',
                    ),
                  ),
                ],
              ),
              const Divider(height: 24),
              Row(
                children: <Widget>[
                  FilledButton.tonalIcon(
                    onPressed: service.pickLocalTrayIconFile,
                    icon: const Icon(Icons.folder_open_outlined),
                    label: const Text('选择本地图片作为托盘图标'),
                  ),
                  const SizedBox(width: 12),
                  Expanded(
                    child: Text(
                      '使用 xue_hua_file_operations 打开原生文件选择器，支持以路径或内存字节方式应用',
                      style: Theme.of(context).textTheme.bodySmall?.copyWith(
                        color: Theme.of(context).colorScheme.onSurfaceVariant,
                      ),
                    ),
                  ),
                ],
              ),
              SignalBuilder(
                builder: (BuildContext context) {
                  final PlatformFile? file = service.pickedIconFile.value;
                  final String? feedback = service.trayFeedbackMessage.value;
                  final bool isError = service.trayFeedbackIsError.value;
                  return Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: <Widget>[
                      if (feedback != null) ...<Widget>[
                        const SizedBox(height: 12),
                        FeedbackBanner(
                          message: feedback,
                          isError: isError,
                          onDismiss: service.clearTrayFeedback,
                        ),
                      ],
                      if (file != null) ...<Widget>[
                        const SizedBox(height: 12),
                        _PickedIconPreviewCard(
                          file: file,
                          sizeLabel: service.formatFileSize(file.size),
                          onApplyByFile: () =>
                              service.applyPickedIcon(LocalIconApplyMode.file),
                          onApplyByBytes: () =>
                              service.applyPickedIcon(LocalIconApplyMode.bytes),
                        ),
                      ],
                    ],
                  );
                },
              ),
            ],
          ),
        ),
        const SizedBox(height: 14),
        SectionCard(
          title: '行内标题与悬停提示',
          subtitle: '行内标题在 macOS 与 Linux AppIndicator 生效；悬停提示在三端通用',
          icon: Icons.text_fields_rounded,
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: <Widget>[
              Row(
                children: <Widget>[
                  Expanded(
                    child: TextField(
                      controller: ctrl.titleInput,
                      decoration: const InputDecoration(
                        labelText: '状态栏行内标题',
                        border: OutlineInputBorder(),
                        isDense: true,
                      ),
                    ),
                  ),
                  const SizedBox(width: 10),
                  FilledButton.tonal(
                    onPressed: () =>
                        service.updateInlineTitle(ctrl.titleInput.text),
                    child: const Text('更新标题'),
                  ),
                ],
              ),
              const SizedBox(height: 8),
              SignalBuilder(
                builder: (BuildContext context) {
                  return SwitchListTile(
                    contentPadding: EdgeInsets.zero,
                    title: const Text('1 秒动态状态演示（模拟 CPU 占用）'),
                    subtitle: const Text('开启后每秒更新一次状态栏行内文字，关闭后恢复上方输入标题'),
                    value: service.liveMetricsEnabled.value,
                    onChanged: service.toggleLiveMetrics,
                  );
                },
              ),
              const SizedBox(height: 8),
              Row(
                children: <Widget>[
                  Expanded(
                    child: TextField(
                      controller: ctrl.toolTipInput,
                      decoration: const InputDecoration(
                        labelText: '鼠标悬停提示文本（Tooltip）',
                        border: OutlineInputBorder(),
                        isDense: true,
                      ),
                    ),
                  ),
                  const SizedBox(width: 10),
                  FilledButton.tonal(
                    onPressed: () =>
                        service.updateToolTip(ctrl.toolTipInput.text),
                    child: const Text('更新提示'),
                  ),
                ],
              ),
            ],
          ),
        ),
      ],
    );
  }
}

class _IconPresetChip extends StatelessWidget {
  const _IconPresetChip({
    required this.icon,
    required this.label,
    required this.onPressed,
  });

  final IconData icon;
  final String label;
  final VoidCallback onPressed;

  @override
  Widget build(BuildContext context) {
    return ActionChip(
      avatar: Icon(icon, size: 16),
      label: Text(label),
      onPressed: onPressed,
    );
  }
}

class _PickedIconPreviewCard extends StatelessWidget {
  const _PickedIconPreviewCard({
    required this.file,
    required this.sizeLabel,
    required this.onApplyByFile,
    required this.onApplyByBytes,
  });

  final PlatformFile file;
  final String sizeLabel;
  final VoidCallback onApplyByFile;
  final VoidCallback onApplyByBytes;

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;

    return Container(
      padding: const EdgeInsets.all(12),
      decoration: BoxDecoration(
        color: colors.surface,
        borderRadius: BorderRadius.circular(12),
        border: Border.all(color: colors.outlineVariant),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: <Widget>[
          Row(
            children: <Widget>[
              ClipRRect(
                borderRadius: BorderRadius.circular(8),
                child: Container(
                  width: 48,
                  height: 48,
                  color: colors.surfaceContainerHighest,
                  alignment: Alignment.center,
                  child: file.bytes != null
                      ? Image.memory(
                          file.bytes!,
                          width: 48,
                          height: 48,
                          fit: BoxFit.contain,
                          errorBuilder: (_, _, _) =>
                              const Icon(Icons.broken_image_outlined),
                        )
                      : (file.path != null
                            ? Image.file(
                                File(file.path!),
                                width: 48,
                                height: 48,
                                fit: BoxFit.contain,
                                errorBuilder: (_, _, _) =>
                                    const Icon(Icons.broken_image_outlined),
                              )
                            : const Icon(Icons.image_outlined)),
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: <Widget>[
                    Text(
                      file.name,
                      style: Theme.of(context).textTheme.titleSmall?.copyWith(
                        fontWeight: FontWeight.w600,
                      ),
                      overflow: TextOverflow.ellipsis,
                    ),
                    const SizedBox(height: 2),
                    Text(
                      '大小：$sizeLabel',
                      style: Theme.of(context).textTheme.bodySmall,
                    ),
                    if (file.path != null)
                      Text(
                        '路径：${file.path}',
                        style: Theme.of(context).textTheme.bodySmall?.copyWith(
                          color: colors.onSurfaceVariant,
                        ),
                        maxLines: 1,
                        overflow: TextOverflow.ellipsis,
                      ),
                  ],
                ),
              ),
            ],
          ),
          const SizedBox(height: 12),
          Wrap(
            spacing: 8,
            runSpacing: 8,
            children: <Widget>[
              FilledButton.icon(
                onPressed: onApplyByFile,
                icon: const Icon(Icons.insert_drive_file_outlined, size: 18),
                label: const Text('以文件路径应用（TrayIconSource.file）'),
              ),
              OutlinedButton.icon(
                onPressed: onApplyByBytes,
                icon: const Icon(Icons.memory_outlined, size: 18),
                label: const Text('以内存字节应用（TrayIconSource.bytes）'),
              ),
            ],
          ),
        ],
      ),
    );
  }
}
