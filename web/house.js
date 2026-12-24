/* 猫的小屋。makeHouse() 只管规则和运动，不碰画面，可在 node 里测试；drawHouse() 只管画。
   逗猫棒的输入只有一个点 house.aim(x, y)：现在来自鼠标，以后换成板子的姿态。 */
const HW = 960, HH = 540, PLANE = 455, ROPE = 120;
const SPOT = { bed: [150, 437], window: [483, 300], post: [828, 296], rug: [490, 455], bowl: [711, 322], plush: [792, 322], door: [-90, 430] };

function makeHouse(rand = Math.random) {
  const cat = { x: SPOT.door[0], y: 440, z: 0, dir: 1, act: "gone", t: 0, len: 1, step: 0, goal: null, then: "sit", stam: 1, rot: 0 };
  const tip = { x: 700, y: 120, gx: 700, gy: 120 }, f = { x: 700, y: 240, vx: 0, vy: 0, held: false };
  const h = { cat, tip, f, wand: false, out: false, catches: 0, misses: 0, row: 0, still: 0, speed: 0, clock: 0, events: [] };
  let jump = null;
  const r = (a, b) => a + rand() * (b - a), lim = (v, a, b) => v < a ? a : v > b ? b : v;
  const act = (a, len = 1) => { cat.act = a; cat.t = 0; cat.len = len; };
  const go = (spot, then, len) => { cat.goal = spot; cat.then = then; cat.thenLen = len; act("walk", 99); };
  const playing = () => ["watch", "stalk", "crouch", "leap", "hold", "miss", "spent", "sulk"].includes(cat.act);

  h.aim = (x, y) => { tip.gx = lim(x, 30, HW - 30); tip.gy = lim(y, 20, PLANE - 30); };
  h.enter = () => { h.out = true; cat.x = SPOT.door[0]; cat.y = SPOT.door[1]; cat.z = 0; cat.stam = 1; go(SPOT.rug, "sit", 3); };
  h.leave = () => { h.setWand(false); go(SPOT.door, "gone", 1); };
  h.setWand = on => {
    h.wand = on; h.row = 0; h.still = 0; f.held = false;
    if (on) { f.x = tip.x; f.y = Math.min(tip.y + ROPE, PLANE - 6); f.vx = f.vy = 0; if (h.out && cat.then !== "gone") act("watch"); }
    else if (playing()) { cat.z = 0; act("sit", 2); }
  };

  /* 猫闲着时自己安排 */
  function idle() {
    const k = rand();
    if (k < .2) go(SPOT.window, "gaze", r(5, 10));
    else if (k < .35) go(SPOT.post, "scratch", r(2.5, 4));
    else if (k < .45) go(SPOT.bowl, "eat", r(3, 5));
    else if (k < .55) go(SPOT.plush, "cuddle", r(8, 14));
    else if (k < .65) act("groom", r(3, 5));
    else if (k < .8) act("loaf", r(5, 10));
    else go([r(230, 850), r(330, 500)], "sit", r(3, 7));
  }
  function moveTo(x, y, v, dt) {
    const dx = x - cat.x, dy = y - cat.y, d = Math.hypot(dx, dy);
    if (Math.abs(dx) > 4) cat.dir = dx > 0 ? 1 : -1;
    if (d <= v * dt) { cat.x = x; cat.y = y; return true; }
    cat.x += dx / d * v * dt; cat.y += dy / d * v * dt; cat.step += v * dt / 26;
    return false;
  }
  function feather(dt) {
    const k = 1 - Math.exp(-dt * 18), ox = f.x, oy = f.y;
    tip.x += (tip.gx - tip.x) * k; tip.y += (tip.gy - tip.y) * k;
    if (f.held) {
      f.x = cat.x + cat.dir * 40; f.y = cat.y - cat.z - 38; f.vx = f.vy = 0;
    } else {
      f.vy += 1500 * dt; f.vx *= Math.exp(-dt * 1.6); f.vy *= Math.exp(-dt * 1.6);
      f.x += f.vx * dt; f.y += f.vy * dt;
      const dx = f.x - tip.x, dy = f.y - tip.y, d = Math.hypot(dx, dy);
      if (d > ROPE) { f.x = tip.x + dx / d * ROPE; f.y = tip.y + dy / d * ROPE; }
      if (f.y > PLANE - 6) f.y = PLANE - 6;
      f.x = lim(f.x, 10, HW - 10);
      f.vx = lim((f.x - ox) / dt, -2600, 2600); f.vy = lim((f.y - oy) / dt, -2600, 2600);
    }
    h.speed += (Math.hypot(f.vx, f.vy) - h.speed) * (1 - Math.exp(-dt * 6));
    h.still = h.speed < 40 ? h.still + dt : 0;
  }
  const head = () => [cat.x + cat.dir * 36, cat.y - cat.z - 70];
  function leap() {
    const err = Math.min(1, h.speed / 600) * 170; /* 甩得越快越扑不准 */
    const tx = lim(f.x + lim(f.vx, -500, 500) * .22 + r(-err, err), 60, HW - 60), up = lim(PLANE - (f.y + f.vy * .08), 0, 270);
    const high = up > 115, reach = lim(tx - cat.dir * 36 - cat.x, -270, 270);
    jump = { x0: cat.x, dx: high ? reach * 1.6 : reach, hz: high ? up - 70 : 30, T: high ? .62 : .42, hit: high ? 1.25 : 1 };
    cat.dir = tx >= cat.x ? 1 : -1; cat.stam -= .1; cat.chase = 0; act("leap", jump.T);
  }

  function play(dt) {
    const dx = f.x - cat.x, dist = Math.abs(dx);
    if (["watch", "stalk", "crouch"].includes(cat.act) && dist > 8) cat.dir = dx > 0 ? 1 : -1;
    switch (cat.act) {
    case "watch":
      if (cat.stam <= 0) { h.events.push("spent"); act("spent", 14); break; }
      if (h.still > 4) { act("groom", 99); break; }
      if (cat.t < .35 || h.speed < 60) break;
      if (dist > 230 && (cat.chase = (cat.chase || 0) + 1) <= 2) act("stalk"); /* 追两次还够不着，就急着扑 */
      else if (cat.t > cat.wait) act("crouch", r(.35, .8));
      break;
    case "stalk":
      moveTo(cat.x + Math.sign(dx) * 200, PLANE, h.speed > 500 ? 300 : 120, dt);
      cat.x = lim(cat.x, 60, HW - 60);
      if (dist < 190 || cat.t > 1.6) { act("watch"); cat.wait = r(0, .5); }
      break;
    case "crouch": if (cat.t > cat.len) leap(); break;
    case "leap": {
      const u = Math.min(1, cat.t / jump.T);
      cat.x = lim(jump.x0 + jump.dx * Math.min(1, u * jump.hit), 60, HW - 60); cat.z = 4 * jump.hz * u * (1 - u);
      cat.rot = (jump.hz > 60 ? -.7 : -.25) * (1 - 2 * u);
      const p = head();
      if (Math.hypot(p[0] - f.x, p[1] - f.y) < 36 || u > .5 && jump.hz < 60 && Math.hypot(cat.x + cat.dir * 45 - f.x, PLANE - 20 - f.y) < 40) f.held = true;
      if (u < 1) break;
      cat.z = 0; cat.rot = 0;
      if (f.held) { h.catches++; h.row = 0; h.events.push("catch"); act("hold", r(1.2, 2.2)); }
      else { h.misses++; h.row++; h.events.push("miss"); if (h.row >= 4) { h.row = 0; h.events.push("sulk"); act("sulk", 4); } else act("miss", .6); }
      break;
    }
    case "hold": /* 叼住不放；用力拽或过一会儿才松口 */
      if (cat.t > cat.len || cat.t > .5 && Math.hypot(tip.x - f.x, tip.y - f.y) > ROPE + 170) { f.held = false; act("watch"); cat.wait = r(.3, .9); }
      break;
    case "miss": case "sulk": if (cat.t > cat.len) { act("watch"); cat.wait = r(.1, .8); } break;
    case "spent": cat.stam = Math.min(.6, cat.stam + dt * .045); if (cat.t > cat.len) act("watch"); break;
    default: /* 正在做别的，被羽毛吸引过来 */
      if (cat.act === "groom" && h.still > 0) break;
      if (moveTo(cat.x, PLANE, 140, dt)) { cat.z = 0; act("watch"); cat.wait = r(0, .5); }
    }
    if (cat.act !== "leap") cat.y = playing() ? cat.y + (PLANE - cat.y) * (1 - Math.exp(-dt * 8)) : cat.y;
  }

  h.update = (dt, env = {}) => {
    h.clock += dt; cat.t += dt; cat.wait = cat.wait || 0;
    if (h.wand) feather(dt);
    if (!h.out) return;
    if (env.away) { h.setWand(false); act("gone"); cat.away = true; return; }
    if (cat.away) { cat.away = false; h.enter(); }
    if (cat.act === "walk") {
      if (cat.then === "gone") h.wand = false;
      if (!h.wand || cat.then === "gone") {
        if (env.asleep && cat.then !== "gone" && cat.then !== "sleep") go(SPOT.bed, "sleep", 9);
        if (moveTo(cat.goal[0], cat.goal[1], env.fast ? 2000 : cat.then === "gone" ? 230 : 115, dt)) {
          if (cat.then === "gone") { h.out = false; h.events.push("left"); }
          if (cat.then === "scratch") cat.dir = 1; else if (cat.then === "eat" || cat.then === "cuddle") cat.dir = -1;
          act(cat.then, cat.thenLen);
        }
        return;
      }
    }
    if (env.asleep) { if (h.wand) h.setWand(false); if (cat.act !== "sleep") go(SPOT.bed, "sleep", 9); return; }
    if (cat.act === "sleep") { act("sit", 2); return; }
    if (h.wand) play(dt);
    else { cat.stam = Math.min(1, cat.stam + dt * .03); if (cat.t > cat.len) idle(); }
  };
  h.mood = () => cat.act === "walk" && cat.then === "sleep" ? "sleepy" : ({ watch: "curious", stalk: "curious", crouch: "amazed", leap: "surprised", hold: "happy", miss: "puzzled", spent: "exhausted", sulk: "annoyed", eat: "content", cuddle: "comfy" })[cat.act];
  h.text = () => ({ walk: cat.then === "gone" ? "它要回板子里了" : "它在屋里溜达", sit: "它坐着看你", gaze: "它在看窗外", scratch: "它在磨爪子", eat: "它在吃东西", groom: "它在舔爪子", loaf: "它趴着发呆", cuddle: "它趴在大玩偶脚下，很安心", sleep: "它在窝里睡觉", watch: "它盯着羽毛", stalk: "它悄悄靠近", crouch: "它要扑了", leap: "它扑过去了", hold: "抓到了，它不肯松口", miss: "没扑到", spent: "它玩累了，趴着歇一会儿", sulk: "老是扑不到，它不玩了，背对着你" })[cat.act] || "";
  /* 眼睛看哪里，-1..1 */
  h.gaze = (mx, my) => { const p = head(), x = h.wand ? f.x : mx, y = h.wand ? f.y : my; return [lim((x - p[0]) / 220, -1, 1), lim((y - p[1]) / 180, -1, 1)]; };
  h.hit = (x, y) => h.out && cat.act !== "gone" && Math.abs(x - cat.x) < 105 && y > cat.y - cat.z - 185 && y < cat.y + 15;
  return h;
}

