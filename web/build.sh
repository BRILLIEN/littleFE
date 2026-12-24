#!/bin/sh
# 生成 web/index.html（电脑版）和 web/app.html（手机版），都是单个文件，双击即可打开。需要 zig：pip install ziglang
set -e
cd "$(dirname "$0")/.."
ZIG=${ZIG:-python3 -m ziglang}
mkdir -p build
$ZIG cc -target wasm32-wasi -mexec-model=reactor -O2 -s -Iface -Icore web/wasm.c face/cat_face.c face/cat_moods.c core/brain.c core/checkin.c core/growth.c core/pet.c -o build/cat.wasm
python3 - <<'P'
import base64
b64 = lambda f: base64.b64encode(open(f, "rb").read()).decode()
read = lambda f: open(f, encoding="utf-8").read()
rooms = "const ROOMS=" + repr({f"{a}-{k}": "data:image/png;base64," + b64(f"web/art/{a}-{k}.png") for a in ("room", "doll") for k in ("day", "dusk", "night", "dark")}) + ";"
parts = {"/*@ROOMS@*/": rooms, "/*@WORDS@*/": read("web/words.js"), "/*@HOUSE@*/": read("web/house.js"), "/*@LINK@*/": read("web/link.js"), "/*@APP@*/": read("web/app.js"), "@WASM@": b64("build/cat.wasm")}
for src, out in (("web/page.html", "web/index.html"), ("web/app-page.html", "web/app.html")):
    page = read(src)
    for k, v in parts.items():
        page = page.replace(k, v)
    open(out, "w", encoding="utf-8").write(page)
P
ls -l web/index.html web/app.html
