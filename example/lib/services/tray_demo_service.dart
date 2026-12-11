import 'dart:async';
import 'dart:io';
import 'dart:typed_data';
import 'dart:ui' as ui;

import 'package:material_ui/material_ui.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_file_operations/xue_hua_file_operations.dart';
import 'package:xue_hua_navite_system_tray/xue_hua_navite_system_tray.dart';

/// 本地图标应用模式。
enum LocalIconApplyMode {
  /// 通过本地文件路径（TrayIconSource.file）加载。
  file,

  /// 通过内存字节（TrayIconSource.bytes）加载。
  bytes,
}

/// 全局系统托盘演示服务，托管全部插件状态、文件选择结果与实时事件流。
class TrayDemoService extends WireService {
  final XueHuaNaviteSystemTray _tray = XueHuaNaviteSystemTray.instance;
  final XueHuaFileOperations _fileOps = XueHuaFileOperations.instance;

  StreamSubscription<TrayEvent>? _eventSubscription;
  Timer? _liveMonitorTimer;

  late final FlutterSignal<bool> isTrayInitialized;
  late final FlutterSignal<bool> isTrayVisible;
  late final FlutterSignal<bool> isDockVisible;
  late final FlutterSignal<bool> isMainWindowVisible;
  late final FlutterSignal<TrayCapabilities?> capabilities;
  late final FlutterSignal<TrayBounds?> lastBounds;

  late final FlutterSignal<String> inlineTitle;
  late final FlutterSignal<String> toolTip;
  late final FlutterSignal<bool> liveMetricsEnabled;

  late final FlutterSignal<TrayMenuTrigger> menuTrigger;
  late final FlutterSignal<TrayImagePosition> imagePosition;
  late final FlutterSignal<bool> autoSyncEnabled;
  late final FlutterSignal<String> selectedMode;
  late final FlutterSignal<int> syncCounter;
  late final ListSignal<TrayMenuItem> currentMenuItems;

  late final FlutterSignal<PlatformFile?> pickedIconFile;
  late final FlutterSignal<LocalIconApplyMode> pickedIconApplyMode;
  late final FlutterSignal<String?> trayFeedbackMessage;
  late final FlutterSignal<bool> trayFeedbackIsError;

  late final FlutterSignal<PlatformFile?> menuCustomIconFile;
  late final FlutterSignal<String?> menuFeedbackMessage;
  late final FlutterSignal<bool> menuFeedbackIsError;

  late final FlutterSignal<String> notifTitle;
  late final FlutterSignal<String> notifBody;
  late final FlutterSignal<TrayNotificationIconType> notifIconType;
  late final FlutterSignal<bool> notifPlaySound;
  late final FlutterSignal<String?> lastNotifResult;

  late final ListSignal<String> eventLogs;
  late final FlutterComputed<String> trayStatusLabel;
  late final FlutterComputed<int> eventCount;

  @override
  void onInit() {
    super.onInit();

    isTrayInitialized = createSignal<bool>(false);
    isTrayVisible = createSignal<bool>(true);
    isDockVisible = createSignal<bool>(true);
    isMainWindowVisible = createSignal<bool>(true);
    capabilities = createSignal<TrayCapabilities?>(null);
    lastBounds = createSignal<TrayBounds?>(null);

    inlineTitle = createSignal<String>('XueHua');
    toolTip = createSignal<String>('雪花原生系统托盘 • 运行中');
    liveMetricsEnabled = createSignal<bool>(false);

    menuTrigger = createSignal<TrayMenuTrigger>(TrayMenuTrigger.rightClick);
    imagePosition = createSignal<TrayImagePosition>(TrayImagePosition.leading);
    autoSyncEnabled = createSignal<bool>(true);
    selectedMode = createSignal<String>('balanced');
    syncCounter = createSignal<int>(0);
    currentMenuItems = createListSignal<TrayMenuItem>(<TrayMenuItem>[]);

    pickedIconFile = createSignal<PlatformFile?>(null);
    pickedIconApplyMode = createSignal<LocalIconApplyMode>(
      LocalIconApplyMode.file,
    );
    trayFeedbackMessage = createSignal<String?>(null);
    trayFeedbackIsError = createSignal<bool>(false);

    menuCustomIconFile = createSignal<PlatformFile?>(null);
    menuFeedbackMessage = createSignal<String?>(null);
    menuFeedbackIsError = createSignal<bool>(false);

    notifTitle = createSignal<String>('雪花系统托盘');
    notifBody = createSignal<String>('后台工作区数据同步已完成。');
    notifIconType = createSignal<TrayNotificationIconType>(
      TrayNotificationIconType.info,
    );
    notifPlaySound = createSignal<bool>(true);
    lastNotifResult = createSignal<String?>(null);

    eventLogs = createListSignal<String>(<String>[]);

    trayStatusLabel = createComputed<String>(() {
      if (!isTrayInitialized.value) {
        return '未初始化';
      }
      return isTrayVisible.value ? '运行中' : '已隐藏';
    });
    eventCount = createComputed<int>(() => eventLogs.length);

    _eventSubscription = _tray.events.listen(_handleTrayEvent);
    autoDispose(() {
      _eventSubscription?.cancel();
      _eventSubscription = null;
    });
    autoDispose(() {
      _liveMonitorTimer?.cancel();
      _liveMonitorTimer = null;
    });

    unawaited(initializeTray());
  }

