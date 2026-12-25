#!/bin/bash
# 把安卓 App 装到用数据线连着的手机上，逐页截图、收集日志，打成一个 phone-test.tar.gz。
# 只读取这个 App 自己的日志和画面，不碰手机里的其他内容。
# 用法：bash phone-test.sh littlefe-android-0.1.apk
APK=${1:-littlefe-android-0.1.apk}; APP=fe.little.app; OUT=phone-test
die() { echo "停下了：$*"; exit 1; }
command -v adb >/dev/null || die "没有 adb，先运行 sudo apt install adb"
[ -f "$APK" ] || die "找不到 $APK，把它和脚本放在同一个文件夹"
state=$(adb get-state 2>&1)
case $state in
  device) ;;
  *unauthorized*) die "看手机屏幕，点允许 USB 调试，再运行一次" ;;
  *more\ than\ one*) die "连着不止一台设备，只留这台手机" ;;
  *) die "没看到手机：换根能传数据的线，确认打开了 USB 调试（$state）" ;;
esac
mkdir -p $OUT && rm -f $OUT/*.png $OUT/*.txt
{ for k in ro.product.model ro.build.version.release ro.build.version.sdk ro.build.display.id; do echo "$k=$(adb shell getprop $k | tr -d '\r')"; done
  adb shell wm size; adb shell wm density; adb shell dumpsys package com.google.android.webview com.android.webview 2>/dev/null | grep -m2 versionName; } > $OUT/device.txt
cat $OUT/device.txt
echo "安装中，手机上如果弹出提示请点允许"
adb install -r "$APK" 2>&1 | tee $OUT/install.txt | tail -1
grep -q Success $OUT/install.txt || die "没装上，把上面这行发给我"
adb shell am force-stop $APP
adb shell am start -W -n $APP/.MainActivity | tee $OUT/start.txt | grep -E "Status|TotalTime"
sleep 6
shot() { adb exec-out screencap -p > "$OUT/$1.png"; echo "截图 $1"; }
# 从界面信息里找到底部标签的位置再点
tap() {
  adb shell uiautomator dump /sdcard/littlefe-ui.xml >/dev/null 2>&1
  b=$(adb exec-out cat /sdcard/littlefe-ui.xml 2>/dev/null | grep -oE "(text|content-desc)=\"$1\"[^>]*bounds=\"[^\"]*\"" | tail -1 | grep -oE '[0-9]+' | tail -4 | tr '\n' ' ')
  set -- $b; [ $# = 4 ] || return 1
  adb shell input tap $((($1 + $3) / 2)) $((($2 + $4) / 2)); sleep 2
}
shot 1-house
i=2; for t in 运动 捏脸 成长 我的; do if tap $t; then shot $i-tab; else echo "没找到标签 $t，请手动点到这一页，再按回车"; read -r _; shot $i-tab; fi; i=$((i + 1)); done
adb shell rm -f /sdcard/littlefe-ui.xml
echo
echo "现在请在手机上试两分钟：运动页点同步并允许权限、小屋里玩逗猫棒、返回键。试完按回车。"
read -r _
shot 6-after
pid=$(adb shell pidof $APP | tr -d '\r')
if [ -n "$pid" ]; then adb logcat -d --pid="$pid" > $OUT/log.txt; else echo "App 已经不在运行" | tee $OUT/log.txt; fi
adb logcat -d -b crash | grep -A40 "$APP" > $OUT/crash.txt
adb shell dumpsys gfxinfo $APP | grep -E "Total frames|Janky|percentile" > $OUT/frames.txt
tar czf $OUT.tar.gz $OUT && echo "好了，把 $PWD/$OUT.tar.gz 发给我"
[ -s $OUT/crash.txt ] && echo "发现崩溃记录，已经收进去了"; true
