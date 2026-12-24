# 刷机步骤和硬件检查（Linux）

> 固件 0.1，2026-12-24。**还没有在真板子上跑过**：已编译通过，在电脑模拟器里开机、画脸正常；屏幕、触摸、声音等要等你刷进去才能确认。

0.1 版能做的：显示会动的猫脸，摸、戳、摇有反应，开机自检。**还没有**打卡、自主行为和保存进度。

## 1. 先别刷，检查出厂状态

新板子有问题要趁能退换时发现。用**出厂自带的程序**看一遍：

- 外观和屏幕没有划痕、裂纹，屏幕没有亮点、暗线。
- 能开机，触摸有反应。
- 拔掉 USB 线，靠电池也能亮。

有问题先联系卖家，不要刷机。

## 2. 准备电脑（只做一次）

需要一根**能传数据的 USB-C 线**，有些充电线不行。下面以 Ubuntu / Debian 为例。

```bash
sudo apt install python3-venv
```

```bash
mkdir -p ~/littlefe && cd ~/littlefe && python3 -m venv tools && tools/bin/pip install esptool
```

允许自己的账号使用 USB 串口，执行后**注销再登录**才生效：

```bash
sudo usermod -aG dialout $USER
```

把固件 `littlefe-0.1.bin`（仓库的 `firmware/release/` 里）放进主目录下的 `littlefe` 文件夹，核对文件完整：

```bash
cd ~/littlefe && echo "51d4b3a88ef21add0211dcef80b97801d02dfc5bbdcdff9a8ce267ce8f2bc0d9  littlefe-0.1.bin" | sha256sum -c
```

看到 `OK`（中文系统显示"成功"）就对了。

## 3. 连上板子

插上 USB 线，开机，然后：

```bash
ls /dev/ttyACM*
```

应该看到 `/dev/ttyACM0`。如果是别的数字，后面的命令跟着改。

```bash
cd ~/littlefe && tools/bin/esptool --port /dev/ttyACM0 flash-id
```

正常会看到芯片是 `ESP32-S3`，闪存 `32MB`。

## 4. 备份出厂程序（建议做）

整片读出来，要几分钟到十几分钟，中途别拔线：

```bash
cd ~/littlefe && tools/bin/esptool --port /dev/ttyACM0 read-flash 0 0x2000000 factory-backup.bin
```

## 5. 刷入小猫

**这一步会覆盖出厂程序。**

```bash
cd ~/littlefe && tools/bin/esptool --port /dev/ttyACM0 --chip esp32s3 write-flash 0x0 littlefe-0.1.bin
```

看到 `Hash of data verified` 就是写成功了。约两秒后应出现猫脸，再过一秒左右响一声短音。没有自动重启的话，拔掉 USB，长按 PWR 键关机，再开机。

## 6. 看自检结果

```bash
cd ~/littlefe && tools/bin/python -m serial.tools.miniterm /dev/ttyACM0 115200
```

结果每 20 秒重复一次，等一会儿就能看到。按 `Ctrl` + `]` 退出。

| 名称 | 检查什么 | 正常时 |
|---|---|---|
| `flash` | 闪存 | 32 MB |
| `psram` | 内存 | 8 MB |
| `screen` | 屏幕 | 只能确认指令已送出，画面要用眼睛看 |
| `touch` | 触摸芯片 | OK |
| `motion` | 动作传感器 | 重力约 1 g（开机时板子要放稳） |
| `power` | 电源和电池 | `battery found`，有电量和电压 |
| `clock` | 时钟芯片 | OK |
| `sound` | 喇叭和麦克风 | 响声时的数值至少是安静时的 3 倍（周围要安静） |

两次结果之间，每 5 秒还有一行状态：帧率 `fps`、加速度 `accel`、电量 `battery`。

## 7. 亲手试一遍

- [ ] 猫脸完整、居中，边缘没有错位的线，颜色是黑脸、绿眼、金色额毛
- [ ] 手指按哪里，眼睛就看哪里（**方向反了请告诉我**）
- [ ] 来回抚摸：变成爱心眼
- [ ] 轻戳一下：叫疼的表情；连戳四下：生气
- [ ] 拿起来连续快速转动半秒以上：晕
- [ ] 按 BOOT 键：依次换 49 种表情，最后回到自动
- [ ] 开机时听到一声短音
- [ ] 60 秒不碰：屏幕变暗；一摸又变亮
- [ ] 拔掉 USB 线继续运行；插回去状态行出现 `charging`（充满后没有也正常）
- [ ] 眼睛转动顺滑，记下 `fps` 的数字

把**自检结果、`fps` 那一行和一张屏幕照片**发给我，我照着调。

## 出问题时

| 现象 | 怎么办 |
|---|---|
| 找不到 `/dev/ttyACM*` | 换一根数据线；不行就进下载模式：关机、拔线，**按住 BOOT 不放**插上 USB，再松开 |
| `Permission denied` | 第 2 步加权限后没有注销重新登录 |
| `port is busy` | 看日志的窗口还开着，先退出 |
| 刷到一半断开 | 不会弄坏板子，进下载模式重刷 |
| 黑屏但有日志 | 把日志发给我 |
| 板子异常发烫、电池鼓起 | 立刻拔线停用，不要继续充电 |

## 恢复出厂程序

用自己的备份：

```bash
cd ~/littlefe && tools/bin/esptool --port /dev/ttyACM0 --chip esp32s3 write-flash 0x0 factory-backup.bin
```

没有备份的话，用[微雪官方的出厂固件](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C/tree/main/firmware)，刷法一样，换成下载的文件名。

## 给开发用：自己编译

用 ESP-IDF v5.5，不需要另外下载组件：

```bash
cd firmware && idf.py build
```

`firmware/components/` 里的两个声音芯片驱动来自乐鑫 esp-bsp（Apache-2.0），许可证在各自文件夹里。
