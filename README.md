# littleFE

一只住在圆屏里的随身小黑猫（也可以换成金渐层等毛色），靠主人每天运动保持活力。

硬件：微雪 ESP32-S3-Touch-AMOLED-1.75C（电池款）。注意不带 C 的 1.75 引脚不同，固件不通用。

![全部表情和预设毛色](docs/faces.png)

## 目录

| 路径 | 内容 |
|---|---|
| `core/` | 每日打卡规则、猫的自主行为和成长，纯 C，固件和网页共用；`pet.*` 是板子和手机的联动 |
| `face/` | 整屏猫脸：外貌、表情、动画，纯 C |
| `web/index.html` | 捏脸、时间快进和小屋网页，用浏览器直接打开 |
| `web/art/` | 像素小屋的背景图，由 `tools/room.py` 生成（需要 Pillow） |
| `tests/` | 测试 |
| `hardware/shell/` | 猫耳外壳：打印文件、模型源文件和说明（试装版） |
| `docs/overview.md` | 功能与预期汇总，先看这个 |
| `web/app.html` | 手机 App 的可点击原型，由 `web/build.sh` 生成 |
| `docs/flashing.md` | 刷机步骤和硬件检查 |
| `firmware/` | 板子上的程序；`release/` 里是可以直接刷的文件 |
| `android/` | 安卓 App 的外壳，`release/` 里是安装包；说明见 `docs/android.md` |
| `docs/design.md` | 功能设计和待办 |

## 在 Linux 上运行测试

```bash
make test
```

需要 `gcc` 和 `make`。小屋玩法的测试是 `make test-web`，需要 `node`。

改了 `face/`、`core/` 或 `web/` 之后重新生成网页：

```bash
pip install ziglang && ./web/build.sh
```
