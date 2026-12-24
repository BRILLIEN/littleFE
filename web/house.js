/* 猫的小屋。makeHouse() 只管规则和运动，不碰画面，可在 node 里测试；drawHouse() 只管画。
   逗猫棒的输入只有一个点 house.aim(x, y)：现在来自鼠标，以后换成板子的姿态。 */
const HW = 960, HH = 540, PLANE = 455, ROPE = 120;
const SPOT = { bed: [165, 480], window: [480, 378], post: [770, 408], rug: [500, 480], bowl: [330, 392], door: [-90, 440] };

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
    else if (k < .65) act("groom", r(3, 5));
    else if (k < .8) act("loaf", r(5, 10));
    else go([r(230, 850), r(410, 495)], "sit", r(3, 7));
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
  h.mood = () => ({ watch: "curious", stalk: "curious", crouch: "amazed", leap: "surprised", hold: "happy", miss: "puzzled", spent: "exhausted", sulk: "annoyed", eat: "content" })[cat.act];
  h.text = () => ({ walk: cat.then === "gone" ? "它要回板子里了" : "它在屋里溜达", sit: "它坐着看你", gaze: "它在看窗外", scratch: "它在磨爪子", eat: "它在吃东西", groom: "它在舔爪子", loaf: "它趴着发呆", sleep: "它在窝里睡觉", watch: "它盯着羽毛", stalk: "它悄悄靠近", crouch: "它要扑了", leap: "它扑过去了", hold: "抓到了，它不肯松口", miss: "没扑到", spent: "它玩累了，趴着歇一会儿", sulk: "老是扑不到，它不玩了，背对着你" })[cat.act] || "";
  /* 眼睛看哪里，-1..1 */
  h.gaze = (mx, my) => { const p = head(), x = h.wand ? f.x : mx, y = h.wand ? f.y : my; return [lim((x - p[0]) / 220, -1, 1), lim((y - p[1]) / 180, -1, 1)]; };
  h.hit = (x, y) => h.out && cat.act !== "gone" && Math.abs(x - cat.x) < 105 && y > cat.y - cat.z - 185 && y < cat.y + 15;
  return h;
}