/* ---------- 画面：320×180 像素画，整体放大 ---------- */
const PW = 320, PH = 180, CS = 104, OX = 52, OY = 94, U = .235; /* 猫的精灵大小、脚底位置、曲线单位到像素 */
const HEADP = "M-54,-8C-62,-32-64,-58-54,-76C-50,-83-43,-81-39,-75C-30,-64-22,-52-16,-42C-6,-46 8,-46 18,-43C24,-55 34,-68 44,-79C49,-85 56,-83 58,-76C63,-54 62,-30 56,-10C63,4 64,20 56,32C46,46 24,50 2,50C-24,50-50,42-59,26C-63,14-60,2-54,-8Z";
const TORSO = "M40,-84C20,-84-10,-84-30,-77C-52,-71-63,-58-62,-42C-61,-27-40,-27-20,-27C0,-24 20,-24 36,-28C56,-34 66,-50 62,-66C58,-79 50,-84 40,-84Z";
const SITP = "M26,-110C22,-72 20,-46 21,-26C22,-16 25,-6 20,-1C16,5 5,5 0,-1C-4,4-12,4-16,-1C-28,2-46,2-54,-6C-63,-15-63,-32-58,-50C-53,-70-43,-90-35,-110Z";
const LOAFP = "M-70,-6C-83,-30-67,-62-34,-66C0,-71 40,-66 58,-44C73,-26 70,-4 56,0C20,6-50,6-70,-6Z";
const rgbOf = v => [v >> 16 & 255, v >> 8 & 255, v & 255];
const toward = (c, t, k) => c.map((v, i) => Math.round(v + (t[i] - v) * k));
/* 每种心情用哪种眼睛：[画法, 瞳孔大小, 上眼皮盖几行, 倾斜, 头顶符号] */
const EYES = { neutral: ["o", .68], happy: ["^"], sad: ["o", .74, 2, -1], angry: ["o", .4, 2, 1, "#"], surprised: ["o", .3, 0, 0, "!"], sleepy: ["o", .7, 5], asleep: ["u", 0, 0, 0, "z"], skeptical: ["o", .6, 3], curious: ["o", .82, 0, 0, "?"], love: ["h"], dizzy: ["@"], ouch: [">"], catnip: ["*", .86], pinkeye: ["w"], nauseous: ["@"], sick: ["o", .7, 4, -1], tired: ["o", .7, 4, -1], exhausted: ["-"], annoyed: ["o", .5, 4], furious: ["o", .34, 3, 1, "#"], rage: ["o", .24, 3, 1, "#"], swearing: [">", 0, 0, 0, "#"], indignant: ["o", .55, 2, 1], belligerent: ["o", .45, 3, 1], hurt: ["o", .84, 1, -1], disgusted: ["o", .5, 5], suspicious: ["o", .5, 5], cynical: ["o", .5, 4], afraid: ["o", .3], nervous: ["o", .4], despondent: ["."], lonely: ["o", .84, 1, -1], gloomy: ["o", .65, 5], dull: ["."], shy: ["o", .84, 1, -1], smug: ["o", .68, 4], bored: ["o", .6, 4], shocked: ["o", .2, 0, 0, "!"], dismayed: ["."], puzzled: ["o", .62, 0, 0, "?"], amazed: ["*", .86], cheeky: ["w"], content: ["^"], comfy: ["-"], yes: ["o", .76], no: ["-"], workout: ["*", .84], urge: ["o", .5, 3, 1, "!"], proud: ["^"] };
const GLYPH = {
  "^": ["..ccc..", ".c...c.", "c.....c"], u: ["c.....c", ".c...c.", "..ccc.."], "-": ["ccccccc"], ".": [".cc.", "cccc", "cccc", ".cc."],
  h: ["hh.hh", "hhhhh", "hhhhh", ".hhh.", "..h.."], "@": [".cccc..", "c....c.", "c.cc..c", "c.c.c.c", "c.....c", ".ccccc."],
  "!": ["mm", "mm", "mm", "..", "mm"], "?": [".mmm.", "m...m", "...m.", "..m..", ".....", "..m.."], "#": ["hh.hh", "h...h", ".....", "h...h", "hh.hh"], z: ["mmmm", "..m.", ".m..", "mmmm"]
};
const GIFTPX = [
  ["......o", "...ooO.", "..oOoo.", ".oOoo..", ".Ooo...", "O......"], [".......", "..aaa..", ".abbba.", "abbbbba", "aaaaaaa"], [".....bb", "...bBb.", "..bBbb.", ".bBbb..", ".Bb....", "w......"], [".......", "..rrr..", ".rRrRr.", ".RrRrr.", ".rrRrR.", "..rrr.."],
  ["...n...", "..nNn..", ".nNnNn.", ".NnNnN.", ".nNnNn.", "..nnn.."], ["...p...", ".pPpPp.", "pPpPpPp", "pPpPpPp", ".ppppp.", "..ppp.."], [".......", "..bbb.b", ".bBBbbb", "kbBbbbb", ".bbb..b"], [".gg.gg.", ".ggGgg.", "...G...", ".ggGgg.", ".gg.gg.", "....G.."],
  [".......", "..ttt..", ".tw.tt.", ".ttttt.", ".ttttT.", "..tTT.."], ["...y...", "...y...", ".yyYyy.", "..yYy..", ".yy.yy.", ".y...y."], ["...y...", "..yYy..", ".yYyyy.", ".yYyyy.", "yyyyyyy", "...n..."], ["..www..", ".wwvww.", ".wvvww.", ".wwwvw.", ".wwwww.", "..www.."]];