  TrayIconSource defaultPlatformIcon() {
    if (Platform.isMacOS) {
      return const TrayIconSource.system('sparkles', isTemplate: true);
    }
    if (Platform.isWindows) {
      return const TrayIconSource.system('application');
    }
    return const TrayIconSource.system('applications-system');
  }

  List<TrayMenuItem> buildDefaultContextMenu() {
    final PlatformFile? customIcon = menuCustomIconFile.value;
    TrayIconSource favoriteIcon = const TrayIconSource.asset(
      'assets/icons/menu_star.png',
      isTemplate: false,
      iconSize: 16.0,
    );
    if (customIcon != null) {
      if (customIcon.bytes != null) {
        favoriteIcon = TrayIconSource.bytes(
          customIcon.bytes!,
          isTemplate: false,
          iconSize: 16.0,
        );
      } else if (customIcon.path != null) {
        favoriteIcon = TrayIconSource.file(
          customIcon.path!,
          isTemplate: false,
          iconSize: 16.0,
        );
      }
    }

    return <TrayMenuItem>[
      const TrayMenuItem.header(id: 'header_workspace', label: '雪花工作区'),
      TrayMenuItem.action(
        id: 'show_window',
        label: '显示主窗口',
        toolTip: '恢复并聚焦应用主窗口',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('macwindow', isTemplate: true)
            : Platform.isWindows
            ? const TrayIconSource.system('application')
            : null,
        shortcut: const TrayMenuShortcut('o', meta: true),
        onTap: () => unawaited(showMainWindow()),
      ),
      TrayMenuItem.action(
        id: 'hide_window',
        label: '最小化到托盘',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('eye.slash', isTemplate: true)
            : null,
        shortcut: const TrayMenuShortcut('h', meta: true),
        onTap: () => unawaited(hideMainWindow()),
      ),
      const TrayMenuItem.separator(),
      TrayMenuItem.action(
        id: 'asset_star_favorite',
        label: '星标收藏（自定义图标）',
        toolTip: '默认使用 menu_star.png，也可替换为本地图片',
        icon: favoriteIcon,
        shortcut: const TrayMenuShortcut('f', meta: true),
        onTap: () => appendLog('菜单点击：星标收藏（asset_star_favorite）'),
      ),
      TrayMenuItem.action(
        id: 'asset_open_folder',
        label: '打开工作目录（Asset 图标）',
        toolTip: '使用内置资源 menu_folder.png',
        icon: const TrayIconSource.asset(
          'assets/icons/menu_folder.png',
          isTemplate: false,
          iconSize: 16.0,
        ),
        shortcut: const TrayMenuShortcut('d', meta: true),
        onTap: () => appendLog('菜单点击：打开工作目录（asset_open_folder）'),
      ),
      const TrayMenuItem.separator(),
      TrayMenuItem.action(
        id: 'sync_now',
        label: '立即同步（${syncCounter.value}）',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('arrow.clockwise', isTemplate: true)
            : Platform.isWindows
            ? const TrayIconSource.system('info')
            : null,
        shortcut: const TrayMenuShortcut('r', meta: true),
        onTap: () => unawaited(triggerManualSync()),
      ),
      TrayMenuItem.checkbox(
        id: 'auto_sync',
        label: '后台自动同步',
        checked: autoSyncEnabled.value,
        onChanged: (bool checked) {
          autoSyncEnabled.value = checked;
          _syncLocalMenuState();
          appendLog('复选框切换：后台自动同步 = ${checked ? "开启" : "关闭"}');
        },
      ),
      TrayMenuItem.submenu(
        id: 'submenu_mode',
        label: '性能模式',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('speedometer', isTemplate: true)
            : null,
        children: <TrayMenuItem>[
          TrayMenuItem.radio(
            id: 'mode_eco',
            groupId: 'perf_mode',
            label: '节能模式（低功耗）',
            checked: selectedMode.value == 'eco',
            onTap: () => _onRadioModeSelected('eco'),
          ),
          TrayMenuItem.radio(
            id: 'mode_balanced',
            groupId: 'perf_mode',
            label: '平衡模式',
            checked: selectedMode.value == 'balanced',
            onTap: () => _onRadioModeSelected('balanced'),
          ),
          TrayMenuItem.radio(
            id: 'mode_turbo',
            groupId: 'perf_mode',
            label: '高性能模式',
            checked: selectedMode.value == 'turbo',
            onTap: () => _onRadioModeSelected('turbo'),
          ),
        ],
      ),
      const TrayMenuItem.separator(),
      TrayMenuItem.action(
        id: 'send_notification',
        label: '发送测试通知',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('bell', isTemplate: true)
            : Platform.isWindows
            ? const TrayIconSource.system('warning')
            : null,
        onTap: () => unawaited(sendNotification()),
      ),
      const TrayMenuItem.separator(),
      TrayMenuItem.action(
        id: 'destroy_tray',
        label: '销毁系统托盘',
        icon: Platform.isMacOS
            ? const TrayIconSource.system('trash', isTemplate: true)
            : Platform.isWindows
            ? const TrayIconSource.system('error')
            : null,
        shortcut: const TrayMenuShortcut('q', meta: true, shift: true),
        onTap: () => unawaited(destroyTray()),
      ),
    ];
  }

