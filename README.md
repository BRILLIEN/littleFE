# littleFE

一只住在圆屏里的随身金渐层，靠主人每天运动保持活力。

硬件：微雪 ESP32-S3-Touch-AMOLED-1.75C（电池款）。注意不带 C 的 1.75 引脚不同，固件不通用。

![整屏猫脸概念稿](docs/face-concept.png)

## 目录

| 路径 | 内容 |
|---|---|
| `core/` | 每日打卡规则，纯 C，固件和模拟器共用 |
| `tests/` | 规则测试 |
| `docs/design.md` | 功能设计和待办 |

## 在 Linux 上运行测试

```bash
make test
```

需要 `gcc` 和 `make`。
