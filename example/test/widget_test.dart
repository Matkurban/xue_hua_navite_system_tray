import 'dart:ui';

import 'package:flutter_test/flutter_test.dart';
import 'package:signal_wire/signal_wire.dart';
import 'package:xue_hua_navite_system_tray_example/main.dart';

void main() {
  tearDown(() async {
    await Wire.resetAsync(clearPermanent: true);
  });

  testWidgets('Verify SystemTrayExampleApp renders refactored Chinese UI', (
    WidgetTester tester,
  ) async {
    tester.view.physicalSize = const Size(1280, 860);
    tester.view.devicePixelRatio = 1.0;
    addTearDown(tester.view.resetPhysicalSize);
    addTearDown(tester.view.resetDevicePixelRatio);

    await tester.pumpWidget(const SystemTrayExampleApp());
    await tester.pumpAndSettle();

    expect(find.text('雪花系统托盘演示'), findsOneWidget);
    expect(find.text('托盘生命周期'), findsOneWidget);
    expect(find.text('选择本地图片作为托盘图标'), findsOneWidget);
  });
}
