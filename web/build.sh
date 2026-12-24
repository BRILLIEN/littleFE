#!/bin/sh
# 生成 web/index.html（单个文件，双击即可打开）。需要 zig：pip install ziglang
set -e
cd "$(dirname "$0")/.."
ZIG=${ZIG:-python3 -m ziglang}
mkdir -p build
$ZIG cc -target wasm32-wasi -mexec-model=reactor -O2 -s -Iface -Icore web/wasm.c face/cat_face.c face/cat_moods.c core/brain.c core/checkin.c core/growth.c core/trek.c -o build/cat.wasm
python3 - <<'P'
import base64
page = open("web/page.html", encoding="utf-8").read()
code = base64.b64encode(open("build/cat.wasm", "rb").read()).decode()
open("web/index.html", "w", encoding="utf-8").write(page.replace("@WASM@", code).replace("/*@ROOMS@*/", "const ROOMS=" + repr({a + "-" + k: "data:image/png;base64," + base64.b64encode(open(f"web/art/{a}-{k}.png", "rb").read()).decode() for a in ("room", "doll") for k in ("day", "dusk", "night", "dark")} | {f"trek-{n}-{k}": "data:image/png;base64," + base64.b64encode(open(f"web/art/trek-{n}-{k}.png", "rb").read()).decode() for n in range(6) for k in ("far", "mid", "near")}) + ";").replace("/*@HOUSE@*/", open("web/house.js", encoding="utf-8").read() + open("web/trek.js", encoding="utf-8").read()))
P
ls -l web/index.html
