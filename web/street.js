/* 逛街。makeStreet() 只管走动、进店和挑东西，不碰画面，可在 node 里测试；金币和价格在 core/shop.c。
   坐标用像素：街宽 480，画面 320×180。 */
const SHOPS = [
  { x: 34, name: "小吃店", keeper: "柴犬", fr: 1, sign: 0, hi: "闻闻看，今天的鲷鱼烧刚出锅" },
  { x: 144, name: "玩具店", keeper: "松鼠", fr: 3, sign: 5, hi: "随便玩，别把球滚到柜台下面就行" },
  { x: 254, name: "家具店", keeper: "刺猬", fr: 4, sign: 9, hi: "沙发我试坐过了，没有扎破" },
  { x: 364, name: "服装店", keeper: "狐狸", fr: 5, sign: 14, hi: "这顶帽子留了耳朵的位置" }];
const ABOUT = ["放进冰箱，点冰箱喂它", "放进冰箱，点冰箱喂它", "放进冰箱，点冰箱喂它", "放进冰箱，点冰箱喂它", "它会钻进去坐着", "上了发条会满屋跑，它追着抓", "吹出泡泡让它扑", "它会跳上去踩琴键", "挂在小屋墙上，点一下开关灯", "它可以窝在上面", "它能看上半天", "把小屋的红地毯换成蓝的", "买了就戴上", "买了就戴上", "买了就戴上", "买了就戴上"];
const STREETW = 480;
function makeStreet(api, rand = Math.random) {
  const cat = { x: 60, y: 152, z: 0, dir: 1, act: "sit", t: 0, len: 2, step: 0, stam: 1, rot: 0, row: 0 };
  const k = { cat, clock: 0, cam: 0, mode: "street", shop: -1, sel: -1, over: null, events: [], love: 0, got: null, meal: -1, fade: 0, hop: 0, asleep: false };
  let goal = null, wait = 3;
  const r = (a, b) => a + (b - a) * rand(), lim = (v, a, b) => Math.max(a, Math.min(b, v));
  const act = (a, len = 99) => { cat.act = a; cat.t = 0; cat.len = len; };
  const go = (x, y, then) => { goal = { x, y, then }; act("walk"); };
  k.start = () => { k.mode = "street"; k.shop = k.sel = -1; k.meal = -1; k.got = null; cat.x = 20; cat.y = 152; k.cam = 0; k.fade = 1; goal = null; wait = 3; go(70, 152, () => act("sit", 2)); };
  k.busy = () => k.meal >= 0 || !!(goal && goal.lock);
  const enter = i => { k.mode = "shop"; k.shop = i; k.sel = -1; k.fade = 1; cat.x = 50; cat.y = 170; go(82, 152, () => { cat.dir = 1; act("sit"); }); };
  k.back = () => { if (k.mode !== "shop") return; k.mode = "street"; cat.x = SHOPS[k.shop].x + 14; cat.y = 130; k.cam = lim(cat.x - 160, 0, STREETW - 320); k.shop = k.sel = -1; k.got = null; k.fade = 1; go(cat.x + 6, 152, () => act("sit", 3)); };
  /* 自己拿零花钱去买零食，买了当场吃 */
  const snack = () => { go(SHOPS[0].x + 30, 132, () => { const id = api.treat(); if (id < 0) { act("sit", 2); return; } k.meal = id; cat.dir = 1; act("treat", 3.6); k.events.push({ kind: "treat", id }); }); goal.lock = true; };
  const idle = () => {
    if (wait <= 0 && api.canTreat()) { snack(); return; }
    const n = rand();
    if (n < .35) act("sit", r(2, 5)); else if (n < .5) act("groom", r(2, 4));
    else if (n < .75) go(SHOPS[Math.floor(rand() * 4)].x + 50, 131, () => act("gaze", r(3, 5)));
    else go(r(30, 450), r(138, 166), () => act("sit", r(2, 4)));
  };
  k.update = (dt, env = {}) => {
    dt = Math.min(dt, .05); k.clock += dt; cat.t += dt; wait -= dt; k.asleep = !!env.asleep;
    for (const n of ["love", "hop"]) k[n] = Math.max(0, k[n] - dt); k.fade = Math.max(0, k.fade - dt * 2.5);
    if (k.got && (k.got.t += dt) > 2.4) k.got = null;
    if (k.asleep) { goal = null; k.meal = -1; if (cat.act !== "sleep") act("sleep"); return; }
    if (cat.act === "sleep") act("sit", 1);
    if (goal) {
      const dx = goal.x - cat.x, dy = goal.y - cat.y, d = Math.hypot(dx, dy * 1.6), v = goal.lock ? 95 : 78;
      if (d < 2) { cat.x = goal.x; cat.y = goal.y; const f = goal.then; goal = null; f(); }
      else { if (Math.abs(dx) > 1.5) cat.dir = dx > 0 ? 1 : -1; const q = Math.min(1, v * dt / d); cat.x += dx * q; cat.y += dy * q; cat.step += v * 3 * dt / 19; if (cat.act !== "walk") act("walk"); }
    } else if (cat.t > cat.len) { if (k.meal >= 0) { k.meal = -1; k.love = 1.5; } if (k.mode === "street") idle(); else act("sit"); }
    if (k.mode === "street") k.cam += (lim(cat.x - 160, 0, STREETW - 320) - k.cam) * Math.min(1, dt * 3);
  };
  k.slot = i => [122 + i * 45, 54, 44, 38];
  /* 指着什么：画面像素坐标 */
  k.spot = (x, y) => {
    const X = cat.x - (k.mode === "street" ? k.cam : 0);
    if (Math.abs(x - X) < 16 && y > cat.y - 40 && y < cat.y + 3) return ["cat", 0, 0, 0, 0];
    if (k.mode === "street") { const i = SHOPS.findIndex(s => x + k.cam >= s.x - 5 && x + k.cam < s.x + 71 && y > 36 && y < 116); if (i >= 0) return ["shop", Math.round(SHOPS[i].x - k.cam) - 5, 38, 76, 74, i]; }
    else { for (let i = 0; i < 4; i++) { const b = k.slot(i); if (x >= b[0] && x < b[0] + b[2] && y >= b[1] && y < b[1] + b[3] + 10) return ["item", ...b, k.shop * 4 + i]; } if (x > 40 && x < 78 && y > 68 && y < 98) return ["keeper", 44, 72, 30, 24]; }
    return y > 126 ? ["floor", 0, 0, 0, 0] : null;
  };
  k.click = (x, y) => {
    const s = k.spot(x, y); if (!s) return "";
    if (s[0] === "cat") { k.love = 1.6; return "cat"; }
    if (k.asleep || k.busy()) return "";
    if (s[0] === "shop") go(SHOPS[s[5]].x + 14, 128, () => enter(s[5]));
    if (s[0] === "keeper") k.hop = 1;
    if (s[0] === "item") { if (k.sel === s[5]) k.buy(); else { k.sel = s[5]; go(128 + (s[5] % 4) * 45, 134, () => { cat.dir = 1; act("gaze"); }); } }
    if (s[0] === "floor") go(k.mode === "street" ? lim(x + k.cam, 24, STREETW - 24) : lim(x, 24, 296), lim(y, 136, 168), () => act("sit", 5));
    return s[0];
  };
  k.buy = () => {
    if (k.sel < 0 || k.asleep) return -1;
    const id = k.sel, res = api.buy(id);
    if (res < 2) { k.got = { id, t: 0, wish: res === 1 }; k.love = 2; k.hop = 1; k.events.push({ kind: "buy", id, wish: res === 1 }); }
    return res;
  };
  k.wishing = () => k.mode === "street" && !k.asleep && k.meal < 0 && k.clock % 12 < 6 ? api.wish() : -1;
  k.gaze = () => k.mode === "shop" ? [.7, -.4] : [.4, 0];
  k.mood = () => k.asleep ? "asleep" : k.got ? (k.got.wish ? "amazed" : "love") : k.love > 0 ? "love" : k.meal >= 0 ? "happy" : k.mode === "shop" ? (k.sel >= 0 && api.coins() < api.price(k.sel) && !api.full(k.sel) ? "sad" : "curious") : cat.act === "gaze" ? "curious" : "content";
  k.text = names => {
    const n = i => names[i];
    if (k.asleep) return "它逛困了，睡着了";
    if (k.meal >= 0) return `它用自己的零花钱买了${n(k.meal)}，正在吃`;
    if (goal && goal.lock) return "它闻到香味，自己拿着零花钱去小吃店了";
    if (k.mode === "street") { const w = api.wish(); return "点一家店进去看看" + (w >= 0 ? `。它今天想要${n(w)}` : ""); }
    if (k.got) return `买到了${n(k.got.id)}！` + (k.got.wish ? "正是它想要的，成长值 +5" : ABOUT[k.got.id]);
    if (k.hop > 0) return `${SHOPS[k.shop].keeper}店长：${SHOPS[k.shop].hi}`;
    if (k.sel < 0) return `${SHOPS[k.shop].name}，点一样东西看看`;
    const c = api.coins(), p = api.price(k.sel);
    return `${n(k.sel)}，${p} 币。` + (api.full(k.sel) ? (k.sel < 4 ? "冰箱里放不下了" : "已经有了") : c < p ? `还差 ${p - c} 币，再走走就有了` : ABOUT[k.sel] + "。再点一次买下");
  };
  return k;
}
/* 店长和路人都朝左：鸽子、柴犬、蝴蝶、松鼠、刺猬、狐狸 */
const FR = [
  [{ a: "#b8c4d4", b: "#93a2b8", c: "#74839c", d: "#4d5a72", g: "#5fae8a", v: "#9a74ae", y: "#e9a04c", r: "#d9705c", k: "#26232e" }, "...aab.........|..aakb.........|yyaaab.........|..gvgb.........|..vggaab.......|..aaaaaaabb....|..aaabbbbbabb..|..caabcccbbbbdd|...caabbbbbddd.|....cccccdd....|......r.r......|.....rr.rr....."],
  [{ o: "#e09a4c", d: "#b87234", w: "#fff1d8", p: "#d98a72", k: "#2a2028" }, "..o....o..........|.ooo..ooo.........|.opoooopo.......oo|.oooooooo......owo|ooowwwooo......owo|owkowwkoo.....oow.|wwwwwwwoo.....oo..|kkwwwwwooooooooo..|wwwpwwwooooooooo..|.wwwwwwoooooooood.|..wwwwooooooooood.|...wwwoooooooood..|...wwwwoooowoood..|...wwwwwwwwwoood..|...ww.dd..ww.dd...|...ww.dd..ww.dd...|...ww.dd..ww.dd...|..www.dd.www.dd..."],
  [{ a: "#c2524a", b: "#f0a050", c: "#ffe08a", k: "#2a2028" }, ".aa...aa.|abba.abba|abcbkbcba|.abbkbba.|..aakaa..|.abbkbba.|.aba.aba.|..a...a.."],
  [{ o: "#b8683a", b: "#d98a50", d: "#8a4a2a", w: "#fbe6c8", k: "#26232e", p: "#6b3f2c", n: "#7b4a2b" }, "...o.o....ooo..|...ooo...obbbo.|..ooooo.obbobbo|.okoooo.obo.obo|pooooo..obbo.oo|.wwooo...obbo..|..wooooo..obbo.|.oowwoooo.obbo.|nnowwooooobbo..|nn.wwooooobo...|...wwoooooo....|...ooooodoo....|..ooooddddd...."],
  [{ d: "#5c4334", b: "#96745a", f: "#f0cfa4", k: "#26232e", n: "#3a2a2c" }, ".......d.d.d.d...|.....d.dbdbdbd...|...d.dbdbdbdbdbd.|..dbdbdbdbdbdbdb.|.ffdbdbdbdbdbdbdd|fffffbdbdbdbdbdb.|fkfffdbdbdbdbdbdd|nffffffdbdbdbdbd.|.ffffffffffdbdb..|..ff..ff..ff.ff.."],
  [{ o: "#e87f3e", d: "#7a3f30", w: "#fff1e0", k: "#26232e" }, ".o...o............|.oo.oo............|.dooood...........|.ooooooo..........|okoookoo..........|wwooowwo.......oo.|.wwowwo.......oooo|..kwwoo......ooooo|...wwooo.....ooooo|...wwoooo...oooood|...wwooooo..oooood|...wwoooooo.ooood.|...wwooooooooood..|...oowooooooowww..|...oo.oooooowwww..|...dd.ooooowwww...|..ddd.dddwwww....."],
].map(([pal, s]) => ({ pal, rows: s.split("|") }));
/* (x, y) 是脚底中间；flap 让蝴蝶收翅膀 */
function drawFriend(g, i, x, y, flap) {
  const { pal, rows } = FR[i], W = rows[0].length, x0 = Math.round(x - W / 2), y0 = Math.round(y - rows.length), on = (a, b) => rows[b] && rows[b][a] && rows[b][a] !== ".";
  for (let b = -1; b <= rows.length; b++) for (let a = -1; a <= W; a++) {
    const c = on(a, b) ? pal[rows[b][a]] : on(a - 1, b) || on(a + 1, b) || on(a, b - 1) || on(a, b + 1) ? "#33262f" : 0;
    if (c) { g.fillStyle = c; g.fillRect(x0 + (flap ? Math.round(4 + (a - 4) * .5) : a), y0 + b, 1, 1); }
  }
}
const DIGIT = { 0: "eaaae", 1: "4c44e", 2: "e2e8e", 3: "e2e2e", 4: "aae22", 5: "e8e2e", 6: "e8eae", 7: "e2244", 8: "eaeae", 9: "eae2e" };
/* 小号数字，3×5 像素；返回宽度 */
function drawNum(g, n, x, y, c) { g.fillStyle = c; const s = String(n); [...s].forEach((d, i) => [...DIGIT[d]].forEach((h, j) => { const b = parseInt(h, 16); for (let q = 0; q < 3; q++) if (b & 8 >> q) g.fillRect(x + i * 4 + q, y + j, 1, 1); })); return s.length * 4 - 1; }
function drawCoin(g, x, y) { [[1, 0, 3, 5, "#b9802a"], [0, 1, 5, 3, "#b9802a"], [1, 1, 3, 3, "#ffd34d"], [1, 1, 1, 2, "#fff6c8"]].forEach(([a, b, w, h, c]) => { g.fillStyle = c; g.fillRect(x + a, y + b, w, h); }); }
const drawItem = (g, art, i, x, y) => art.items && art.items.complete && g.drawImage(art.items, i * 20, 0, 20, 20, Math.round(x), Math.round(y), 20, 20);
/* 穿戴画在猫身上：(X, Y) 是脚底，s 是 catSprite 的结果 */
function drawOutfit(g, id, s, X, Y, dir) {
  if (!id) return; const x = Math.round(X - OX + s.hx), y = Math.round(Y - OY + 1 + s.hy), R = (a, b, w, h, c) => { g.fillStyle = c; g.fillRect(x + a, y + b, w, h); };
  if (id === 12) { R(-7, 6, 14, 3, "#cc4a44"); R(-7, 6, 14, 1, "#ef7a68"); R(-6, 9, 12, 1, "#96343c"); const t = dir > 0 ? -1 : 1; for (let i = 0; i < 6; i++) R(t * (7 + i) - (t > 0 ? 1 : 0), 7 + Math.round(Math.sin(i * .9)), 1, 3, i > 4 ? "#ffd9c8" : i % 2 ? "#cc4a44" : "#b83f40"); }
  if (id === 13 && !s.back) { [[-6, 5, 2, 5], [-4, 6, 2, 3], [2, 6, 2, 3], [4, 5, 2, 5]].forEach(b => R(...b, "#ee7a9c")); R(-6, 5, 2, 1, "#ffc0d4"); R(4, 5, 2, 1, "#ffc0d4"); R(-6, 9, 2, 1, "#b84a70"); R(4, 9, 2, 1, "#b84a70"); R(-2, 6, 4, 3, "#ffa0bc"); R(-2, 8, 4, 1, "#b84a70"); }
  if (id === 14) { R(-10, -9, 20, 2, "#eabf62"); R(-9, -10, 18, 1, "#ffe9a8"); R(-8, -7, 16, 1, "#b5843a"); R(-5, -14, 10, 4, "#eabf62"); R(-4, -15, 8, 1, "#ffe9a8"); R(-5, -11, 10, 1, "#cc4a44"); R(4, -14, 1, 3, "#b5843a"); for (let i = -8; i < 9; i += 3) R(i, -9, 1, 1, "#b5843a"); }
  if (id === 15 && !s.back) { [-9, 1].forEach(a => { R(a, -2, 8, 5, "#15131b"); R(a + 1, 3, 6, 1, "#15131b"); R(a, -2, 8, 1, "#8a84a8"); R(a + 2, 0, 1, 1, "#c4e2f2"); R(a + 1, 1, 1, 1, "#c4e2f2"); R(a + 7, 0, 1, 3, "#4a4660"); }); R(-1, -1, 2, 1, "#8a84a8"); }
}
function drawStreet(g, k, v) {
  const R = (x, y, w, b, c) => { g.fillStyle = c; g.fillRect(Math.round(x), Math.round(y), w, b); }, A = v.rooms, cat = k.cat, T = k.clock;
  const shade = (x, y, w) => { g.fillStyle = "rgba(40,16,24,.3)"; for (let j = -3; j <= 3; j++) { const q = Math.round(w * Math.sqrt(1 - j * j / 12)); g.fillRect(x - q, y + j, q * 2, 1); } };
  const img = (n, x, y) => { const i = A[n]; if (i && i.complete) g.drawImage(i, x, y); };
  const frame = (x, y, w, b, c = "#fff6dc") => [[x - 2, y - 2, 1, 1], [x + w + 1, y - 2, -1, 1], [x - 2, y + b + 1, 1, -1], [x + w + 1, y + b + 1, -1, -1]].forEach(([a, e, sx, sy]) => { for (let i = 0; i < 5; i++) { R(a + i * sx, e, 1, 1, c); R(a, e + i * sy, 1, 1, c); } });
  const street = k.mode === "street", cam = street ? Math.round(k.cam) : 0;
  if (street) {
    const f = Math.floor(cam * .12); img("street-far", -f, 0); img("street-far", 320 - f, 0); img("street-mid", -cam, 0); img("street-near", -cam, 0);
    SHOPS.forEach(s => drawItem(g, A, s.sign, s.x + 33 - cam, 63));
    shade(300 - cam, 160, 7); drawFriend(g, 0, 300 - cam, 161 - (Math.sin(T * 5) > .7 ? 1 : 0), 0);
    drawFriend(g, 2, 226 - cam + Math.cos(T * 1.3) * 14, 96 + Math.sin(T * 2.1) * 7, Math.floor(T * 7) % 2);
    const night = v.hour < 6 || v.hour >= 19, dark = night ? "#7480bc" : v.hour >= 17 ? "#ffd8bc" : 0;
    if (dark) { g.globalCompositeOperation = "multiply"; R(0, 0, PW, PH, dark); g.globalCompositeOperation = "source-over"; }
    if (night) { /* 店里亮着灯 */
      SHOPS.forEach(s => { const x = s.x + 44 - cam; R(x, 88, 10, 11, "#ffdf8a"); R(x + 4, 88, 2, 11, "#a8743c"); R(x, 93, 10, 1, "#a8743c"); });
      [110, 238, 440].forEach(x => { R(x - 2 - cam, 73, 6, 7, "#ffe9a0"); g.fillStyle = "rgba(255,220,130,.13)"; for (const q of [9, 15, 22]) { g.beginPath(); g.arc(x + 1 - cam, 77, q, 0, 7); g.fill(); } });
    }
  } else {
    img("shop-" + k.shop, 0, 0);
    const s = SHOPS[k.shop], hop = k.hop > 0 ? Math.abs(Math.sin(k.hop * Math.PI * 2)) * 4 : Math.sin(T * 2) > .9 ? 1 : 0; drawFriend(g, s.fr, 59, 95 - hop, 0); g.drawImage(A["shop-" + k.shop], 40, 94, 40, 14, 40, 94, 40, 14);
    for (let i = 0; i < 4; i++) {
      const id = k.shop * 4 + i, b = k.slot(i), full = v.full(id), on = k.sel === id; g.globalAlpha = full ? .4 : 1; shade(b[0] + 22, 88, 9); drawItem(g, A, id, b[0] + 12, b[1] + 14 - (on ? Math.round(Math.abs(Math.sin(T * 4)) * 3) : 0)); g.globalAlpha = 1;
      const p = v.price(id), w = full ? 9 : String(p).length * 4 + 10, x = b[0] + 22 - (w >> 1); R(x - 1, 89, w + 2, 11, "#5a3320"); R(x, 90, w, 9, full ? "#c3e07a" : v.coins < p ? "#d9c2a8" : "#fff6dc");
      if (full) [[2, 94], [3, 95], [4, 94], [5, 93], [6, 92]].forEach(([a, y]) => R(x + a, y, 1, 2, "#2f6a45")); else { drawCoin(g, x + 2, 92); drawNum(g, p, x + 8, 92, "#5a3320"); }
      if (on) frame(b[0] + 3, b[1] + 6, 38, 30, "#ffe08a");
    }
  }
  const X = Math.round(cat.x - cam), Y = Math.round(cat.y), t = Math.floor(T * 12) / 12, s = catSprite(cat, v, t), c = small("cat");
  shade(X, Y, 14); c.cx.putImageData(new ImageData(s.data, CS, CS), 0, 0); g.drawImage(c, X - OX, Y - OY + 1); drawOutfit(g, v.wear, s, X, Y, cat.dir); drawMark(g, s, X, Y, t);
  if (k.meal >= 0) { const q = Math.min(3, Math.floor(cat.t)); g.save(); g.beginPath(); g.rect(X + cat.dir * 16 - 10 + q * 5, Y - 18, 20, 22); g.clip(); drawItem(g, A, k.meal, X + cat.dir * 16 - 10, Y - 15); g.restore(); }
  const w = k.wishing(); if (w >= 0 && cat.act !== "walk") { const bx = Math.max(2, Math.min(PW - 30, X + 12)), by = Y - 72; R(bx, by - 1, 26, 27, "#5a3320"); R(bx - 1, by, 28, 25, "#5a3320"); R(bx, by, 26, 25, "#fff6dc"); R(bx - 1, by + 28, 4, 3, "#5a3320"); R(bx, by + 28, 2, 2, "#fff6dc"); drawItem(g, A, w, bx + 3, by + 3); }
  if (k.got) { const u = Math.min(1, k.got.t * 3), y = Y - 46 - 20 * u; for (let j = 0; j < 10; j++) { const a = j * Math.PI / 5 + Math.floor(T * 6) * .3; R(X + Math.cos(a) * 17, y + 10 + Math.sin(a) * 15, 2, 2, j % 2 ? "#ffe08a" : "#fff6dc"); } drawItem(g, A, k.got.id, X - 10, y); }
  /* 金币 */
  const n = String(v.coins).length * 4 + 13; R(5, 5, n + 2, 13, "#5a3320"); R(6, 6, n, 11, "#e9d3a6"); R(6, 6, n, 1, "#fff1cc"); drawCoin(g, 9, 9); drawNum(g, v.coins, 16, 9, "#5a3320");
  if (k.over && k.over[3] && !(k.over[0] === "item" && k.over[5] === k.sel)) frame(...k.over.slice(1, 5));
  if (k.fade > 0) { g.fillStyle = `rgba(30,20,34,${Math.ceil(k.fade * 6) / 6})`; g.fillRect(0, 0, PW, PH); }
}
if (typeof module !== "undefined") module.exports = { makeStreet, SHOPS, ABOUT, FR, DIGIT };