  void _syncLocalMenuState() {
    currentMenuItems.value = buildDefaultContextMenu();
  }

  void appendLog(String message) {
    final String time = DateTime.now().toIso8601String().substring(11, 19);
    eventLogs.insert(0, '[$time] $message');
    if (eventLogs.length > 100) {
      eventLogs.removeLast();
    }
  }

  void clearLogs() {
    eventLogs.clear();
  }

  void _handleTrayEvent(TrayEvent event) {
    final StringBuffer buf = StringBuffer(
      '原生事件：${event.type.name}（按键=${event.mouseButton.name}）',
    );
    if (event.menuItemId != null) {
      buf.write(' | 菜单项=${event.menuItemId}');
    }
    if (event.checked != null) {
      buf.write(' | 选中=${event.checked}');
    }
    appendLog(buf.toString());

    if (event.bounds != null) {
      lastBounds.value = event.bounds;
    }

    if (event.type == TrayEventType.leftDoubleClick) {
      unawaited(showMainWindow());
    }
  }

  Future<void> initializeTray() async {
    try {
      final TrayCapabilities caps = await _tray.getCapabilities();
      final List<TrayMenuItem> menu = buildDefaultContextMenu();
      final bool ok = await _tray.initSystemTray(
        TrayConfig(
          icon: defaultPlatformIcon(),
          title: inlineTitle.value,
          toolTip: toolTip.value,
          visible: isTrayVisible.value,
          menuTrigger: menuTrigger.value,
          imagePosition: imagePosition.value,
          menuItems: menu,
        ),
      );
      final TrayBounds? bounds = await _tray.getBounds();
      final bool winVisible = await _tray.isMainWindowVisible();

      capabilities.value = caps;
      isTrayInitialized.value = ok;
      lastBounds.value = bounds;
      isMainWindowVisible.value = winVisible;
      currentMenuItems.value = menu;
      appendLog('托盘已初始化（后端：${caps.backendName}）');
    } catch (e) {
      appendLog('初始化失败：$e');
    }
  }

