import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_adaptive_sliding_layout/xue_hua_adaptive_sliding_layout.dart';
import 'package:xue_hua_navite_system_tray/xue_hua_navite_system_tray.dart';

import '../../services/tray_demo_service.dart';
import '../../widgets/info_chip.dart';
import '../../widgets/section_card.dart';

/// 二级详情页：实时展示当前系统托盘菜单的层级结构、类型、快捷键与勾选状态。
class MenuStructurePage extends StatelessWidget {
  const MenuStructurePage({super.key});

  @override
  Widget build(BuildContext context) {
    final TrayDemoService service = Wire.find<TrayDemoService>();
    final bool inTwoPane = AdaptivePaneScope.maybeOf(context) != null;

    return Scaffold(
      appBar: AppBar(
        automaticallyImplyLeading: !inTwoPane,
        title: const Text('当前菜单结构'),
        actions: <Widget>[
          if (inTwoPane)
            IconButton(
              onPressed: () => AdaptiveRouter.of(context).maybePop(),
              icon: const Icon(Icons.close),
              tooltip: '关闭详情栏',
            ),
        ],
      ),
      body: SignalBuilder(
        builder: (BuildContext context) {
          final List<TrayMenuItem> items = service.currentMenuItems.value;
          return ListView(
            padding: const EdgeInsets.all(16),
            children: <Widget>[
              SectionCard(
                title: '托盘菜单树（共 ${items.length} 项）',
                subtitle: '左侧页面或原生菜单中的任何修改都会实时同步到此视图',
                icon: Icons.account_tree_outlined,
                child: Column(
                  children: items
                      .map((TrayMenuItem item) => _MenuItemNode(item: item))
                      .toList(),
                ),
              ),
            ],
          );
        },
      ),
    );
  }
}

class _MenuItemNode extends StatelessWidget {
  const _MenuItemNode({required this.item, this.depth = 0});

  final TrayMenuItem item;
  final int depth;

  @override
  Widget build(BuildContext context) {
    final ColorScheme colors = Theme.of(context).colorScheme;

    if (item.type == TrayMenuItemType.separator) {
      return Padding(
        padding: EdgeInsets.only(left: depth * 20.0, top: 4, bottom: 4),
        child: const Divider(height: 1),
      );
    }

    return Padding(
      padding: EdgeInsets.only(left: depth * 20.0, bottom: 8),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: <Widget>[
          Container(
            padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 10),
            decoration: BoxDecoration(
              color: colors.surface,
              borderRadius: BorderRadius.circular(10),
              border: Border.all(
                color: colors.outlineVariant.withValues(alpha: 0.7),
              ),
            ),
            child: Row(
              children: <Widget>[
                Expanded(
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.start,
                    children: <Widget>[
                      Text(
                        item.label,
                        style: Theme.of(context).textTheme.bodyMedium?.copyWith(
                          fontWeight: item.type == TrayMenuItemType.header
                              ? FontWeight.w700
                              : FontWeight.w500,
                        ),
                      ),
                      const SizedBox(height: 4),
                      Wrap(
                        spacing: 6,
                        runSpacing: 6,
                        children: <Widget>[
                          InfoChip(
                            label: 'id: ${item.id}',
                            icon: Icons.tag,
                            active: false,
                          ),
                          InfoChip(
                            label: item.type.name,
                            icon: Icons.category_outlined,
                            active: item.type != TrayMenuItemType.header,
                          ),
                          if (item.shortcut != null)
                            InfoChip(
                              label: item.shortcut!.toDisplayLabel(),
                              icon: Icons.keyboard_outlined,
                              active: false,
                            ),
                          if (item.type == TrayMenuItemType.checkbox ||
                              item.type == TrayMenuItemType.radio)
                            InfoChip(
                              label: item.checked ? '已选中' : '未选中',
                              icon: item.checked
                                  ? Icons.check_box_outlined
                                  : Icons.check_box_outline_blank,
                              active: item.checked,
                            ),
                        ],
                      ),
                    ],
                  ),
                ),
              ],
            ),
          ),
          if (item.children.isNotEmpty) ...<Widget>[
            const SizedBox(height: 8),
            ...item.children.map(
              (TrayMenuItem child) =>
                  _MenuItemNode(item: child, depth: depth + 1),
            ),
          ],
        ],
      ),
    );
  }
}