const INK = { o: "#c8702c", O: "#e9a04c", a: "#6f7680", b: "#6fa0cc", B: "#c4e2f2", r: "#c2524a", R: "#f0a09a", n: "#7b4a2b", N: "#b57e4b", p: "#d98a72", P: "#ffd2b4", k: "#26232e", g: "#4f8f4d", G: "#8cc063", t: "#4fb0a8", T: "#2f807c", w: "#ffffff", v: "#c0b4e6", y: "#e0a02c", Y: "#fff0a0", h: "#ee4a62", m: "#fff6dc" };

const small = (() => { const m = {}; return k => { if (!m[k]) { m[k] = document.createElement("canvas"); m[k].width = m[k].height = CS; m[k].cx = m[k].getContext("2d", { willReadFrequently: true }); } return m[k]; }; })();
const paths = {}, pathOf = d => paths[d] = paths[d] || new Path2D(d);

/* 把猫画成像素精灵：每一层先用圆润的曲线描出来，再取整成像素，最后统一加亮边和暗边 */
function catSprite(cat, v, t) {
  const look = v.look, solid = v.pat === 5, fur = rgbOf(look[0]), cap = rgbOf(look[1]), bel = rgbOf(look[2]), cl = rgbOf(look[4]);
  const far = toward(fur, solid ? [255, 255, 255] : [0, 0, 0], solid ? .07 : .18), a = cat.act, d = cat.dir;
  const out = new Uint8ClampedArray(CS * CS * 4), tone = new Int8Array(CS * CS), ink = small("ink").cx;
  const set = (x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= CS || y >= CS) return; const i = (y * CS + x) * 4; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; out[i + 3] = 255; };
  const rot = a === "leap" ? cat.rot : 0;
  const layer = (c, f, only) => { /* only: 只染已有的像素（花纹） */
    ink.setTransform(1, 0, 0, 1, 0, 0); ink.clearRect(0, 0, CS, CS); ink.setTransform(U * d, 0, 0, U, OX, OY); ink.rotate(rot);
    ink.fillStyle = ink.strokeStyle = "#000"; ink.lineCap = ink.lineJoin = "round"; f(ink);
    const m = ink.getImageData(0, 0, CS, CS).data;
    const on = (x, y) => x >= 0 && y >= 0 && x < CS && y < CS && m[(y * CS + x) * 4 + 3] > 125;
    /* 细的地方（小腿、尾巴）只在背光侧压一道暗边，不然看着像圆柱 */
    const thin = (x, y) => { let n = 1; for (let k = 1; k < 8 && on(x - k, y); k++) n++; for (let k = 1; k < 8 && on(x + k, y); k++) n++; return n < 8; };
    for (let y = 0, i = 0; y < CS; y++) for (let x = 0; x < CS; x++, i++) {
      if (!on(x, y)) { /* 新的一层在后面那层上投下一圈阴影，部位就分开了 */
        if (!only && out[i * 4 + 3] && (on(x - 1, y) || on(x, y - 1) || on(x - 1, y - 1) || on(x, y - 2))) tone[i] = -3;
        continue;
      }
      if (only && !out[i * 4 + 3]) continue;
      out[i * 4] = c[0]; out[i * 4 + 1] = c[1]; out[i * 4 + 2] = c[2]; out[i * 4 + 3] = 255;
      if (!only) tone[i] = !on(x, y - 1) || !on(x - 1, y) ? 3 : !on(x - 1, y - 2) || !on(x - 2, y - 1) ? 2 : !on(x - 2, y - 4) || !on(x - 3, y - 3) ? 1 : !on(x + 1, y) || !on(x, y + 1) ? -3 : !on(x + 2, y + 1) || !on(x + 1, y + 2) ? -2 : !on(x + 3, y + 3) || !on(x + 1, y + 4) ? -1 : 0;
      if (!only && thin(x, y)) tone[i] = !on(x - 1, y) ? 2 : !on(x + 1, y) ? -2 : 0;
    }
  };
  const fill = (p, x = 0, y = 0, sx = 1, sy = 1) => g => { g.save(); g.translate(x, y); g.scale(sx, sy); g.fill(pathOf(p)); g.restore(); };
  const curve = (w0, w1, p, u0 = 0) => g => { for (let i = Math.round(u0 * 22); i <= 22; i++) { const u = i / 22, q = 1 - u, k = [q * q * q, 3 * q * q * u, 3 * q * u * u, u * u * u]; g.beginPath(); g.arc(k[0] * p[0] + k[1] * p[2] + k[2] * p[4] + k[3] * p[6], k[0] * p[1] + k[1] * p[3] + k[2] * p[5] + k[3] * p[7], w0 + (w1 - w0) * u, 0, 7); g.fill(); } };
  const tail = p => { layer(solid ? fur : cap, curve(8, 6.5, p)); if (solid) layer(cap, curve(8, 6.5, p, .8)); };
  const paw = c => solid ? toward(c, [150, 140, 175], .34) : bel; /* 爪子浅一点 */
  /* 腿：从粗到细的一条曲线，末端是爪子。近侧的腿和身体并成一个轮廓（见 body），远侧的单独画、颜色深 */
  const limb = (w0, w1, p) => g => { curve(w0, w1, p)(g); g.beginPath(); g.ellipse(p[6] + 4, p[7], 12, 7.5, 0, 0, 7); g.fill(); };
  const toe = (c, p, x = 0) => layer(paw(c), g => { g.beginPath(); g.ellipse(p[6] + 5 + x, p[7] + 1, 11, 7, 0, 0, 7); g.fill(); }, true);
  /* 肌肉的轮廓线：只在身体里面，起头和收尾淡掉。深色毛用亮线，浅色毛用暗线 */
  const crease = (...p) => { const lit = fur[0] + fur[1] + fur[2] < 240 ? 1 : -1; let last = -1;
    for (let i = 0; i <= 40; i++) { const u = i / 40, q = 1 - u, k = [q * q * q, 3 * q * q * u, 3 * q * u * u, u * u * u], X = k[0] * p[0] + k[1] * p[2] + k[2] * p[4] + k[3] * p[6], Y = k[0] * p[1] + k[1] * p[3] + k[2] * p[5] + k[3] * p[7], c = Math.cos(rot), n = Math.sin(rot);
      const j = Math.round(OY + U * (n * X + c * Y)) * CS + Math.round(OX + d * U * (c * X - n * Y)); if (j !== last && out[j * 4 + 3]) tone[j] = lit * (u < .25 || u > .85 ? 1 : 2); last = j; } };
  const sw = Math.sin(t * (a === "crouch" || a === "watch" ? 7 : 2)) * 12;
  let H = [0, 0], back = false;
  const body = (p, x = [], legs = []) => { layer(fur, g => { fill(p, ...x)(g); legs.forEach(f => f(g)); }); if (v.pat === 1) layer(cap, g => { g.lineWidth = 9; for (let i = -1; i < 2; i++) { g.beginPath(); g.moveTo(i * 24 - 12, -90); g.lineTo(i * 24 - 16, -60); g.stroke(); } }, true); if (v.pat === 2) layer(cap, g => { g.beginPath(); g.ellipse(-34, -62, 28, 24, 0, 0, 7); g.fill(); }, true); };
  if (["walk", "stalk", "crouch", "leap", "miss", "hold", "watch", "eat"].includes(a)) {
    const low = a === "crouch" ? 20 : a === "stalk" ? 10 : 0, wig = a === "crouch" ? Math.sin(cat.t * 24) * 5 : 0, k = a === "walk" || a === "stalk" ? Math.sin(cat.step * 1.25) * 17 : 0, br = Math.sin(t * 2.4) * 1.5;
    tail([-54 + wig, -62 + low * .4, -84, -60, -88 + sw * .3, -104 + sw * .4, -74 + sw, -124]);
    if (a === "leap") {
      const n1 = [-46, -50, -52, -34, -70, -30, -80, -4], n2 = [36, -52, 62, -26, 92, -24, 122, -38];
      layer(far, limb(14, 7, [-34, -48, -44, -34, -66, -34, -86, -14])); layer(far, limb(12, 7, [44, -54, 74, -36, 104, -38, 136, -56]));
      body(TORSO, [], [limb(19, 7, n1), limb(15, 7, n2)]); toe(fur, n1); toe(fur, n2); crease(-28, -66, -22, -52, -30, -38, -46, -30); crease(24, -70, 18, -58, 24, -46, 38, -42);
    } else {
      const q = low * .8, n1 = [-42 + wig, -52 + q, -32, -34 + q * .6, -58 + k * .5, -26, -48 + k, -7], n2 = [36, -56 + q, 32, -38 + q * .6, 30 - k * .4, -24, 28 - k, -7];
      layer(far, limb(15, 7, [-28 + wig, -50 + q, -20, -34 + q * .6, -40 - k * .5, -26, -30 - k, -8])); layer(far, limb(12, 7, [44, -56 + q, 46, -38 + q * .6, 46 + k * .4, -24, 46 + k, -8]));
      body(TORSO, [wig, low + br], [limb(20, 7, n1), limb(15, 7, n2)]); toe(fur, n1); toe(fur, n2);
      crease(-28 + wig, -68 + q, -18 + wig, -56 + q, -20, -42 + q * .6, -32, -32 + q * .4); crease(20, -68 + q, 14, -56 + q, 16, -44 + q * .6, 21, -34 + q * .4);
    }
    H = a === "eat" ? [74, -46 + Math.sin(t * 9) * 4] : [66, -92 + low * 1.5 + br];
  } else if (a === "loaf" || a === "cuddle" || a === "spent" || a === "sleep") {
    const flat = a === "spent", br = Math.sin(t * (flat ? 7 : 1.8)) * .03;
    if (a !== "sleep") tail([-62, -12, -88, -4, -104, -8, -112, -20 + sw * .5]);
    const n1 = [30, -20, 48, -16, 66, -8, 84, -5], f = flat ? .78 : 1;
    if (flat) layer(far, limb(12, 7, [40, -20, 60, -16, 80, -10, 98, -8]));
    body(LOAFP, [0, 0, 1, f + br], flat ? [limb(14, 7, n1)] : []); crease(-42, -50 * f, -22, -46 * f, -14, -22 * f, -26, -6);
    if (flat) toe(fur, n1); else if (a !== "sleep") for (const x of [62, 40]) { layer(fur, g => { g.beginPath(); g.ellipse(x, -5, 13, 7.5, 0, 0, 7); g.fill(); }); toe(fur, [0, 0, 0, 0, 0, 0, x, -5]); }
    H = a === "sleep" ? [40, -46] : flat ? [52, -48] : [46, -72 + br * 40];
  } else {
    back = a === "sulk" || a === "gaze";
    tail(a === "gaze" ? [-30, -10, -78, 4, -90, -30, -76 + sw, -52] : [-46, -13, -82, 0, -108, -22, -90 + sw * .7, -62]);
    const up = Math.sin(t * 13) * 16, arm = [8, -92, 24, -84, 44, -92, 62, -114 + up];
    if (a === "scratch") layer(far, limb(12, 7, [12, -94, 30, -88, 48, -100, 62, -122 - up]));
    body(SITP, [], a === "scratch" ? [limb(15, 7, arm)] : []); if (!solid && !back) layer(bel, g => { g.beginPath(); g.ellipse(2, -46, 15, 34, 0, 0, 7); g.fill(); }, true);
    /* 坐着：后腿一段弧线，两条前腿从胸口往下慢慢分开 */
    crease(-44, -48, -20, -50, -10, -24, -24, -4);
    if (!back) { toe(fur, [0, 0, 0, 0, 0, 0, -9, -5]); toe(fur, [0, 0, 0, 0, 0, 0, 9, -5]); if (a !== "scratch") crease(4, -44, 6, -30, 5, -16, 5, -2); else toe(fur, arm); }
    H = [0, -150 + (a === "groom" ? 6 + Math.sin(t * 6) * 3 : Math.sin(t * 2) * 1.2)];
  }
  /* 头：和身体同色时连成一整块剪影 */
  layer(fur, fill(HEADP, ...H));
  if (!solid) layer(cap, g => { g.translate(...H); g.beginPath(); for (const s of [-1, 1]) { g.moveTo(s * 64, -28); g.lineTo(s * 56, -90); g.lineTo(s * 12, -40); g.closePath(); } g.fill(); if (v.pat === 0) { g.beginPath(); g.moveTo(-50, -46); g.quadraticCurveTo(0, -30 + (back ? 60 : 24), 50, -46); g.fill(); } else if (v.pat === 1) { g.lineWidth = 9; for (const i of [-1, 0, 1]) { g.beginPath(); g.moveTo(i * 17, -50); g.lineTo(i * 14, -26); g.stroke(); } } else if (v.pat === 2) { g.beginPath(); g.ellipse(-44, -30, 34, 30, 0, 0, 7); g.fill(); } }, true);
  if (!solid && !back) layer(bel, g => { g.beginPath(); g.ellipse(H[0], H[1] + 46, 28, 20, 0, 0, 7); g.fill(); }, true);
  if (a === "groom") { const k = Math.sin(t * 6) * 6; const p = [14, -62, 26, -66, 32, -84, 24, -106 + k]; layer(fur, limb(11, 7, p)); toe(fur, p); }
  if (a === "sleep") layer(solid ? toward(fur, [255, 255, 255], .12) : cap, curve(8, 7, [-64, -16, -60, 6, 0, 4, 44, -3]));
  if (a === "sleep" && solid) layer(cap, curve(8, 7, [-64, -16, -60, 6, 0, 4, 44, -3], .82));
  /* 按明暗上色：深色毛主要靠亮部显出体积，浅色毛主要靠暗部 */
  const dark = fur[0] + fur[1] + fur[2] < 240;
  for (let i = 0; i < CS * CS; i++) if (out[i * 4 + 3] && tone[i]) {
    const n = tone[i], c = [out[i * 4], out[i * 4 + 1], out[i * 4 + 2]], q = dark && c[0] + c[1] + c[2] < 330;
    const z = n > 0 ? toward(c, q ? [156, 146, 196] : [255, 252, 235], q ? [0, .1, .2, .36][n] : [0, .1, .2, .34][n]) : toward(c, q ? [4, 3, 8] : [96, 34, 44], q ? [0, .25, .45, .72][-n] : [0, .1, .2, .36][-n]);
    out[i * 4] = z[0]; out[i * 4 + 1] = z[1]; out[i * 4 + 2] = z[2];
  }
  /* 五官：直接按像素画，不镜像 */
  const cs = Math.cos(rot), sn = Math.sin(rot), at = (x, y) => [Math.round(OX + d * U * (cs * x - sn * y)), Math.round(OY + U * (sn * x + cs * y))];
  const stamp = (rows, x, y, c) => rows.forEach((r, j) => [...r].forEach((k, i) => k !== "." && set(x + i, y + j, k === "c" ? c : rgbOf(parseInt(INK[k].slice(1), 16)))));
  const line = solid || cl[0] + cl[1] + cl[2] > 400 ? [240, 228, 200] : cl, [hx, hy] = at(...H);
  if (!back) {
    const m = EYES[v.mood] || EYES.neutral, iris = rgbOf(look[7]), [gx, gy] = v.gaze || [0, 0], wow = v.mood === "shocked" || v.mood === "surprised", EW = wow ? 10 : 9, EH = wow ? 12 : 11; /* 震惊：眼睛瞪大，瞳孔缩成一个圆点，和板子上一样 */
    [-1, 1].forEach(s => {
      const [ex, ey] = at(H[0] + s * 26, H[1] + 10); let kind = m[0];
      if (kind === "w") kind = s < 0 ? "o" : "^";
      if (kind === ">") { stamp(s < 0 ? ["cc....", "..cc..", "....cc", "..cc..", "cc...."] : ["....cc", "..cc..", "cc....", "..cc..", "....cc"], ex - 3, ey - 2, line); return; }
      if (kind !== "o" && kind !== "*" && kind !== "h") { const q = GLYPH[kind]; stamp(q, ex - (q[0].length >> 1), ey - (q.length >> 1) + 1, line); return; }
      const pr = kind === "h" ? 0 : m[1] || .68, lid = m[2] || 0, tilt = m[3] || 0, px = Math.round(gx * (1 - pr) * 2), py = Math.round(gy * (1 - pr) * 2);
      for (let j = 0; j < EH; j++) for (let i = 0; i < EW; i++) {
        const x = (i + .5 - EW / 2) / (EW / 2), y = (j + .5 - EH / 2) / (EH / 2);
        if (x * x + y * y > 1.04 || j < lid + (tilt ? Math.max(0, tilt * -s * (i - 4)) * .6 : 0)) continue;
        const dx = Math.abs(i - px - 4.5), dy = Math.abs(j - py - 5.5);
        let c = kind === "h" ? [255, 255, 255] : y < -.45 ? toward(iris, [20, 40, 40], .42) : y > .5 ? toward(iris, [255, 255, 220], .5) : iris;
        const u = (i - px + .5 - EW / 2) / (EW / 2), w = (j - py + .5 - EH / 2) / (EH / 2), wide = pr < .45 && tilt ? pr * .75 : pr;
        if (wow) c = (v.mood === "shocked" ? dx < 1 && dy < 1 : dx < 2 && dy < 2 && dx + dy < 3) ? [18, 16, 23] : iris;
        else if (pr && (u / wide) ** 2 + (w / (tilt && pr < .45 ? .74 : Math.min(.86, pr * 1.08))) ** 2 <= 1.05) c = [18, 16, 23];
        set((wow ? ex - (s < 0 ? 6 : 3) : ex - 4) + i, ey - (EH >> 1) + j, c);
      }
      if (kind === "h") stamp(GLYPH.h, ex - 2, ey - 2, line);
      else { const wx = wow ? ex + (s < 0 ? -3 : 0) + px : ex - 2 + px, wy = wow ? ey - 2 + py : ey - 5 + Math.max(2, lid + 1) + py; if (v.mood !== "shocked") set(wx, wy, [255, 255, 255]); if (wow && v.mood !== "shocked") set(wx + 1, wy, [255, 255, 255]); if (pr > .45) { set(wx + 1, wy, [255, 255, 255]); set(wx, wy + 1, [255, 255, 255]); set(wx + 1, wy + 1, [255, 255, 255]); } if (kind === "*") { set(wx - 1, wy, [255, 255, 255]); set(wx, wy - 1, [255, 255, 255]); } if (pr > .6) set(ex + 2 + px, ey + 2 + py, [255, 255, 255]); }
    });
    if (solid) [[0, -6], [0, -5], [-1, -4], [0, -4], [1, -4], [-1, -3], [0, -3], [1, -3], [0, -2]].forEach(([x, y]) => set(hx + x, hy + y - 1, cap));
    const nose = rgbOf(look[3]); set(hx, hy + 7, nose); set(hx + 1, hy + 7, nose);
    if (["happy", "love", "proud", "surprised", "shocked", "workout"].includes(v.mood)) { set(hx, hy + 9, [196, 74, 74]); set(hx + 1, hy + 9, [196, 74, 74]); if (v.mood === "shocked") { set(hx, hy + 10, [240, 128, 120]); set(hx + 1, hy + 10, [240, 128, 120]); } }
    else [0, 1].forEach(x => set(hx + x, hy + 9, toward(line, fur, .2))); /* 嘴只有两个像素 */
    if (["happy", "love", "proud", "shy", "comfy", "content", "amazed"].includes(v.mood)) for (const s of [-1, 1]) for (let i = 0; i < 3; i++) set(hx + s * 10 + i - 1, hy + 9, rgbOf(look[6]));
  }
  /* 配饰 */
  const wear = look[12], q = (n, f) => wear === n && f(), dot = (x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) set(hx + x + i, hy + y + j, rgbOf(c)); };
  q(1, () => { dot(-13, -9, 27, 4, 0xc2403a); dot(-13, -8, 27, 1, 0xffffff); }); q(2, () => { dot(-9, 11, 19, 2, 0xc2403a); dot(-1, 11, 4, 4, 0xf2c14a); dot(0, 13, 1, 1, 0x7b4a2b); });
  q(3, () => { dot(-12, -12, 2, 6, 0xf58eac); dot(-14, -10, 6, 2, 0xf58eac); dot(-12, -10, 2, 2, 0xf2c14a); }); q(6, () => { dot(-5, -14, 11, 4, 0xf2c14a); [-5, 0, 5].forEach(x => dot(x, -16, 1, 2, 0xffe08a)); dot(0, -12, 1, 1, 0xc2403a); });
  if (!back) { q(4, () => [-6, 6].forEach(x => { for (let i = 0; i < 44; i++) { const r = i / 7; set(hx + x + Math.round(Math.cos(r) * 6.2), hy + 2 + Math.round(Math.sin(r) * 7), [236, 190, 96]); } })); q(5, () => { dot(9, 7, 1, 5, 0xffd34d); dot(7, 8, 5, 1, 0xffd34d); dot(8, 9, 3, 2, 0xffd34d); }); }
  return { data: out, mark: back ? 0 : (EYES[v.mood] || [])[4], hx, hy };
}