  Future<void> toggleTrayVisible() async {
    final bool next = !isTrayVisible.value;
    await _tray.setVisible(next);
    isTrayVisible.value = next;
    appendLog('切换托盘可见性：${next ? "显示" : "隐藏"}');
  }

  Future<void> destroyTray() async {
    await toggleLiveMetrics(false);
    await _tray.destroy();
    isTrayInitialized.value = false;
    appendLog('已销毁系统托盘');
  }

  Future<void> applySystemDefaultIcon() async {
    await _tray.setIcon(defaultPlatformIcon());
    _setTrayFeedback('已切换为当前平台默认系统图标');
    appendLog('切换托盘图标：系统默认图标');
  }

  Future<void> applySystemAlertIcon() async {
    final TrayIconSource icon = Platform.isMacOS
        ? const TrayIconSource.system('bolt.fill', isTemplate: true)
        : Platform.isWindows
        ? const TrayIconSource.system('warning')
        : const TrayIconSource.system('dialog-warning');
    await _tray.setIcon(icon);
    _setTrayFeedback('已切换为系统警示/闪电图标');
    appendLog('切换托盘图标：系统警示图标');
  }

  Future<void> applyAssetLogoIcon() async {
    await _tray.setIcon(
      const TrayIconSource.asset(
        'assets/icons/tray_logo.png',
        isTemplate: false,
        iconSize: 18.0,
      ),
    );
    _setTrayFeedback('已切换为内置 Asset 图标（tray_logo.png）');
    appendLog('切换托盘图标：内置 Asset（tray_logo.png）');
  }

  Future<void> applyGeneratedBadgeIcon(Color color, String badgeText) async {
    final ui.PictureRecorder recorder = ui.PictureRecorder();
    final Canvas canvas = Canvas(recorder);
    const double size = 36.0;

    final Paint bgPaint = Paint()
      ..color = color
      ..isAntiAlias = true;
    canvas.drawRRect(
      RRect.fromRectAndRadius(
        const Rect.fromLTWH(2, 2, size - 4, size - 4),
        const Radius.circular(10),
      ),
      bgPaint,
    );

    final TextPainter tp = TextPainter(
      text: TextSpan(
        text: badgeText,
        style: const TextStyle(
          color: Colors.white,
          fontSize: 16,
          fontWeight: FontWeight.bold,
        ),
      ),
      textDirection: TextDirection.ltr,
    )..layout();
    tp.paint(canvas, Offset((size - tp.width) / 2, (size - tp.height) / 2));

    final ui.Image img = await recorder.endRecording().toImage(
      size.toInt(),
      size.toInt(),
    );
    final ByteData? pngBytes = await img.toByteData(
      format: ui.ImageByteFormat.png,
    );
    if (pngBytes != null) {
      await _tray.setIcon(
        TrayIconSource.bytes(
          pngBytes.buffer.asUint8List(),
          isTemplate: false,
          iconSize: 18.0,
        ),
      );
      _setTrayFeedback('已应用内存绘制角标图标（$badgeText）');
      appendLog('切换托盘图标：内存绘制 PNG 角标（$badgeText）');
    }
  }

  Future<void> pickLocalTrayIconFile() async {
    try {
      final PlatformFile? file = await _fileOps.pickFile(
        type: FileType.image,
        withData: true,
        dialogTitle: '选择托盘图标',
      );
      if (file == null) {
        _setTrayFeedback('已取消选择本地图片');
        return;
      }
      pickedIconFile.value = file;
      _setTrayFeedback('已选中本地图片：${file.name}（${formatFileSize(file.size)}）');
      appendLog('选择本地托盘图标：${file.name}（${formatFileSize(file.size)}）');
    } on FileOperationsException catch (e) {
      _setTrayFeedback('选择文件失败（${e.code.name}）：${e.message}', isError: true);
      appendLog('选择本地图标异常：${e.code.name} - ${e.message}');
    } catch (e) {
      _setTrayFeedback('选择文件失败：$e', isError: true);
      appendLog('选择本地图标异常：$e');
    }
  }

