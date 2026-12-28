# littleFE

养在微雪 ESP32-S3-Touch-AMOLED-1.75C（电池版）上的电子猫，督促主人每天运动，手机 App 和它联动。和主人用中文交流。

先读 `docs/overview.md`（功能和预期）。规则细节在 `docs/design.md`，刷机在 `docs/flashing.md`，安卓在 `docs/android.md`。

## 已经定下的，不要改回去

- 整个圆屏就是猫脸，不画耳朵；耳朵由 3D 打印的外壳提供（`hardware/shell/`，试装版，还没打印过）。
- 板子上是圆润的扁平画风，网页和 App 的小屋是像素风。猫一直是猫，不做人形。
- 每天 6000 步加一项运动算打卡；漏打卡它会离家出走，但一定能找回来。成长只解锁配饰和功能，不改变长相。
- 猫只有一只，归板子管，手机是它的另一个活动空间（`core/pet.h`）。
- 手机先做安卓（一加 12），以后再做 iPhone。
- 搁置中，主人没提就不做：叫声（`voice` 分支）、逛街（`shop`）、探险（`trek`）。

## 代码

- `core/`、`face/` 是纯 C，固件、网页和测试共用。改了就跑 `make test` 和 `make test-web`。
- `web/app.html`、`web/index.html` 是 `web/build.sh` 生成的，改 `web/app-page.html`、`app.js`、`link.js`、`house.js` 等源文件。需要 zig：`pip install ziglang`。
- 安卓外壳直接打包 `web/app.html`：`cd android && ./gradlew assembleDebug testDebugUnitTest lintDebug`。
- 固件用 ESP-IDF v5.5：`cd firmware && idf.py build`。只刷现成的文件用不着装它。

## 现在的状态（2026-12-28）

`android` 分支最新，包含联动、App 和固件，还没并入 `main`。固件 0.3 和 App 0.1 **都没在真机上跑过**，之前只有模拟器和电脑上的测试。板子和手机现在已到手，接下来是真机验证。

### 手机（`adb`）

1. `bash tools/phone-test.sh android/release/littlefe-android-0.1.apk`：安装、逐页截图、收日志。脚本中途会等人按回车。
2. 看有没有白屏、崩溃、被状态栏挡住、卡顿；再试同步步数和提醒。
3. 调试包的页面可以在电脑 Chrome 的 `chrome://inspect` 里检查。

### 板子（USB 串口）

1. **先别刷**：让主人用出厂程序确认屏幕、触摸、电池正常。
2. **刷之前先备份整片闪存**，并征得主人同意，刷机会覆盖出厂程序。命令在 `docs/flashing.md`。
3. 刷 `firmware/release/littlefe-0.3.bin`，看自检结果。
4. 还没核对过、最可能要改的：
   - 动作传感器的朝向：`firmware/main/main.c` 的 `to_screen()` 现在什么都没换。平放、顶边朝上、右侧朝上各记一次 `accel` 再改。要得到 x 向右、y 向顶边、z 朝屏幕外。
   - 触摸方向、屏幕颜色和偏移、帧率。
   - 蓝牙（`firmware/main/ble.c`）只编译过，从没真正连接过。

### 两边一起

按 `docs/flashing.md` 第 8 步的清单：允许连接、换毛色、叫猫过来、甩板子、摇回去、断线两分钟自己回家、重启后猫还在。甩板子的延迟记下来。

## 注意

- 电脑上可能接着别的板子。刷机前用 `flash-id` 确认是 ESP32-S3、32 MB 闪存，端口对得上再写。
- `android/debug.keystore` 只是测试签名，不要换，换了就得卸载重装、丢掉手机上的数据。
- 公开发布前要换掉小屋里的 DIMOO 玩偶，猫的样子也要和罗小黑拉开距离。