/* ---------- 画面 ---------- */
function drawHouse(g, h, v) { /* v: {look, face, hour, gifts:[数量], pat, away} */
  const { cat, f, tip } = h, T = Math.PI * 2, col = i => "#" + v.look[i].toString(16).padStart(6, "0");
  const fur = col(0), cap = col(1), belly = col(2), pink = col(6), night = v.hour < 6 || v.hour >= 19, dusk = v.hour >= 17 && !night;
  const E = (x, y, a, b, c, rot = 0) => { g.fillStyle = c; g.beginPath(); g.ellipse(x, y, a, b, rot, 0, T); g.fill(); };
  const R = (x, y, w, b, c, rad = 0) => { g.fillStyle = c; g.beginPath(); g.roundRect(x, y, w, b, rad); g.fill(); };
  const P = (c, ...p) => { g.fillStyle = c; g.beginPath(); p.forEach((q, i) => i ? g.lineTo(...q) : g.moveTo(...q)); g.closePath(); g.fill(); };
  const L = (c, w, p) => { g.strokeStyle = c; g.lineWidth = w; g.lineCap = g.lineJoin = "round"; g.beginPath(); g.moveTo(p[0], p[1]); if (p.length === 8) g.bezierCurveTo(...p.slice(2)); else for (let i = 2; i < p.length; i += 2) g.lineTo(p[i], p[i + 1]); g.stroke(); };
  /* 房间 */
  R(0, 0, HW, 350, night ? "#4b5670" : "#a9cfc3"); R(0, 338, HW, 12, night ? "#e0d5c0" : "#fff6e2"); R(0, 350, HW, HH - 350, night ? "#8a6550" : "#d99e6a");
  g.globalAlpha = .18; for (let i = 0; i < 4; i++) R(0, 388 + i * 42, HW, 3, "#5b321a"); g.globalAlpha = 1;
  R(380, 60, 200, 210, night ? "#e0d5c0" : "#fff6e2", 8); R(394, 74, 172, 182, night ? "#1f2a4d" : dusk ? "#f7a96b" : "#7cc6ee", 4);
  if (night) { E(525, 115, 20, 20, "#ffe9a3"); [[420, 110], [450, 160], [500, 190], [425, 215]].forEach(s => E(s[0], s[1], 3, 3, "#fff")); }
  else { E(530, 115, 22, 22, "#ffe27a"); E(440, 180, 30, 12, "#fff"); E(462, 170, 22, 14, "#fff"); }
  R(475, 74, 10, 182, night ? "#e0d5c0" : "#fff6e2"); R(368, 266, 224, 14, night ? "#cbbd9f" : "#f0dfb8", 4);
  R(40, 170, 270, 12, "#9a5f38", 3); R(40, 96, 270, 12, "#9a5f38", 3);
  v.gifts.forEach((n, i) => n && gift(i, 62 + i % 6 * 45, i < 6 ? 96 : 170));
  E(500, 482, 190, 40, night ? "#7f4d56" : "#e98074"); E(500, 482, 150, 29, night ? "#a5646a" : "#f7b2a0");
  R(812, 130, 26, 270, "#d8b98a", 6); for (let i = 0; i < 9; i++) R(812, 150 + i * 27, 26, 5, "#b8925f"); R(755, 392, 140, 20, "#7a4a2c", 8); R(770, 118, 110, 18, "#e98074", 9);
  E(330, 402, 34, 10, "#b8433a"); R(299, 390, 62, 13, "#d9564a", 6); E(330, 390, 31, 8, "#8a5a35");
  const inBed = cat.act === "sleep" && h.out;
  E(165, 478, 112, 34, "#4f6d8f"); E(165, 470, 92, 24, "#dfe8ee");
  function gift(i, x, y) {
    g.save(); g.translate(x, y - 14);
    [() => { E(0, 0, 13, 7, "#c8702c", -.7); L("#7a3f16", 2, [-9, 9, 9, -8]); }, () => { E(0, 5, 13, 9, "#8d959c"); }, () => { E(0, 0, 6, 16, "#6fa8dc", .5); L("#fff", 2, [-7, 12, 6, -10]); },
     () => { E(0, 2, 12, 12, "#e2566f"); L("#ffb3c0", 2, [-9, -3, 9, 5]); L("#ffb3c0", 2, [-8, 6, 7, -6]); }, () => { E(0, 1, 9, 13, "#8a5a35"); L("#c89a6a", 2, [-6, -3, 6, -3]); L("#c89a6a", 2, [-7, 4, 7, 4]); },
     () => { P("#ffc9a8", [-14, -4], [0, -13], [14, -4], [4, 13], [-4, 13]); L("#d98a62", 2, [0, -9, 0, 9]); }, () => { E(-3, 2, 12, 6, "#7fb2c9"); P("#7fb2c9", [7, 2], [16, -5], [16, 9]); E(-9, 0, 2, 2, "#223"); },
     () => { [[-6, -6], [6, -6], [-6, 5], [6, 5]].forEach(p => E(p[0], p[1], 7, 7, "#4fa35a")); L("#33733d", 3, [0, 2, 3, 14]); }, () => { E(0, 2, 11, 11, "#69c8c0"); E(-4, -2, 3, 3, "#fff"); },
     () => star("#ffd34d"), () => { E(0, 1, 12, 12, "#f2b92e"); L("#8f6312", 2, [-9, 2, 9, 2]); E(0, 8, 2, 2, "#8f6312"); }, () => { E(0, 0, 13, 13, "#cfc4f2"); E(5, -3, 10, 10, "#f3efff"); }][i]();
    g.restore();
  }
  function star(c) { P(c, ...Array.from({ length: 10 }, (_, i) => { const r = i % 2 ? 6 : 14, a = i * Math.PI / 5; return [Math.sin(a) * r, -Math.cos(a) * r]; })); }

  if (v.away) { g.save(); g.translate(500, 470); g.rotate(-.08); R(-50, -32, 100, 60, "#fffaec", 3); L("#3b2214", 4, [-34, -16, 20, -16]); L("#3b2214", 4, [-34, -4, 30, -4]); E(26, 14, 8, 6, col(3)); [[14, 5], [22, 1], [30, 1], [38, 5]].forEach(p => E(p[0], p[1], 3, 4, col(3))); g.restore(); }
  if (h.out && cat.act !== "gone") drawCat();
  if (inBed) { g.fillStyle = "#3f5a79"; g.beginPath(); g.ellipse(165, 478, 112, 34, 0, .12, Math.PI - .12); g.ellipse(165, 468, 100, 26, 0, Math.PI - .12, .12, true); g.fill(); }
  if (h.wand) {
    L("#6d4527", 7, [tip.x * .7 + HW * .3 + 40, -30, tip.x, tip.y]);
    const sag = Math.max(0, ROPE - Math.hypot(f.x - tip.x, f.y - tip.y)) * .6;
    L("#fff", 2.5, [tip.x, tip.y, tip.x, tip.y + 30 + sag, f.x, f.y - 20 + sag * .5, f.x, f.y]);
    const a = Math.max(-1, Math.min(1, f.vx / 900));
    g.save(); g.translate(f.x, f.y); g.rotate(a); E(-8, 14, 8, 22, "#e2566f", .4); E(8, 14, 8, 22, "#ffd34d", -.4); E(0, 17, 8, 25, "#4aa3df"); E(0, 0, 7, 7, "#fff"); g.restore();
  }

  /* 比例：大头、大耳朵、小身子、短腿、长尾巴；纯色块，不描边 */
  function drawCat() {
    const s = .9 + (cat.y - 380) / 120 * .18, a = cat.act, t = h.clock, tail = Math.sin(t * (a === "crouch" || a === "watch" ? 7 : 2)) * 12;
    const solid = v.pat === 5, back2 = solid ? "#3a3745" : cap, soft = solid ? "#3a3745" : belly;
    g.globalAlpha = .2; if (!inBed) E(cat.x, cat.y + 2, 54 * s * (1 - cat.z / 500), 9 * s, "#2a1408"); g.globalAlpha = 1;
    g.save(); g.translate(cat.x, cat.y - cat.z); g.scale(cat.dir * s, s);
    const leg = (x, y, x2, y2, c = fur) => { L(c, 15, [x, y, x2, y2]); E(x2 + 3, y2 + 2, 9.5, 6, solid ? c : belly); };
    /* 尾巴：一条曲线，末端一截是另一种颜色 */
    const tl = (...p) => { L(solid ? fur : cap, 13, p); const q = u => [0, 1].map(i => (1 - u) ** 3 * p[i] + 3 * u * (1 - u) ** 2 * p[i + 2] + 3 * u * u * (1 - u) * p[i + 4] + u ** 3 * p[i + 6]); L(solid ? cap : belly, 13, [...q(.8), ...q(.9), ...q(1)]); };
    const marks = (x, y, w) => { if (v.pat === 1) for (let i = -1; i < 2; i++) L(cap, 6, [x + i * w, y, x + i * w + 2, y + 14]); else if (v.pat === 2) { E(x - w, y + 10, 16, 10, cap); E(x + w, y + 8, 11, 8, "#3a3336"); } };
    if (["walk", "stalk", "crouch", "leap", "miss", "hold", "watch", "eat"].includes(a)) {
      const low = a === "crouch" ? 9 : a === "stalk" ? 5 : 0, wig = a === "crouch" ? Math.sin(cat.t * 24) * 3 : 0, k = a === "walk" || a === "stalk" ? Math.sin(cat.step * 1.3) * 9 : 0, up = a === "leap";
      if (up) g.rotate(cat.rot);
      tl(-42, -38 + low * .5, -78, -34, -82 + tail * .3, -78 + tail, -62 + tail, -100);
      if (up) { leg(-32, -26, -58, -8, back2); leg(26, -30, 56, -42, back2); } else { leg(-24 + wig, -24 + low, -24 - k, -6, back2); leg(26, -24 + low, 26 - k, -6, back2); }
      E(-8 + wig * .5, -34 + low, 45, a === "crouch" ? 22 : 25, fur); marks(-18, -58 + low, 15); if (!solid) E(0, -22 + low, 32, 10, belly);
      if (up) { leg(-26, -22, -52, 2); leg(30, -26, 64, -28); } else { leg(-34 + wig, -24 + low, -34 + k, -4); leg(17, -24 + low, 17 + k, -4); }
      head(34, -76 + low * 1.6 + (a === "eat" ? 22 + Math.sin(t * 9) * 3 : 0), 54);
    } else if (a === "spent" || a === "loaf") {
      const flat = a === "spent", br = Math.sin(t * (flat ? 8 : 2)) * 1.5;
      tl(-42, -12, -72, -6, -88, -8 + tail * .2, -98, -16);
      E(-10, -20 - br / 2, 50, (flat ? 17 : 23) + br, fur); marks(-24, -40, 14);
      if (flat) { leg(-34, -8, -60, -4); leg(28, -8, 84, -3); } else E(34, -5, 15, 6, soft);
      head(32, flat ? -46 : -60, 54);
    } else if (a === "sleep") {
      const br = Math.sin(t * 1.6) * 1.5; E(-14, -28 - br / 2, 54, 26 + br, fur); marks(-30, -52, 14); head(24, -46, 54); tl(-60, -22, -62, 2, -10, 6, 32, -2);
    } else { /* 坐着；sulk 背对 */
      const back = a === "sulk";
      tl(back ? 6 : -18, -8, -46, 4, -76, -4 + tail * .5, -62, -34 + tail);
      E(0, -30, 29, 32, fur); marks(0, -50, 10);
      if (!back) { E(0, -26, 16, 21, soft); E(-11, -3, 11, 6, soft); E(11, -3, 11, 6, soft); }
      head(0, -92, 56, back);
      if (a === "scratch") { const k = Math.sin(t * 13) * 10; leg(16, -40, 44, -62 + k); leg(14, -36, 44, -56 - k); }
      if (a === "groom") { const k = Math.sin(t * 6) * 4; L(back2, 14, [18, -34, 26, -44, 18, -54 + k]); }
    }
    g.restore();
    function head(x, y, r, back) {
      for (const d of [-1, 1]) { /* 耳朵：又大又宽，尖端略朝外，边是弧的 */
        const ear = (k, c) => { const ax = x + d * r * .6, ay = y - r * .62; const q = (px, py) => [ax + (x + d * r * px - ax) * k, ay + (y + r * py - ay) * k];
          g.fillStyle = c; g.beginPath(); g.moveTo(...q(.98, -.1)); g.quadraticCurveTo(...q(1.16, -.8), ...q(1.04, -1.62)); g.quadraticCurveTo(...q(.5, -1.36), ...q(.08, -.86)); g.closePath(); g.fill(); };
        ear(1, solid ? fur : cap); if (!back) ear(.62, pink);
      }
      if (back) { E(x, y, r, r, fur); if (!solid) P(cap, [x - 26, y - 44], [x + 26, y - 44], [x, y + 8]); return; }
      g.save(); g.beginPath(); g.arc(x, y, r, 0, T); g.clip(); g.translate(x, y); g.scale(cat.dir, 1); /* 脸不镜像 */
      g.drawImage(v.face, -r * 1.02, -r * 1.02, r * 2.04, r * 2.04); g.restore();
    }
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