  Future<void> applyPickedIcon(LocalIconApplyMode mode) async {
    final PlatformFile? file = pickedIconFile.value;
    if (file == null) {
      _setTrayFeedback('请先选择一张本地图片', isError: true);
      return;
    }

    pickedIconApplyMode.value = mode;

    if (mode == LocalIconApplyMode.file) {
      final String? path = file.path;
      if (path == null || path.isEmpty) {
        _setTrayFeedback('当前文件缺少本地路径，请改用内存字节模式', isError: true);
        return;
      }
      await _tray.setIcon(
        TrayIconSource.file(path, isTemplate: false, iconSize: 18.0),
      );
      _setTrayFeedback('已通过文件路径（TrayIconSource.file）应用：${file.name}');
      appendLog('应用本地图标（file 路径）：$path');
    } else {
      final Uint8List? bytes = file.bytes;
      if (bytes == null || bytes.isEmpty) {
        _setTrayFeedback('当前文件未加载字节数据，请重新选择图片', isError: true);
        return;
      }
      await _tray.setIcon(
        TrayIconSource.bytes(bytes, isTemplate: false, iconSize: 18.0),
      );
      _setTrayFeedback(
        '已通过内存字节（TrayIconSource.bytes）应用：${file.name}（${formatFileSize(bytes.length)}）',
      );
      appendLog('应用本地图标（bytes 内存字节）：${file.name}');
    }
  }

  void clearTrayFeedback() {
    trayFeedbackMessage.value = null;
  }

  void _setTrayFeedback(String message, {bool isError = false}) {
    trayFeedbackIsError.value = isError;
    trayFeedbackMessage.value = message;
  }

  Future<void> updateInlineTitle(String title) async {
    inlineTitle.value = title;
    await _tray.setTitle(title);
    appendLog('更新行内标题："$title"');
  }

  Future<void> updateToolTip(String tip) async {
    toolTip.value = tip;
    await _tray.setToolTip(tip);
    appendLog('更新悬停提示："$tip"');
  }

  Future<void> toggleLiveMetrics(bool enabled) async {
    _liveMonitorTimer?.cancel();
    _liveMonitorTimer = null;
    liveMetricsEnabled.value = enabled;

    if (enabled) {
      int tick = 0;
      _liveMonitorTimer = Timer.periodic(const Duration(seconds: 1), (_) async {
        tick++;
        final int cpu = 18 + (tick * 7) % 45;
        await _tray.setTitle('CPU $cpu%');
      });
      appendLog('已开启 1 秒动态状态栏标题演示');
    } else {
      await _tray.setTitle(inlineTitle.value);
      appendLog('已关闭动态状态栏标题演示');
    }
  }

  Future<void> updateMenuTrigger(TrayMenuTrigger trigger) async {
    menuTrigger.value = trigger;
    await _tray.setMenuTrigger(trigger, imagePosition: imagePosition.value);
    appendLog('更新菜单触发模式：${trigger.name}');
  }

  Future<void> updateImagePosition(TrayImagePosition position) async {
    imagePosition.value = position;
    await _tray.setMenuTrigger(menuTrigger.value, imagePosition: position);
    appendLog('更新 macOS 图标位置：${position.name}');
  }

  Future<void> popUpContextMenu() async {
    await _tray.popUpContextMenu();
    appendLog('已调用 popUpContextMenu() 弹出菜单');
  }

  Future<void> rebuildContextMenu() async {
    final List<TrayMenuItem> items = buildDefaultContextMenu();
    await _tray.setContextMenu(items);
    currentMenuItems.value = items;
    appendLog('已重新构建完整托盘菜单');
  }

  Future<void> triggerManualSync() async {
    syncCounter.value = syncCounter.value + 1;
    final String nextLabel = '立即同步（${syncCounter.value}）';
    await _tray.updateMenuItem('sync_now', label: nextLabel);
    _syncLocalMenuState();
    appendLog('就地更新菜单项 sync_now：$nextLabel');
  }

  Future<void> setAutoSync(bool enabled) async {
    autoSyncEnabled.value = enabled;
    await _tray.updateMenuItem('auto_sync', checked: enabled);
    _syncLocalMenuState();
    appendLog('就地更新复选框 auto_sync = ${enabled ? "开启" : "关闭"}');
  }

