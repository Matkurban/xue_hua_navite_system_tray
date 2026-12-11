import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';
import 'package:xue_hua_navite_system_tray/xue_hua_navite_system_tray.dart';

import '../../services/tray_demo_service.dart';
import '../../widgets/feedback_banner.dart';
import '../../widgets/section_card.dart';

/// 右键菜单配置与动态更新页，支持点击进入二级菜单结构详情页。
class MenuPage extends StatelessWidget {
  const MenuPage({super.key});

  @override
  Widget build(BuildContext context) {
    final TrayDemoService service = Wire.find<TrayDemoService>();

    return ListView(
      padding: const EdgeInsets.all(16),
      children: <Widget>[
        SectionCard(
          title: '触发方式与图标布局',
          subtitle: '配置点击托盘图标时如何弹出菜单，以及 macOS 图标与标题的相对位置',
          icon: Icons.touch_app_outlined,
          child: SignalBuilder(
            builder: (BuildContext context) {
              return Column(
                children: <Widget>[
                  DropdownButtonFormField<TrayMenuTrigger>(
                    initialValue: service.menuTrigger.value,
                    decoration: const InputDecoration(
                      labelText: '菜单点击触发模式（menuTrigger）',
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                    items: const <DropdownMenuItem<TrayMenuTrigger>>[
                      DropdownMenuItem(
                        value: TrayMenuTrigger.rightClick,
                        child: Text('rightClick — 右键弹出菜单（跨平台默认）'),
                      ),
                      DropdownMenuItem(
                        value: TrayMenuTrigger.leftClick,
                        child: Text('leftClick — 左键弹出菜单'),
                      ),
                      DropdownMenuItem(
                        value: TrayMenuTrigger.anyClick,
                        child: Text('anyClick — 左键或右键均弹出（macOS 惯例）'),
                      ),
                      DropdownMenuItem(
                        value: TrayMenuTrigger.manual,
                        child: Text('manual — 仅手动调用 popUpContextMenu'),
                      ),
                    ],
                    onChanged: (TrayMenuTrigger? next) {
                      if (next != null) {
                        service.updateMenuTrigger(next);
                      }
                    },
                  ),
                  const SizedBox(height: 12),
                  DropdownButtonFormField<TrayImagePosition>(
                    initialValue: service.imagePosition.value,
                    decoration: const InputDecoration(
                      labelText: 'macOS 图标相对位置（imagePosition）',
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                    items: const <DropdownMenuItem<TrayImagePosition>>[
                      DropdownMenuItem(
                        value: TrayImagePosition.leading,
                        child: Text('leading — 图标在标题左侧'),
                      ),
                      DropdownMenuItem(
                        value: TrayImagePosition.trailing,
                        child: Text('trailing — 图标在标题右侧'),
                      ),
                      DropdownMenuItem(
                        value: TrayImagePosition.onlyImage,
                        child: Text('onlyImage — 仅显示图标'),
                      ),
                      DropdownMenuItem(
                        value: TrayImagePosition.onlyTitle,
                        child: Text('onlyTitle — 仅显示标题'),
                      ),
                    ],
                    onChanged: (TrayImagePosition? next) {
                      if (next != null) {
                        service.updateImagePosition(next);
                      }
                    },
                  ),
                ],
              );
            },
          ),
        ),
        const SizedBox(height: 14),
        SectionCard(
          title: '常用菜单交互与就地更新',
          subtitle: '无需重建整棵菜单即可实时修改单个菜单项的标题、勾选态或图标',
          icon: Icons.tune_rounded,
          child: SignalBuilder(
            builder: (BuildContext context) {
              final int count = service.syncCounter.value;
              final bool autoSync = service.autoSyncEnabled.value;
              final String mode = service.selectedMode.value;
              final String? feedback = service.menuFeedbackMessage.value;
              final bool isError = service.menuFeedbackIsError.value;

              return Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: <Widget>[
                  Wrap(
                    spacing: 10,
                    runSpacing: 10,
                    children: <Widget>[
                      FilledButton.icon(
                        onPressed: service.popUpContextMenu,
                        icon: const Icon(Icons.menu_open),
                        label: const Text('立即弹出菜单'),
                      ),
                      FilledButton.tonalIcon(
                        onPressed: service.triggerManualSync,
                        icon: const Icon(Icons.sync),
                        label: Text('同步计数 +1（当前：$count）'),
                      ),
                      OutlinedButton.icon(
                        onPressed: service.rebuildContextMenu,
                        icon: const Icon(Icons.refresh),
                        label: const Text('重置默认菜单'),
                      ),
                    ],
                  ),
                  const Divider(height: 24),
                  SwitchListTile(
                    contentPadding: EdgeInsets.zero,
                    title: const Text('后台自动同步（复选框菜单项）'),
                    subtitle: const Text('同步更新托盘菜单中 auto_sync 的勾选状态'),
                    value: autoSync,
                    onChanged: service.setAutoSync,
                  ),
                  const SizedBox(height: 8),
                  Text(
                    '性能模式单选组（perf_mode）：',
                    style: Theme.of(context).textTheme.bodyMedium?.copyWith(
                      fontWeight: FontWeight.w500,
                    ),
                  ),
                  const SizedBox(height: 8),
                  SegmentedButton<String>(
                    segments: const <ButtonSegment<String>>[
                      ButtonSegment<String>(value: 'eco', label: Text('节能模式')),
                      ButtonSegment<String>(
                        value: 'balanced',
                        label: Text('平衡模式'),
                      ),
                      ButtonSegment<String>(
                        value: 'turbo',
                        label: Text('高性能模式'),
                      ),
                    ],
                    selected: <String>{mode},
                    onSelectionChanged: (Set<String> selection) {
                      if (selection.isNotEmpty) {
                        service.selectPerformanceMode(selection.first);
                      }
                    },
                  ),
                  const Divider(height: 24),
                  Wrap(
                    spacing: 10,
                    runSpacing: 10,
                    crossAxisAlignment: WrapCrossAlignment.center,
                    children: <Widget>[
                      FilledButton.tonalIcon(
                        onPressed: service.pickLocalMenuItemIcon,
                        icon: const Icon(Icons.add_photo_alternate_outlined),
                        label: const Text('选择本地图片替换「星标收藏」图标'),
                      ),
                      OutlinedButton.icon(
                        onPressed: () {
                          AdaptiveRouter.of(
                            context,
                          ).pushNamed('/menu/structure');
                        },
                        icon: const Icon(Icons.account_tree_outlined),
                        label: const Text('查看当前菜单结构'),
                      ),
                    ],
                  ),
                  if (feedback != null) ...<Widget>[
                    const SizedBox(height: 12),
                    FeedbackBanner(
                      message: feedback,
                      isError: isError,
                      onDismiss: service.clearMenuFeedback,
                    ),
                  ],
                ],
              );
            },
          ),
        ),
      ],
    );
  }
}