/* v: {look, mood, gaze, hour, gifts:[数量], pat, away, rooms:{day,dusk,night}} */
function drawHouse(g, h, v) {
  const { cat, f, tip } = h, px = n => Math.round(n / 3), when = v.hour < 6 || v.hour >= 19 ? "night" : v.hour >= 17 ? "dusk" : "day", room = v.rooms[when];
  const R = (x, y, w, b, c) => { g.fillStyle = c; g.fillRect(Math.round(x), Math.round(y), w, b); };
  const sprite = (rows, x, y) => rows.forEach((r, j) => [...r].forEach((k, i) => k !== "." && R(x + i, y + j, 1, 1, INK[k])));
  const line = (x0, y0, x1, y1, w, c) => { const n = Math.max(1, Math.ceil(Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0)))); for (let i = 0; i <= n; i++) R(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, w, w, c); };
  const shade = (x, y, w) => { g.fillStyle = "rgba(40,16,24,.3)"; for (let j = -3; j <= 3; j++) { const q = Math.round(w * Math.sqrt(1 - j * j / 12)); g.fillRect(x - q, y + j, q * 2, 1); } };
  if (room && room.complete) g.drawImage(room, 0, 0); else R(0, 0, PW, PH, "#b9793f");
  v.gifts.forEach((n, i) => n && sprite(GIFTPX[i], [57, 66, 75, 87, 96, 105][i % 6], (i < 6 ? 64 : 78) - GIFTPX[i].length));
  if (v.away) { shade(163, 156, 17); R(148, 138, 30, 18, "#c9b68e"); R(147, 137, 30, 18, "#fff6dc"); R(151, 141, 16, 1, "#6b3f24"); R(151, 144, 21, 1, "#6b3f24"); R(151, 147, 9, 1, "#6b3f24"); R(167, 149, 4, 3, "#c2524a"); [166, 168, 170, 172].forEach((x, i) => R(x, i % 3 ? 146 : 147, 1, 2, "#c2524a")); }
  if (h.out && cat.act !== "gone") {
    const t = Math.floor(h.clock * 12) / 12, s = catSprite(cat, v, t), c = small("cat"), X = px(cat.x), Y = px(cat.y - cat.z), bed = cat.act === "sleep";
    if (!bed) shade(X, px(cat.y), Math.round(19 - cat.z / 30));
    c.cx.putImageData(new ImageData(s.data, CS, CS), 0, 0); g.drawImage(c, X - OX, Y - OY + 1);
    if (bed && room && room.complete) g.drawImage(room, 14, 149, 72, 14, 14, 149, 72, 14);
    if (s.mark) { const rise = s.mark === "z" ? Math.floor(t * 2) % 4 : 0; const m = GLYPH[s.mark], x = X - OX + s.hx + (s.mark === "z" ? 10 + rise * 2 : 15), y = Y - OY + s.hy - 20 - rise * 2; g.globalAlpha = .55; m.forEach((r, j) => [...r].forEach((k, i) => k !== "." && R(x + i + 1, y + j + 1, 1, 1, "#3a1d20"))); g.globalAlpha = 1; sprite(m, x, y); }
  }
  if (h.wand) {
    const tx = tip.x / 3, ty = tip.y / 3, fx = f.x / 3, fy = f.y / 3;
    line(tx * .7 + PW * .3 + 13, -4, tx, ty, 2, "#5a3320"); line(tx * .7 + PW * .3 + 13, -5, tx, ty - 1, 1, "#b57e4b");
    const sag = Math.max(0, ROPE - Math.hypot(f.x - tip.x, f.y - tip.y)) / 5; let a = [tx, ty];
    for (let i = 1; i <= 10; i++) { const u = i / 10, b = [tx + (fx - tx) * u, ty + (fy - ty) * u + sag * 4 * u * (1 - u)]; line(...a, ...b, 1, "#fff6dc"); a = b; }
    const an = Math.max(-1, Math.min(1, f.vx / 900)); [[.45, "#c2524a", "#f0a09a"], [-.45, "#e0a02c", "#ffe08a"], [0, "#3f7fb5", "#a3d0ee"]].forEach(([o, c, l]) => { const q = an + o, sx = -Math.sin(q), sy = Math.cos(q); line(fx, fy, fx + sx * 12, fy + sy * 12, 3, c); line(fx + sx * 2, fy + sy * 2, fx + sx * 10, fy + sy * 10, 1, l); }); R(fx - 1, fy - 1, 4, 3, "#fff6dc");
  }
}
/* 猫出门后，板子屏幕上的空窝 */
function drawNest(g, wand, ang) {
  const E = (x, y, a, b, c) => { g.fillStyle = c; g.beginPath(); g.ellipse(x, y, a, b, 0, 0, 7); g.fill(); };
  g.fillStyle = "#2b3446"; g.fillRect(0, 0, 466, 466);
  E(233, 300, 170, 72, "#4f6d8f"); E(233, 284, 138, 48, "#dfe8ee"); E(233, 294, 76, 22, "#c3d0da");
  [[150, 120], [205, 88], [262, 116], [318, 84]].forEach(([x, y]) => { E(x, y, 11, 9, "#6f7d94"); [-11, -4, 4, 11].forEach((d, i) => E(x + d, y - (i % 3 ? 15 : 10), 4, 5, "#6f7d94")); });
  if (wand) { g.save(); g.translate(233, 200); g.rotate(ang); g.strokeStyle = "#fff"; g.lineWidth = 4; g.beginPath(); g.moveTo(0, -60); g.lineTo(0, 20); g.stroke(); E(-14, 48, 13, 34, "#e2566f"); E(14, 48, 13, 34, "#ffd34d"); E(0, 54, 13, 38, "#4aa3df"); g.restore(); }
}
if (typeof module !== "undefined") module.exports = { makeHouse, HW, HH, PLANE, ROPE, SPOT };
