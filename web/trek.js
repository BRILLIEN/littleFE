/* 散步探险。makeTrek() 只管走和停，不碰画面，可在 node 里测试；规则（步数、停在哪、遇到什么）在 core/trek.c。
   坐标用像素（320×180）。1 像素 = 5 步。 */
const TLEG = 2500, TPLACE = 10000, TPX = 5, TRATE = 400, CATX = 118, CATY = 152;
function makeTrek(api) {
  const cat = { x: CATX * 3, y: CATY * 3, z: 0, dir: 1, act: "sit", t: 0, len: 99, step: 0, stam: 1, rot: 0, row: 0 };
  const k = { cat, clock: 0, pos: 0, stop: null, last: null, events: [], over: null, love: 0 };
  let frac = 0;
  const act = a => { if (cat.act !== a) { cat.act = a; cat.t = 0; } };
  k.reset = () => { k.pos = 0; k.stop = k.last = null; frac = 0; };
  k.start = () => { k.pos = api.pos(); k.stop = null; frac = 0; act("sit"); };
  k.place = () => Math.floor(k.pos / TPLACE) % 6;
  k.dry = () => !k.stop && api.bank() < 1;
  /* 某一站（第 n 个 2500 步）是什么：0 到达 1 朋友 2 礼物；画面据此提前画出远处的东西 */
  k.kindAt = n => [0, 1, 2, 1][n % 4];
  k.friendAt = n => Math.floor(n / 4) % 6 * 2 + (n % 4 === 3 ? 1 : 0);
  k.screenX = n => CATX + (n * TLEG - k.pos) / TPX + [16, 60, 26, 60][n % 4];
  k.update = (dt, env = {}) => {
    dt = Math.min(dt, .05); k.clock += dt; cat.t += dt; k.love = Math.max(0, k.love - dt); k.asleep = !!env.asleep; if (!k.stop) k.over = null;
    if (env.asleep) { act("sleep"); return; }
    const s = k.stop;
    if (s) {
      s.t += dt;
      if (s.kind === 3) act(s.done && s.t < 1.1 ? "bat" : "sit"); else act("sit");
      if (!s.done && s.t > (s.kind === 1 ? 0 : 5)) k.greet(); /* 不点也会自己继续 */
      if (s.done && s.t > (s.kind === 3 ? 4 : 3)) k.stop = null;
      return;
    }
    frac += TRATE * dt; const n = Math.floor(frac), had = api.bank();
    if (had < 1) { frac = 0; act(cat.act === "loaf" || cat.t > 6 ? "loaf" : cat.act === "walk" ? "sit" : cat.act); if (!["sit", "loaf"].includes(cat.act)) act("sit"); return; }
    frac -= n; act("walk"); cat.step += 240 * dt / 19;
    if (!n) return;
    const e = api.walk(n); k.pos = api.pos();
    if (e) { k.stop = { ...e, t: 0, done: false, n: Math.round(k.pos / TLEG) }; k.last = k.stop; frac = 0; act("sit"); k.events.push(k.stop); }
  };
  k.greet = () => { if (k.stop && !k.stop.done) { k.stop.done = true; k.stop.t = 0; } };
  k.spot = (x, y) => {
    if (Math.abs(x - CATX) < 17 && y > CATY - 42 && y < CATY + 3) return ["cat", 0, 0, 0, 0];
    const s = k.stop; if (!s || s.kind === 1) return null;
    const X = Math.round(k.screenX(s.n)), b = s.kind === 2 ? [X - 13, CATY - 24, 26, 27] : [X - 9, CATY - 10, 18, 12];
    return x >= b[0] - 3 && x < b[0] + b[2] + 3 && y >= b[1] - 3 && y < b[1] + b[3] + 3 ? [s.kind === 2 ? "friend" : "gift", ...b] : null;
  };
  k.click = (x, y) => {
    const s = k.spot(x, y); if (!s) return "";
    if (s[0] === "cat") k.love = 1.6; else if (!k.stop.done) k.greet(); else if (s[0] === "friend") k.stop.t = Math.min(k.stop.t, .2);
    return s[0];
  };
  k.gaze = () => k.stop ? [.7, 0] : [.35, 0];
  k.mood = () => { const s = k.stop; return k.asleep ? "asleep" : k.love > 0 ? "love" : !s ? (k.dry() ? "neutral" : "happy") : s.kind === 1 ? "amazed" : s.kind === 2 ? (s.done ? "happy" : "curious") : s.done && s.t > 1.1 ? (s.fresh ? "amazed" : "happy") : "curious"; };
  k.text = place => {
    const s = k.stop, bank = api.bank();
    if (k.asleep) return "它走困了，在路边睡着了";
    if (!s) return bank < 1 ? `攒的步数走完了。你再走走，它就能继续，离下一站还有 ${TLEG - k.pos % TLEG} 步` : `它在${place}散步，还能走 ${bank} 步`;
    if (s.kind === 1) return s.fresh ? `到${s.name}了！得到一张明信片` : `又来到${s.name}了`;
    if (s.kind === 2) return s.done ? SAYS[s.id] : `遇到了${s.name}，点它打个招呼`;
    return s.done && s.t > 1.1 ? `捡到了${s.name}` + (s.fresh ? "，第一次收到" : "") + "，带回去摆进柜子" : s.done ? "它在刨土……" : "这里好像埋着什么，点一下让它挖";
  };
  return k;
}
const SAYS = ["鸽子咕咕叫，分给它半块面包屑", "柴犬摇着尾巴，闻了闻它的耳朵", "蝴蝶绕着它飞了一圈", "松鼠把松果藏在它脚边，又拿了回去", "刺猬蜷成一团，慢慢露出鼻子", "猫头鹰歪着头看它，咕了一声", "鸭子嘎嘎地给它讲河里的事", "青蛙跳了一下，它也想跟着跳", "螃蟹举起钳子，和它碰了碰爪", "海鸥夸它走了这么远", "山羊告诉它哪条路看星星最清楚", "狐狸和它并排坐着，看了会儿星星"];
/* 朋友都朝左，面对着猫 */
const FR = [
  [{ a: "#b8c4d4", b: "#93a2b8", c: "#74839c", d: "#4d5a72", g: "#5fae8a", v: "#9a74ae", y: "#e9a04c", r: "#d9705c", k: "#26232e" }, "...aab.........|..aakb.........|yyaaab.........|..gvgb.........|..vggaab.......|..aaaaaaabb....|..aaabbbbbabb..|..caabcccbbbbdd|...caabbbbbddd.|....cccccdd....|......r.r......|.....rr.rr....."],
  [{ o: "#e09a4c", d: "#b87234", w: "#fff1d8", p: "#d98a72", k: "#2a2028" }, "..o....o..........|.ooo..ooo.........|.opoooopo.......oo|.oooooooo......owo|ooowwwooo......owo|owkowwkoo.....oow.|wwwwwwwoo.....oo..|kkwwwwwooooooooo..|wwwpwwwooooooooo..|.wwwwwwoooooooood.|..wwwwooooooooood.|...wwwoooooooood..|...wwwwoooowoood..|...wwwwwwwwwoood..|...ww.dd..ww.dd...|...ww.dd..ww.dd...|...ww.dd..ww.dd...|..www.dd.www.dd..."],
  [{ a: "#c2524a", b: "#f0a050", c: "#ffe08a", k: "#2a2028" }, ".aa...aa.|abba.abba|abcbkbcba|.abbkbba.|..aakaa..|.abbkbba.|.aba.aba.|..a...a.."],
  [{ o: "#b8683a", b: "#d98a50", d: "#8a4a2a", w: "#fbe6c8", k: "#26232e", p: "#6b3f2c", n: "#7b4a2b" }, "...o.o....ooo..|...ooo...obbbo.|..ooooo.obbobbo|.okoooo.obo.obo|pooooo..obbo.oo|.wwooo...obbo..|..wooooo..obbo.|.oowwoooo.obbo.|nnowwooooobbo..|nn.wwooooobo...|...wwoooooo....|...ooooodoo....|..ooooddddd...."],
  [{ d: "#5c4334", b: "#96745a", f: "#f0cfa4", k: "#26232e", n: "#3a2a2c" }, ".......d.d.d.d...|.....d.dbdbdbd...|...d.dbdbdbdbdbd.|..dbdbdbdbdbdbdb.|.ffdbdbdbdbdbdbdd|fffffbdbdbdbdbdb.|fkfffdbdbdbdbdbdd|nffffffdbdbdbdbd.|.ffffffffffdbdb..|..ff..ff..ff.ff.."],
  [{ b: "#9a7050", d: "#6b4a38", w: "#ecd8b4", y: "#ffd34d", k: "#26232e", o: "#e0903c" }, ".b.......b.|.bb.....bb.|.bbbbbbbbb.|bbwwwbwwwbb|bwyyywyyywb|bwykywykywb|bwyyywyyywb|bbwwwowwwbb|dbbbboobbbd|dbwbwbwbwbd|ddbwbwbwbdd|ddwbwbwbwdd|ddbwbwbwbdd|.dbbbbbbbd.|...oo.oo..."],
  [{ g: "#3f8a5c", k: "#26232e", y: "#f0b83c", w: "#fffaf0", n: "#8a5a40", b: "#c4bcae", a: "#9a9488", o: "#e08038" }, "...ggg.........|..ggggg........|..gkggg........|yyyggggg.......|..yggggg.......|...wwww......w.|...nnnnbbbbbww.|..nnnnabbbbbbk.|..nnnaabaabbkk.|..nnnnaaaaabb..|...nnnnaaabb...|.....oo.oo.....|....ooo.ooo...."],
  [{ g: "#7cbf4e", d: "#4f8f3c", l: "#dcecA0", w: "#fffaf0", k: "#26332a" }, "..gg....gg..|.gwkg..gwkg.|.gggggggggg.|gggggggggggg|gkggggggggkg|ggkkkkkkkkgg|.gllllllllg.|ggllllllllgg|gdgllllllgdg|ddg.gllg.gdd|ggg......ggg"],
  [{ r: "#e2604a", R: "#ff9a7c", d: "#b0402f", w: "#fffaf0", k: "#26232e" }, "rr............rr|r.r..w....w..r.r|rrr..k....k..rrr|.rr..r....r..rr.|..rr.rrrrrr.rr..|...rrrRrrRrrr...|..rrrrrrrrrrrr..|..rrrkrrrrkrrr..|.r.rrrkkkkrrr.r.|r.r.dddddddd.r.r|..r..r....r..r.."],
  [{ w: "#fffdf6", a: "#a9b6c8", y: "#f0a83c", r: "#d9483f", k: "#26232e" }, "...www.........|..wwwww........|..wkwww........|yyywwww........|.r.wwwwww......|...wwwwaaaaa...|...wwwaaaaaaaa.|...wwwwaaaaaakk|....wwwwwaaakk.|.....wwwwwww...|......y..y.....|......y..y.....|.....yy.yy....."],
  [{ w: "#f7f3ea", a: "#cfc4c4", n: "#8a6a58", k: "#26232e", p: "#e8a0a0" }, "....nn............|...n..n...........|......nn..........|....wwwwa.........|..wwwwwwaa........|.wwkwwwwa.........|wwwwwwwa..........|pwwwwwwwwwwwwwww..|.wwwwwwwwwwwwwwwww|..nwwwwwwwwwwwwwaw|..n.wwwwwwwwwwwwa.|....wwwwwwwwwwwaa.|....awwwwwwwwwaaa.|.....aaaaaaaaaaa..|....ww.aa..ww.aa..|....ww.aa..ww.aa..|....ww.aa..ww.aa..|....nn.nn..nn.nn.."],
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
/* 一个地方的风景：wx 是走过的像素，三层速度不同 */
function drawScene(g, art, n, wx) {
  for (const [k, sp, W] of [["far", .12, 320], ["mid", .55, 480], ["near", 1, 320]]) {
    const im = art[`trek-${n}-${k}`]; if (!im || !im.complete) continue;
    for (let x = -Math.floor(wx * sp % W); x < PW; x += W) g.drawImage(im, x, 0);
  }
}
const MAPI = ["...o...|..ooo..|.ooooo.|ooooooo|.wwwww.|.wwnww.|.wwnww.", "..ggg..|.ggggg.|ggggggg|ggggggg|.ggggg.|...n...|...n...", "...p...|..ppp..|..ppp..|.ppppp.|.ppppp.|ppppppp|...n...", ".......|.bb..bb|b..bb..|.......|.bb..bb|b..bb..|.......", "..rrr..|.rwrwr.|rrwrwrr|...n...|...n...|...n...|.yyyyy.", "...y...|...y...|.yyyyy.|..yyy..|.yyyyy.|.y...y.|......."].map(s => s.split("|"));
const MAPC = { o: "#d9604c", w: "#fff6dc", n: "#7b4a2b", g: "#6aa850", p: "#357549", b: "#4a98c4", r: "#e2604a", y: "#f0b83c" };
function drawTrek(g, k, v) {
  const R = (x, y, w, b, c) => { g.fillStyle = c; g.fillRect(Math.round(x), Math.round(y), w, b); };
  const rows = (s, x, y, pal) => s.forEach((r, j) => [...r].forEach((c, i) => c !== "." && R(x + i, y + j, 1, 1, pal[c])));
  const shade = (x, y, w) => { g.fillStyle = "rgba(40,16,24,.3)"; for (let j = -3; j <= 3; j++) { const q = Math.round(w * Math.sqrt(1 - j * j / 12)); g.fillRect(x - q, y + j, q * 2, 1); } };
  const n = k.place(), wx = k.pos / TPX, into = k.pos % TPLACE, T = k.clock;
  drawScene(g, v.rooms, n, wx);
  /* 路边的东西：上一站和前面两站 */
  const at = Math.floor(k.pos / TLEG);
  for (let m = at; m <= at + 1; m++) {
    const x = Math.round(k.screenX(m)), kind = k.kindAt(m), here = k.stop && k.stop.n === m, y = CATY; if (x < -30 || x > PW + 30) continue;
    if (kind === 0) { const q = Math.floor(m / 4) % 6; shade(x, y - 14, 6); R(x - 1, y - 38, 3, 25, "#7b4a2b"); R(x - 1, y - 38, 1, 25, "#b57e4b"); R(x - 9, y - 50, 19, 14, "#5a3320"); R(x - 8, y - 49, 17, 12, "#c58849"); R(x - 8, y - 49, 17, 1, "#e0b078"); rows(MAPI[q], x - 3, y - 47, MAPC); }
    if (kind === 1) { const i = k.friendAt(m), hop = here && k.stop.done && k.stop.t < 1 ? Math.abs(Math.sin(k.stop.t * Math.PI * 2)) * 5 : 0, fly = i === 2 ? 14 + Math.sin(T * 3) * 4 : 0; shade(x, y, i === 2 ? 4 : 9); drawFriend(g, i, x + (fly ? Math.cos(T * 2) * 4 : 0), y + 1 - hop - fly - (Math.sin(T * 3) > .92 && !fly ? 1 : 0), fly && Math.floor(T * 7) % 2); }
    if (kind === 2) { const dug = m < at || !here || k.stop.done && k.stop.t > .5, past = m * TLEG <= k.pos && dug;
      [[-7, 14, "#5e4230"], [-6, 12, "#8a6244"], [-4, 8, "#a87c56"], [-2, 4, "#c09468"]].forEach(([a, w, c], j) => past && j === 2 ? R(x - 4, y - 2, 8, 2, "#3a2620") : past && j > 2 ? 0 : R(x + a, y - j * 2, w, 2, c));
      if (!past) { const u = Math.floor(T * 4) % 4; [[-8, -9], [7, -12], [0, -15], [9, -4]].forEach(([a, b], j) => j === u && (R(x + a, y + b, 1, 3, "#fff6c8"), R(x + a - 1, y + b + 1, 3, 1, "#fff6c8"))); }
      if (here && k.stop.done && k.stop.t < 1.1) for (let j = 0; j < 7; j++) { const u = (k.stop.t * 2.4 + j / 7) % 1; R(x - 2 + (j - 3) * 3 * u, y - 3 - Math.sin(u * Math.PI) * (8 + j), 2, 2, j % 2 ? "#8a6244" : "#5e4230"); }
      if (here && k.stop.done && k.stop.t >= 1.1) { const G = GIFTPX[k.stop.id], u = Math.min(1, (k.stop.t - 1.1) * 3), gy = Math.round(y - 6 - 16 * u + Math.sin(T * 4)), cx = x - (G[0].length >> 1); for (let j = 0; j < 8; j++) { const a = j * Math.PI / 4 + Math.floor(T * 5) * .4; R(x + Math.cos(a) * 14, gy - 5 + Math.sin(a) * 12, 2, 2, k.stop.fresh ? "#ffe08a" : "#fff6dc"); } R(x - 9, gy - 13, 19, 15, "#5a3320"); R(x - 8, gy - 12, 17, 13, "#fff6dc"); R(x - 1, gy + 2, 3, 1, "#5a3320"); R(x, gy + 3, 1, 1, "#5a3320"); rows(G, cx, gy - 6 - (G.length >> 1), INK); } }
  }
  /* 天色；星星山本来就是夜里 */
  const dark = n === 5 ? 0 : v.hour < 6 || v.hour >= 19 ? "#7480bc" : v.hour >= 17 ? "#ffd8bc" : 0;
  if (dark) { g.globalCompositeOperation = "multiply"; R(0, 0, PW, PH, dark); g.globalCompositeOperation = "source-over"; }
  const t = Math.floor(T * 12) / 12, s = catSprite(k.cat, v, t), c = small("cat");
  shade(CATX, CATY, 14); c.cx.putImageData(new ImageData(s.data, CS, CS), 0, 0); g.drawImage(c, CATX - OX, CATY - OY + 1); drawMark(g, s, CATX, CATY, t);
  if (k.stop && k.stop.kind === 2 && k.stop.done && k.stop.t < 2) rows(GLYPH.h, Math.round(k.screenX(k.stop.n)) - 2, CATY - 30 - Math.round(k.stop.t * 5), INK);
  /* 换地方：走进暗场，再亮起来 */
  const fade = k.stop && k.stop.kind === 1 ? 1 - k.stop.t * 1.6 : into > TPLACE - 240 ? (into - TPLACE + 240) / 200 : 0;
  if (fade > 0) { g.fillStyle = `rgba(30,20,34,${Math.min(1, Math.ceil(fade * 6) / 6)})`; g.fillRect(0, 0, PW, PH); }
  /* 地图条 */
  R(52, 4, 216, 19, "#5a3320"); R(53, 5, 214, 17, "#e9d3a6"); R(53, 5, 214, 1, "#fff1cc"); R(53, 21, 214, 1, "#c9a36f");
  const mx = p => 64 + p * 32;
  for (let i = 0; i < 6; i++) { for (let j = 10; j < 30 && (i < 5 || j < 24); j += 4) R(mx(i) + j, 13, 2, 1, k.pos % 60000 / TPLACE > i + j / 32 ? "#c2524a" : "#b08a58"); g.globalAlpha = v.seen(i) ? 1 : .28; rows(MAPI[i], mx(i), 10, v.seen(i) ? MAPC : { ...MAPC, o: "#7b6a58", w: "#7b6a58", g: "#7b6a58", p: "#7b6a58", b: "#7b6a58", r: "#7b6a58", y: "#7b6a58", n: "#7b6a58" }); g.globalAlpha = 1; }
  const X = Math.round(mx(k.pos % 60000 / TPLACE)) + 2; rows(["f.....f", "ff...ff", "fffffff", "fefffef", "fefffef", ".fffff."], X - 2, 1 + (Math.floor(T * 3) % 2), { f: "#26242d", e: "#a6d65c" });
  if (k.over && k.over[3]) { const [, x, y, w, b] = k.over; [[x - 2, y - 2, 1, 1], [x + w + 1, y - 2, -1, 1], [x - 2, y + b + 1, 1, -1], [x + w + 1, y + b + 1, -1, -1]].forEach(([a, e, sx, sy]) => { for (let i = 0; i < 4; i++) { R(a + i * sx, e, 1, 1, "#fff6dc"); R(a, e + i * sy, 1, 1, "#fff6dc"); } }); }
}
if (typeof module !== "undefined") module.exports = { makeTrek, TLEG, CATX, CATY, FR, SAYS };