  Future<void> selectPerformanceMode(String mode) async {
    selectedMode.value = mode;
    final String itemId = 'mode_$mode';
    await _tray.updateMenuItem(itemId, checked: true);
    _syncLocalMenuState();
    appendLog('就地切换单选性能模式：$mode');
  }

  void _onRadioModeSelected(String mode) {
    selectedMode.value = mode;
    _syncLocalMenuState();
    appendLog('菜单单选回调：性能模式 = $mode');
  }

  Future<void> pickLocalMenuItemIcon() async {
    try {
      final PlatformFile? file = await _fileOps.pickFile(
        type: FileType.image,
        withData: true,
        dialogTitle: '选择菜单项图标',
      );
      if (file == null) {
        _setMenuFeedback('已取消选择菜单项图标');
        return;
      }

      menuCustomIconFile.value = file;
      final TrayIconSource source = file.bytes != null
          ? TrayIconSource.bytes(
              file.bytes!,
              isTemplate: false,
              iconSize: 16.0,
            )
          : TrayIconSource.file(file.path!, isTemplate: false, iconSize: 16.0);

      await _tray.updateMenuItem('asset_star_favorite', icon: source);
      _syncLocalMenuState();
      _setMenuFeedback('已将「星标收藏」菜单项图标更新为：${file.name}');
      appendLog('使用本地图片更新菜单项图标：${file.name}');
    } on FileOperationsException catch (e) {
      _setMenuFeedback('选择菜单图标失败（${e.code.name}）：${e.message}', isError: true);
      appendLog('选择菜单图标异常：${e.code.name} - ${e.message}');
    } catch (e) {
      _setMenuFeedback('选择菜单图标失败：$e', isError: true);
      appendLog('选择菜单图标异常：$e');
    }
  }

  void clearMenuFeedback() {
    menuFeedbackMessage.value = null;
  }

  void _setMenuFeedback(String message, {bool isError = false}) {
    menuFeedbackIsError.value = isError;
    menuFeedbackMessage.value = message;
  }

  Future<void> hideMainWindow() async {
    await _tray.hideMainWindow();
    isMainWindowVisible.value = false;
    appendLog('已隐藏主窗口（可从托盘菜单点击「显示主窗口」恢复）');
  }

  Future<void> showMainWindow() async {
    await _tray.showMainWindow(focus: true);
    isMainWindowVisible.value = true;
    appendLog('已恢复并聚焦主窗口');
  }

  Future<void> checkMainWindowVisible() async {
    final bool visible = await _tray.isMainWindowVisible();
    isMainWindowVisible.value = visible;
    appendLog('检测主窗口可见状态：${visible ? "可见" : "已隐藏"}');
  }

  Future<void> setDockIconVisible(bool visible) async {
    await _tray.setDockIconVisible(visible);
    isDockVisible.value = visible;
    appendLog('设置 macOS Dock 图标：${visible ? "显示" : "隐藏"}');
  }

  Future<void> sendNotification({String? title, String? message}) async {
    final String effectiveTitle = title ?? notifTitle.value;
    final String effectiveMessage = message ?? notifBody.value;
    notifTitle.value = effectiveTitle;
    notifBody.value = effectiveMessage;

    final bool sent = await _tray.showNotification(
      TrayNotification(
        title: effectiveTitle,
        message: effectiveMessage,
        iconType: notifIconType.value,
        playSound: notifPlaySound.value,
      ),
    );
    lastNotifResult.value = sent ? '发送成功（true）' : '发送失败或未获授权（false）';
    appendLog('发送系统通知结果：$sent');
  }

  Future<void> refreshBounds() async {
    final TrayBounds? bounds = await _tray.getBounds();
    lastBounds.value = bounds;
    appendLog('查询托盘屏幕坐标：${bounds ?? "当前平台/后端不支持"}');
  }

  String formatFileSize(int bytes) {
    if (bytes < 1024) {
      return '$bytes B';
    }
    if (bytes < 1024 * 1024) {
      return '${(bytes / 1024).toStringAsFixed(1)} KB';
    }
    return '${(bytes / (1024 * 1024)).toStringAsFixed(2)} MB';
  }
}
