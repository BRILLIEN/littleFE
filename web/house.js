/* 猫的小屋。makeHouse() 只管规则和运动，不碰画面，可在 node 里测试；drawHouse() 只管画。
   逗猫棒的输入只有一个点 house.aim(x, y)：现在来自鼠标，以后换成板子的姿态。 */
const HW = 960, HH = 540, PLANE = 455, ROPE = 120;
const SPOT = {
  bed: [150, 437], post: [834, 296], rug: [490, 455], bowl: [708, 322], doll: [792, 322], door: [-90, 430], tv: [744, 348], fridge: [84, 330], shelf: [306, 325], plant: [512, 312],
  /* 要跳上去的地方：先走到前面，再一段一段跳。第三个数是离地高度 */
  tank: [477, 342], bubble: [840, 402],
  box: { from: [300, 402], up: [[303, 376, 10]] }, piano: { from: [785, 384], up: [[785, 372, 45]] }, sofa: { from: [858, 505], up: [[850, 490, 46]] },
  sill: { from: [507, 325], up: [[507, 288, 114]] }, tree: { from: [852, 330], up: [[915, 294, 120], [885, 294, 204]] }, side: { from: [678, 330], up: [[681, 291, 73]] },
};
/* 可以点的东西，像素坐标 [x, y, 宽, 高]，前面的优先 */
const HOT = [["lamp", 19, 11, 14, 16], ["fridge", 5, 27, 42, 70], ["gift", 56, 52, 58, 26], ["shelf", 53, 7, 64, 89], ["curtain", 120, 7, 15, 56], ["curtain", 186, 7, 17, 56], ["window", 135, 12, 51, 50],
  ["doll", 240, 40, 23, 33], ["tv", 205, 17, 42, 27], ["plant", 176, 58, 27, 38], ["bowl", 211, 95, 23, 13], ["tree", 272, 28, 46, 9], ["tree", 291, 56, 27, 10], ["post", 272, 37, 46, 58], ["bed", 15, 132, 71, 31]];
/* 商店买来的东西摆在哪：商品编号、名字、像素坐标。灯串挂在墙上 */
const FURN = [[4, "box", 84, 104, 33, 22], [6, "bubble", 292, 108, 20, 20], [7, "piano", 240, 98, 43, 25], [8, "lights", 118, 0, 152, 8], [9, "sofa", 262, 132, 48, 31], [10, "tank", 128, 76, 28, 32]];
const GIFTX = [57, 66, 75, 87, 96, 105];

function makeHouse(rand = Math.random) {
  const cat = { x: SPOT.door[0], y: 440, z: 0, dir: 1, act: "gone", t: 0, len: 1, step: 0, goal: null, then: "sit", stam: 1, rot: 0 };
  const tip = { x: 700, y: 120, gx: 700, gy: 120 }, f = { x: 700, y: 240, vx: 0, vy: 0, held: false };
  const room = { tv: 0, curtain: false, lamp: true, fridge: 0, food: 3, doll: 0, plant: 0, bird: 0, shelf: 0, toy: null, treats: 0, yarn: { x: 729, y: 486, vx: 0, vy: 0, roll: 0 },
    lights: true, bubbles: 0, keys: 0, meal: -1, mouse: { x: 640, y: 500, vx: 0, vy: 0, run: 0, turn: 0 } };
  const h = { cat, tip, f, room, over: null, wand: false, out: false, catches: 0, misses: 0, row: 0, still: 0, speed: 0, clock: 0, events: [], own: [], pantry: null };
  let jump = null;
  const r = (a, b) => a + rand() * (b - a), lim = (v, a, b) => v < a ? a : v > b ? b : v;
  const act = (a, len = 1) => { cat.act = a; cat.t = 0; cat.len = len; };
  /* 跳：从现在的位置跳到 to，落地后做 next */
  const hop = (to, next) => { cat.hop = { x: cat.x, y: cat.y, z: cat.z, to, next }; if (Math.abs(to[0] - cat.x) > 6) cat.dir = to[0] > cat.x ? 1 : -1; act("hop", .5); };
  const down = next => hop([lim(cat.x, 60, HW - 60), cat.y < 340 ? 335 : Math.min(510, cat.y + 26), 0], next);
  const go = (spot, then, len) => {
    if (cat.perch) { down(() => go(spot, then, len)); return; }
    cat.goal = spot.up ? spot.from : spot; cat.up = spot.up || []; cat.then = then; cat.thenLen = len; act("walk", 99);
  };
  /* 到地方了：该跳的跳上去，再开始做事 */
  const arrive = (i = 0) => {
    if (i < cat.up.length) { hop(cat.up[i], () => arrive(i + 1)); return; }
    const a = cat.then; if (["scratch", "cuddle", "bat", "keys", "pop"].includes(a)) cat.dir = 1; else if (a === "eat" || a === "empty" || a === "lounge" || a === "fish" || a === "sofa") cat.dir = -1;
    if (a === "eat" && !room.food) { act("empty", 4); return; }
    act(a, cat.thenLen);
  };
  /* 点了家具，猫过来。睡着、在玩逗猫棒、要出门时不来 */
  const free = () => h.out && !h.wand && !h.asleep && cat.act !== "gone" && cat.then !== "gone";
  const come = fn => { if (!free()) return false; if (cat.act === "hop") cat.hop.next = fn; else fn(); return true; };
  const chase = (prey = room.yarn) => { if (cat.perch) { down(() => chase(prey)); return; } cat.prey = prey; cat.bats = 0; cat.then = "sit"; act("chase", 14); };
  const playing = () => ["watch", "stalk", "crouch", "leap", "hold", "miss", "spent", "sulk"].includes(cat.act);

  h.aim = (x, y) => { tip.gx = lim(x, 30, HW - 30); tip.gy = lim(y, 20, PLANE - 30); };
  h.enter = () => { h.out = true; cat.x = SPOT.door[0]; cat.y = SPOT.door[1]; cat.z = 0; cat.perch = null; cat.stam = 1; go(SPOT.rug, "sit", 3); };
  h.leave = () => { h.setWand(false); go(SPOT.door, "gone", 1); };
  h.setWand = on => {
    h.wand = on; h.row = 0; h.still = 0; f.held = false;
    if (on) { f.x = tip.x; f.y = Math.min(tip.y + ROPE, PLANE - 6); f.vx = f.vy = 0; if (h.out && cat.then !== "gone" && !cat.perch && cat.act !== "hop") act("watch"); }
    else if (playing()) { cat.z = 0; act("sit", 2); }
  };

  /* 用买来的东西 */
  function use(m) {
    if (m === "box") go(SPOT.box, "box", r(8, 13)); else if (m === "sofa") go(SPOT.sofa, "sofa", r(9, 14)); else if (m === "tank") go(SPOT.tank, "fish", r(6, 10));
    else if (m === "piano") go(SPOT.piano, "keys", r(3, 5)); else if (m === "bubble") go(SPOT.bubble, "pop", 5); else { room.mouse.run = 6; chase(room.mouse); }
  }

  /* 猫闲着时自己安排 */
  function idle() {
    const mine = ["box", "piano", "sofa", "tank", "mouse"].filter(m => h.own[{ box: 4, mouse: 5, piano: 7, sofa: 9, tank: 10 }[m]]);
    if (mine.length && rand() < .1 + mine.length * .07) { use(mine[Math.floor(rand() * mine.length)]); return; }
    const k = rand();
    if (cat.perch && k < .3) { act("groom", r(3, 5)); return; }
    if (k < .13) go(SPOT.sill, "gaze", r(6, 12));
    else if (k < .24) go(SPOT.tree, "lounge", r(8, 14));
    else if (k < .33) go(SPOT.post, "scratch", r(2.5, 4));
    else if (k < .42) go(SPOT.bowl, "eat", r(3, 5));
    else if (k < .52) go(SPOT.side, "cuddle", r(8, 14));
    else if (k < .6 && room.tv < 3) go(SPOT.tv, "tv", r(6, 11));
    else if (k < .68) chase();
    else if (k < .76) act("groom", r(3, 5));
    else if (k < .86) act("loaf", r(5, 10));
    else go([r(230, 850), r(340, 500)], "sit", r(3, 7));
  }
  function moveTo(x, y, v, dt) {
    const dx = x - cat.x, dy = y - cat.y, d = Math.hypot(dx, dy);
    if (Math.abs(dx) > 4) cat.dir = dx > 0 ? 1 : -1;
    if (d <= v * dt) { cat.x = x; cat.y = y; return true; }
    cat.x += dx / d * v * dt; cat.y += dy / d * v * dt; cat.step += v * dt / 19;
    return false;
  }
  function feather(dt) {
    const k = 1 - Math.exp(-dt * 18), ox = f.x, oy = f.y;
    tip.x += (tip.gx - tip.x) * k; tip.y += (tip.gy - tip.y) * k;
    if (f.held) {
      f.x = cat.x + cat.dir * 29; f.y = cat.y - cat.z - 28; f.vx = f.vy = 0;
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
  const head = () => [cat.x + cat.dir * 26, cat.y - cat.z - 52];
  function leap() {
    const err = Math.min(1, h.speed / 600) * 170; /* 甩得越快越扑不准 */
    const tx = lim(f.x + lim(f.vx, -500, 500) * .22 + r(-err, err), 60, HW - 60), up = lim(PLANE - (f.y + f.vy * .08), 0, 270);
    const high = up > 115, reach = lim(tx - cat.dir * 26 - cat.x, -270, 270);
    jump = { x0: cat.x, dx: high ? reach * 1.6 : reach, hz: high ? up - 52 : 26, T: high ? .62 : .42, hit: high ? 1.25 : 1 };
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
      if (Math.hypot(p[0] - f.x, p[1] - f.y) < 36 || u > .5 && jump.hz < 60 && Math.hypot(cat.x + cat.dir * 33 - f.x, PLANE - 16 - f.y) < 40) f.held = true;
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

  /* 会动的东西 */
  const kick = (vx, vy) => { room.yarn.vx = vx; room.yarn.vy = vy; };
  function props(dt) {
    for (const k of ["fridge", "doll", "plant", "bird", "shelf", "bubbles"]) room[k] = Math.max(0, room[k] - dt);
    room.treats = Math.max(0, room.treats - dt / 60);
    const y = room.yarn, q = Math.exp(-dt * 1.8);
    y.vx *= q; y.vy *= q; y.x += y.vx * dt; y.y += y.vy * dt; y.roll += y.vx * dt / 14;
    if (y.x < 40 || y.x > HW - 40) { y.x = lim(y.x, 40, HW - 40); y.vx *= -.7; }
    if (y.y < 345 || y.y > 515) { y.y = lim(y.y, 345, 515); y.vy *= -.7; }
  }
  /* 发条老鼠：上了发条自己跑，隔一会儿换个方向 */
  function mouse(dt) {
    const m = room.mouse; if (m.run <= 0) return;
    m.run -= dt; if ((m.turn -= dt) <= 0) { const a = r(0, 6.28); m.vx = Math.cos(a) * 270; m.vy = Math.sin(a) * 110; m.turn = r(.5, 1.3); }
    m.x += m.vx * dt; m.y += m.vy * dt;
    if (m.x < 60 || m.x > HW - 60) { m.x = lim(m.x, 60, HW - 60); m.vx *= -1; }
    if (m.y < 350 || m.y > 512) { m.y = lim(m.y, 350, 512); m.vy *= -1; }
  }
  function chasing(dt) {
    const y = cat.prey, dx = y.x - cat.x;
    cat.dir = dx > 0 ? 1 : -1;
    if (cat.t > cat.len) { act("loaf", 5); return; }
    if (Math.abs(dx) < 46 && Math.abs(y.y - cat.y) < 26) { cat.yarn = true; y.vx *= .2; y.vy *= .2; if (y.run) y.run = 0; act("bat", .45); return; }
    moveTo(lim(y.x - cat.dir * 34, 40, HW - 40), y.y, 260, dt);
  }
  /* 鼠标或手指在哪样东西上 */
  h.spot = (x, y) => {
    if (Math.hypot(x - room.yarn.x, y - 6 - room.yarn.y) < 26) return ["yarn", room.yarn.x / 3 - 7, room.yarn.y / 3 - 8, 14, 14];
    if (h.own[5] && Math.hypot(x - room.mouse.x, y - 9 - room.mouse.y) < 28) return ["mouse", room.mouse.x / 3 - 9, room.mouse.y / 3 - 10, 18, 12];
    const b = FURN.find(([id, , a, b, c, d]) => h.own[id] && x >= a * 3 && x < (a + c) * 3 && y >= b * 3 && y < (b + d) * 3); if (b) return b.slice(1);
    const s = HOT.find(([, a, b, c, d]) => x >= a * 3 && x < (a + c) * 3 && y >= b * 3 && y < (b + d) * 3);
    return s || (y > 330 ? ["floor", 0, 0, 0, 0] : null);
  };
  /* 点一下。gifts 是每种礼物的数量，names 是名字。返回一句话说明发生了什么 */
  h.poke = (x, y, gifts = [], names = []) => {
    const s = h.spot(x, y), zz = h.asleep && h.out && cat.act !== "gone" ? "，它还在睡" : "";
    if (!s) return "";
    switch (s[0]) {
    case "lamp": room.lamp = !room.lamp; return room.lamp ? "台灯开了" : "台灯关了";
    case "curtain": room.curtain = !room.curtain; return room.curtain ? "窗帘拉上了" : "窗帘拉开了";
    case "window": room.curtain = false; room.bird = 12; return come(() => go(SPOT.sill, "gaze", 9)) ? "窗外来了一只小鸟，它跳上窗台看" : "窗外来了一只小鸟" + zz;
    case "tv": room.tv = (room.tv + 1) % 4; return ["电视在放游戏", "电视在放小鸟", "电视在放鱼缸", "电视关了"][room.tv] + (room.tv < 3 && come(() => go(SPOT.tv, "tv", 9)) ? "，它过来看" : room.tv < 3 ? zz : "");
    case "fridge": {
      room.fridge = 3.5;
      if (h.pantry) { /* 吃的要去商店买 */
        if (room.treats > 2) return "它今天吃够了，过会儿再给";
        if (!free()) return "冰箱打开了" + zz;
        const id = h.pantry(); if (id < 0) return "冰箱空了，带它去商店买点吃的吧";
        room.meal = id; room.treats++; come(() => go(SPOT.fridge, "treat", 3.5)); return "冰箱一响，它就跑来了";
      }
      if (room.treats > 2) return "它今天的小鱼干吃够了，过会儿再给";
      return come(() => { room.treats++; go(SPOT.fridge, "treat", 3.5); }) ? "冰箱一响，它就跑来要小鱼干" : "冰箱打开了" + zz;
    }
    case "shelf": room.shelf = 1.2; return come(() => go(SPOT.shelf, "peek", 4)) ? "它也来看你的收藏" : "你的收藏晃了一下" + zz;
    case "gift": {
      let c = 0; GIFTX.forEach((g, k) => { if (x / 3 >= g - 1) c = k; });
      const i = c + (y / 3 < 65 ? 0 : 6), name = names[i] || "礼物";
      if (!gifts[i]) return "这一格还空着，等它叼礼物回来";
      return come(() => { room.toy = { i }; go(SPOT.shelf, "bat", 5); }) ? `你拿出了${name}，它玩了起来` : `${name}，它带回来的` + zz;
    }
    case "doll": room.doll = 1.4; return come(() => go(SPOT.side, "cuddle", 10)) ? "玩偶晃了晃，它跳上来挨着坐" : "玩偶晃了晃" + zz;
    case "plant": room.plant = 1.2; return come(() => go(SPOT.plant, "bat", 2.5)) ? "叶子沙沙响，它伸爪去拨" : "叶子沙沙响" + zz;
    case "bowl": room.food = 3; return come(() => go(SPOT.bowl, "eat", 4)) ? "添好猫粮了，它来吃" : "添好猫粮了" + zz;
    case "tree": return come(() => go(SPOT.tree, "lounge", 12)) ? "它跳上猫爬架" : "这是它的猫爬架" + zz;
    case "post": return come(() => go(SPOT.post, "scratch", 3.5)) ? "它去磨爪子" : "这是它的猫抓柱" + zz;
    case "box": return come(() => use("box")) ? "它钻进纸箱里了" : "它的纸箱" + zz;
    case "sofa": return come(() => use("sofa")) ? "它窝到沙发上去了" : "它的懒人沙发" + zz;
    case "tank": return come(() => use("tank")) ? "它凑过来看鱼" : "小鱼游来游去" + zz;
    case "piano": return come(() => use("piano")) ? "它跳上去踩琴键了" : "小钢琴" + zz;
    case "lights": room.lights = !room.lights; return room.lights ? "串灯亮了" : "串灯关了";
    case "bubble": room.bubbles = 7; return come(() => use("bubble")) ? "泡泡飘起来了，它跑来扑" : "泡泡飘起来了" + zz;
    case "mouse": room.mouse.run = 6; return come(() => chase(room.mouse)) ? "上好发条，老鼠跑了，它追了上去" : "老鼠满屋跑" + zz;
    case "bed": return come(() => go(SPOT.bed, "nap", 9)) ? "它回窝里眯一会儿" : zz ? "它在窝里睡得正香" : "这是它的窝";
    case "yarn": kick((x < room.yarn.x ? 1 : -1) * r(320, 520), r(-140, 140)); return come(() => chase()) ? "毛线球滚走了，它追了上去" : "毛线球滚走了" + zz;
    default: return come(() => go([lim(x, 60, HW - 60), lim(y, 335, 510)], "sit", 5)) ? "它走过来了" : "";
    }
  };

  h.update = (dt, env = {}) => {
    h.clock += dt; cat.t += dt; cat.wait = cat.wait || 0;
    h.asleep = !!env.asleep;
    if (h.wand) feather(dt);
    props(dt); mouse(dt); if (cat.act === "keys") room.keys += dt;
    if (!h.out) return;
    if (env.away) { h.setWand(false); cat.perch = null; cat.z = cat.rot = 0; act("gone"); cat.away = true; return; }
    if (cat.away) { cat.away = false; h.enter(); }
    if (cat.act === "hop") {
      const { x, y, z, to, next } = cat.hop, u = Math.min(1, cat.t / cat.len);
      cat.x = x + (to[0] - x) * u; cat.y = y + (to[1] - y) * u; cat.z = Math.max(0, z + (to[2] - z) * u + 4 * 42 * u * (1 - u)); cat.rot = -.35 * (1 - 2 * u);
      if (u === 1) { cat.rot = 0; cat.z = to[2]; cat.perch = to[2] > 0 ? to : null; next(); }
      return;
    }
    if (h.wand && cat.perch) { down(() => act("watch")); return; }
    if (cat.act === "walk") {
      if (cat.then === "gone") h.wand = false;
      if (!h.wand || cat.then === "gone") {
        if (env.asleep && cat.then !== "gone" && cat.then !== "sleep") go(SPOT.bed, "sleep", 9);
        if (moveTo(cat.goal[0], cat.goal[1], env.fast ? 2000 : cat.then === "gone" ? 230 : 115, dt)) {
          if (cat.then === "gone") { h.out = false; h.events.push("left"); act("gone"); }
          else arrive();
        }
        return;
      }
    }
    if (env.asleep) { if (h.wand) h.setWand(false); if (cat.act !== "sleep") go(SPOT.bed, "sleep", 9); return; }
    if (cat.act === "sleep") { act("sit", 2); return; }
    if (h.wand) play(dt);
    else {
      cat.stam = Math.min(1, cat.stam + dt * .03);
      if (cat.act === "chase") { chasing(dt); return; }
      if (cat.t <= cat.len) return;
      if (cat.act === "pop") h.events.push("play");
      if (cat.act === "eat") room.food--;
      if (cat.act === "bat") { if (room.toy) { room.toy = null; h.events.push("play"); } else if (cat.yarn) { cat.yarn = false; if (cat.prey === room.mouse) { if (cat.bats < 3) room.mouse.run = 3; } else kick(cat.dir * r(260, 480), r(-130, 130)); if (++cat.bats < 5) { act("chase", 14); return; } h.events.push("play"); } }
      idle();
    }
  };
  h.mood = () => cat.act === "walk" && cat.then === "sleep" ? "sleepy" : ({ watch: "curious", stalk: "curious", crouch: "amazed", leap: "surprised", hold: "happy", miss: "puzzled", spent: "exhausted", sulk: "annoyed", eat: "content", cuddle: "comfy", lounge: "comfy", nap: "comfy", treat: "happy", chase: "amazed", bat: "curious", hop: "neutral", empty: "sad", box: "happy", sofa: "comfy", fish: "curious", keys: "happy", pop: "amazed" })[cat.act];
  h.text = () => ({ walk: cat.then === "gone" ? "它要回板子里了" : "它在屋里溜达", sit: "它坐着看你", gaze: room.bird ? "它在盯窗外的小鸟" : "它在看窗外", scratch: "它在磨爪子", eat: "它在吃东西", groom: "它在舔爪子", loaf: "它趴着发呆", cuddle: "它在电视柜上，挨着大玩偶", lounge: "它趴在猫爬架最上面", nap: "它在窝里打盹", treat: room.meal >= 0 && h.names ? `它在吃${h.names[room.meal]}` : "它在吃小鱼干", chase: cat.prey === room.mouse ? "它在追发条老鼠" : "它在追毛线球", box: "它坐在纸箱里", sofa: "它窝在沙发上", fish: "它在看鱼", keys: "它在踩琴键", pop: "它在扑泡泡", bat: "它伸爪子去拨", tv: "它在看电视", peek: "它在看你的收藏", hop: "它跳起来了", empty: "碗空了，点一下碗给它添猫粮", sleep: "它在窝里睡觉", watch: "它盯着羽毛", stalk: "它悄悄靠近", crouch: "它要扑了", leap: "它扑过去了", hold: "抓到了，它不肯松口", miss: "没扑到", spent: "它玩累了，趴着歇一会儿", sulk: "老是扑不到，它不玩了，背对着你" })[cat.act] || "";
  /* 眼睛看哪里，-1..1 */
  h.gaze = (mx, my) => { const p = head(), x = h.wand ? f.x : mx, y = h.wand ? f.y : my; return [lim((x - p[0]) / 220, -1, 1), lim((y - p[1]) / 180, -1, 1)]; };
  h.hit = (x, y) => h.out && cat.act !== "gone" && Math.abs(x - cat.x) < 58 && y > cat.y - cat.z - 130 && y < cat.y - cat.z + 10;
  return h;
}

/* ---------- 画面：320×180 像素画，整体放大 ---------- */
const PW = 320, PH = 180, CS = 84, OX = 42, OY = 66, U = .17; /* 猫的精灵大小、脚底位置、曲线单位到像素 */
const HEADP = "M-54,-8C-62,-32-64,-58-54,-76C-50,-83-43,-81-39,-75C-30,-64-22,-52-16,-42C-6,-46 8,-46 18,-43C24,-55 34,-68 44,-79C49,-85 56,-83 58,-76C63,-54 62,-30 56,-10C63,4 64,20 56,32C46,46 24,50 2,50C-24,50-50,42-59,26C-63,14-60,2-54,-8Z";
const TORSO = "M40,-84C20,-84-10,-84-30,-77C-52,-71-63,-58-62,-42C-61,-27-40,-27-20,-27C0,-24 20,-24 36,-28C56,-34 66,-50 62,-66C58,-79 50,-84 40,-84Z";
const SITP = "M26,-110C22,-72 20,-46 21,-26C22,-16 25,-6 20,-1C16,5 5,5 0,-1C-4,4-12,4-16,-1C-28,2-46,2-54,-6C-63,-15-63,-32-58,-50C-53,-70-43,-90-35,-110Z";
const LOAFP = "M-70,-6C-83,-30-67,-62-34,-66C0,-71 40,-66 58,-44C73,-26 70,-4 56,0C20,6-50,6-70,-6Z";
const rgbOf = v => [v >> 16 & 255, v >> 8 & 255, v & 255];
const toward = (c, t, k) => c.map((v, i) => Math.round(v + (t[i] - v) * k));
/* 每种心情用哪种眼睛：[画法, 瞳孔大小, 上眼皮盖几行, 倾斜, 头顶符号] */
const EYES = { neutral: ["o", .68], happy: ["^"], sad: ["o", .74, 2, -1], angry: ["o", .4, 2, 1, "#"], surprised: ["o", .3, 0, 0, "!"], sleepy: ["o", .7, 5], asleep: ["u", 0, 0, 0, "z"], skeptical: ["o", .6, 3], curious: ["o", .82, 0, 0, "?"], love: ["h"], dizzy: ["@"], ouch: [">"], catnip: ["*", .86], pinkeye: ["w"], nauseous: ["@"], sick: ["o", .7, 4, -1], tired: ["o", .7, 4, -1], exhausted: ["-"], annoyed: ["o", .5, 4], furious: ["o", .34, 3, 1, "#"], rage: ["o", .24, 3, 1, "#"], swearing: [">", 0, 0, 0, "#"], indignant: ["o", .55, 2, 1], belligerent: ["o", .45, 3, 1], hurt: ["o", .84, 1, -1], disgusted: ["o", .5, 5], suspicious: ["o", .5, 5], cynical: ["o", .5, 4], afraid: ["o", .3], nervous: ["o", .4], despondent: ["."], lonely: ["o", .84, 1, -1], gloomy: ["o", .65, 5], dull: ["."], shy: ["o", .84, 1, -1], smug: ["o", .68, 4], bored: ["o", .6, 4], shocked: [".", 0, 0, 0, "!"], dismayed: ["."], puzzled: ["o", .62, 0, 0, "?"], amazed: ["*", .86], cheeky: ["w"], content: ["^"], comfy: ["-"], yes: ["o", .76], no: ["-"], workout: ["*", .84], urge: ["o", .5, 3, 1, "!"], proud: ["^"] };
const GLYPH = {
  "^": [".ccc.", "c...c"], u: ["c...c", ".ccc."], "-": ["ccccc"], ".": ["cc", "cc", "cc"],
  h: [".h.h.", "hhhhh", ".hhh.", "..h.."], "@": [".ccc.", "c...c", "c.cc.", "c....", ".ccc."],
  "!": ["mm", "mm", "mm", "..", "mm"], "?": [".mmm.", "m...m", "...m.", "..m..", ".....", "..m.."], "#": ["hh.hh", "h...h", ".....", "h...h", "hh.hh"], z: ["mmmm", "..m.", ".m..", "mmmm"]
};
const GIFTPX = [
  ["......o", "...ooO.", "..oOoo.", ".oOoo..", ".Ooo...", "O......"], [".......", "..aaa..", ".abbba.", "abbbbba", "aaaaaaa"], [".....bb", "...bBb.", "..bBbb.", ".bBbb..", ".Bb....", "w......"], [".......", "..rrr..", ".rRrRr.", ".RrRrr.", ".rrRrR.", "..rrr.."],
  ["...n...", "..nNn..", ".nNnNn.", ".NnNnN.", ".nNnNn.", "..nnn.."], ["...p...", ".pPpPp.", "pPpPpPp", "pPpPpPp", ".ppppp.", "..ppp.."], [".......", "..bbb.b", ".bBBbbb", "kbBbbbb", ".bbb..b"], [".gg.gg.", ".ggGgg.", "...G...", ".ggGgg.", ".gg.gg.", "....G.."],
  [".......", "..ttt..", ".tw.tt.", ".ttttt.", ".ttttT.", "..tTT.."], ["...y...", "...y...", ".yyYyy.", "..yYy..", ".yy.yy.", ".y...y."], ["...y...", "..yYy..", ".yYyyy.", ".yYyyy.", "yyyyyyy", "...n..."], ["..www..", ".wwvww.", ".wvvww.", ".wwwvw.", ".wwwww.", "..www.."]];
const INK = { o: "#c8702c", O: "#e9a04c", a: "#6f7680", b: "#6fa0cc", B: "#c4e2f2", r: "#c2524a", R: "#f0a09a", n: "#7b4a2b", N: "#b57e4b", p: "#d98a72", P: "#ffd2b4", k: "#26232e", g: "#4f8f4d", G: "#8cc063", t: "#4fb0a8", T: "#2f807c", w: "#ffffff", v: "#c0b4e6", y: "#e0a02c", Y: "#fff0a0", h: "#ee4a62", m: "#fff6dc" };

const small = (() => { const m = {}; return k => { if (!m[k]) { m[k] = document.createElement("canvas"); m[k].width = m[k].height = CS; m[k].cx = m[k].getContext("2d", { willReadFrequently: true }); } return m[k]; }; })();
const paths = {}, pathOf = d => paths[d] = paths[d] || new Path2D(d);

/* 新动作借用哪个姿势来画 */
const POSE = { tv: "gaze", nap: "sleep", treat: "eat", hop: "leap", chase: "walk", lounge: "loaf", peek: "gaze", empty: "sit", box: "sit", sofa: "loaf", fish: "gaze", keys: "bat", pop: "bat" };
/* 把猫画成像素精灵：每一层先用圆润的曲线描出来，再取整成像素，最后统一加亮边和暗边 */
function catSprite(cat, v, t) {
  const look = v.look, solid = v.pat === 5, fur = rgbOf(look[0]), cap = rgbOf(look[1]), bel = rgbOf(look[2]), cl = rgbOf(look[4]);
  const far = toward(fur, solid ? [255, 255, 255] : [0, 0, 0], solid ? .07 : .18), a = POSE[cat.act] || cat.act, d = cat.dir;
  const out = new Uint8ClampedArray(CS * CS * 4), tone = new Int8Array(CS * CS), ink = small("ink").cx;
  const set = (x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= CS || y >= CS) return; const i = (y * CS + x) * 4; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; out[i + 3] = 255; };
  const rot = a === "leap" ? cat.rot : 0;
  const layer = (c, f, only) => { /* only: 只染已有的像素（花纹） */
    ink.setTransform(1, 0, 0, 1, 0, 0); ink.clearRect(0, 0, CS, CS); ink.setTransform(U * d, 0, 0, U, OX, OY); ink.rotate(rot);
    ink.fillStyle = ink.strokeStyle = "#000"; ink.lineCap = ink.lineJoin = "round"; f(ink);
    const m = ink.getImageData(0, 0, CS, CS).data;
    const on = (x, y) => x >= 0 && y >= 0 && x < CS && y < CS && m[(y * CS + x) * 4 + 3] > 125;
    /* 细的地方（小腿、尾巴）只在背光侧压一道暗边，不然看着像圆柱 */
    const thin = (x, y) => { let n = 1; for (let k = 1; k < 8 && on(x - k, y); k++) n++; for (let k = 1; k < 8 && on(x + k, y); k++) n++; return n < 6; };
    for (let y = 0, i = 0; y < CS; y++) for (let x = 0; x < CS; x++, i++) {
      if (!on(x, y)) { /* 新的一层在后面那层上投下一圈阴影，部位就分开了 */
        if (!only && out[i * 4 + 3] && (on(x - 1, y) || on(x, y - 1) || on(x - 1, y - 1) || on(x, y - 2))) tone[i] = -3;
        continue;
      }
      if (only && !out[i * 4 + 3]) continue;
      out[i * 4] = c[0]; out[i * 4 + 1] = c[1]; out[i * 4 + 2] = c[2]; out[i * 4 + 3] = 255;
      if (!only) tone[i] = !on(x, y - 1) || !on(x - 1, y) ? 3 : !on(x - 1, y - 2) || !on(x - 2, y - 1) ? 2 : !on(x + 1, y) || !on(x, y + 1) ? -3 : !on(x + 2, y + 1) || !on(x + 1, y + 2) ? -2 : 0;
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
    const up = Math.sin(t * 13) * 16, arm = a === "bat" ? [8, -84, 32, -76, 50, -56, 64, -34 + up * 1.3] : [8, -92, 24, -84, 44, -92, 62, -114 + up];
    if (a === "scratch") layer(far, limb(12, 7, [12, -94, 30, -88, 48, -100, 62, -122 - up]));
    body(SITP, [], a === "scratch" || a === "bat" ? [limb(15, 7, arm)] : []); if (!solid && !back) layer(bel, g => { g.beginPath(); g.ellipse(2, -46, 15, 34, 0, 0, 7); g.fill(); }, true);
    /* 坐着：后腿一段弧线，两条前腿从胸口往下慢慢分开 */
    crease(-44, -48, -20, -50, -10, -24, -24, -4);
    if (!back) { toe(fur, [0, 0, 0, 0, 0, 0, -9, -5]); toe(fur, [0, 0, 0, 0, 0, 0, 9, -5]); if (a !== "scratch" && a !== "bat") crease(4, -44, 6, -30, 5, -16, 5, -2); else toe(fur, arm); }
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
    const m = EYES[v.mood] || EYES.neutral, iris = rgbOf(look[7]), [gx, gy] = v.gaze || [0, 0], wow = v.mood === "surprised", EW = wow ? 8 : 7, EH = wow ? 10 : 9; /* 惊讶：眼睛瞪大，瞳孔缩小；震惊则只剩两个豆豆眼 */
    [-1, 1].forEach(s => {
      const [ex, ey] = at(H[0] + s * 26, H[1] + 10); let kind = m[0];
      if (kind === "w") kind = s < 0 ? "o" : "^";
      if (kind === ">") { stamp(s < 0 ? ["cc..", ".cc.", "..cc", ".cc.", "cc.."] : ["..cc", ".cc.", "cc..", ".cc.", "..cc"], ex - 2, ey - 2, line); return; }
      if (kind !== "o" && kind !== "*" && kind !== "h") { const q = GLYPH[kind]; stamp(q, ex - (q[0].length >> 1), ey - (q.length >> 1) + 1, line); return; }
      const pr = kind === "h" ? 0 : m[1] || .68, lid = Math.round((m[2] || 0) * .8), tilt = m[3] || 0, px = Math.round(gx * (1 - pr) * 2), py = Math.round(gy * (1 - pr) * 2);
      for (let j = 0; j < EH; j++) for (let i = 0; i < EW; i++) {
        const x = (i + .5 - EW / 2) / (EW / 2), y = (j + .5 - EH / 2) / (EH / 2);
        if (x * x + y * y > 1.04 || j < lid + (tilt ? Math.max(0, tilt * -s * (i - 3)) * .6 : 0)) continue;
        const dx = Math.abs(i - px - 3.5), dy = Math.abs(j - py - 4.5);
        let c = kind === "h" ? [255, 255, 255] : y < -.45 ? toward(iris, [20, 40, 40], .42) : y > .5 ? toward(iris, [255, 255, 220], .5) : iris;
        const u = (i - px + .5 - EW / 2) / (EW / 2), w = (j - py + .5 - EH / 2) / (EH / 2), wide = pr < .45 && tilt ? pr * .75 : pr;
        if (wow) c = dx < 1 && dy < 2 ? [18, 16, 23] : iris;
        else if (pr && (u / wide) ** 2 + (w / (tilt && pr < .45 ? .74 : Math.min(.86, pr * 1.08))) ** 2 <= 1.05) c = [18, 16, 23];
        set((wow ? ex - (s < 0 ? 5 : 2) : ex - 3) + i, ey - (EH >> 1) + j, c);
      }
      if (kind === "h") stamp(GLYPH.h, ex - 2, ey - 1, line);
      else { const wx = wow ? ex + (s < 0 ? -2 : 1) + px : ex - 1 + px, wy = wow ? ey - 2 + py : ey - 4 + Math.max(2, lid + 1) + py; set(wx, wy, [255, 255, 255]); if (pr > .45) { set(wx - 1, wy, [255, 255, 255]); set(wx, wy + 1, [255, 255, 255]); set(wx - 1, wy + 1, [255, 255, 255]); } if (kind === "*") { set(wx - 1, wy, [255, 255, 255]); set(wx, wy - 1, [255, 255, 255]); } if (pr > .6) set(ex + 1 + px, ey + 2 + py, [255, 255, 255]); }
    });
    if (solid) [[0, -4], [-1, -3], [0, -3], [1, -3], [0, -2]].forEach(([x, y]) => set(hx + x, hy + y - 1, cap));
    const nose = rgbOf(look[3]); set(hx, hy + 5, nose); set(hx + 1, hy + 5, nose);
    if (["happy", "love", "proud", "surprised", "shocked", "workout"].includes(v.mood)) { set(hx, hy + 7, [196, 74, 74]); set(hx + 1, hy + 7, [196, 74, 74]); if (v.mood === "shocked") { set(hx, hy + 8, [240, 128, 120]); set(hx + 1, hy + 8, [240, 128, 120]); } }
    else [0, 1].forEach(x => set(hx + x, hy + 7, toward(line, fur, .2))); /* 嘴只有两个像素 */
    if (["happy", "love", "proud", "shy", "comfy", "content", "amazed"].includes(v.mood)) for (const s of [-1, 1]) for (let i = 0; i < 2; i++) set(hx + s * 7 + i, hy + 7, rgbOf(look[6]));
  }
  /* 配饰 */
  const wear = look[12], q = (n, f) => wear === n && f(), dot = (x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) set(hx + x + i, hy + y + j, rgbOf(c)); };
  q(1, () => { dot(-9, -6, 20, 3, 0xc2403a); dot(-9, -5, 20, 1, 0xffffff); }); q(2, () => { dot(-7, 8, 15, 2, 0xc2403a); dot(-1, 9, 3, 3, 0xf2c14a); dot(0, 10, 1, 1, 0x7b4a2b); });
  q(3, () => { dot(-8, -9, 1, 5, 0xf58eac); dot(-10, -7, 5, 1, 0xf58eac); dot(-9, -8, 3, 3, 0xf58eac); dot(-8, -7, 1, 1, 0xf2c14a); }); q(6, () => { dot(-4, -10, 9, 3, 0xf2c14a); [-4, 0, 4].forEach(x => dot(x, -12, 1, 2, 0xffe08a)); dot(0, -9, 1, 1, 0xc2403a); });
  if (!back) { q(4, () => [-4, 5].forEach(x => { for (let i = 0; i < 40; i++) { const r = i / 6.3; set(hx + x + Math.round(Math.cos(r) * 4.4), hy + 2 + Math.round(Math.sin(r) * 5.3), [236, 190, 96]); } })); q(5, () => { dot(7, 5, 1, 4, 0xffd34d); dot(5, 6, 5, 1, 0xffd34d); dot(6, 7, 3, 1, 0xffd34d); }); }
  return { data: out, mark: back ? 0 : (EYES[v.mood] || [])[4], hx, hy };
}

/* v: {look, mood, gaze, hour, gifts:[数量], pat, away, rooms:{day,dusk,night}} */
/* 头顶的漫画符号；s 是 catSprite 的结果，(X, Y) 是脚底 */
function drawMark(g, s, X, Y, t) {
  if (!s.mark) return;
  const z = s.mark === "z", rise = z ? Math.floor(t * 2) % 4 : 0, x = X - OX + s.hx + (z ? 8 + rise * 2 : 11), y = Y - OY + s.hy - 15 - rise * 2;
  const put = (o, c) => GLYPH[s.mark].forEach((r, j) => [...r].forEach((k, i) => { if (k !== ".") { g.fillStyle = c || INK[k]; g.fillRect(x + i + o, y + j + o, 1, 1); } }));
  g.globalAlpha = .55; put(1, "#3a1d20"); g.globalAlpha = 1; put(0);
}
/* 白天、傍晚、夜里的颜色：整张图乘上 K，算一次存起来 */
const tints = {};
function tinted(rooms, n, K) {
  const im = rooms[n]; if (!im || !im.complete || !im.width) return null; const k = n + K; if (tints[k]) return tints[k];
  const c = document.createElement("canvas"); c.width = im.width; c.height = im.height; const x = c.getContext("2d"); x.drawImage(im, 0, 0);
  const d = x.getImageData(0, 0, c.width, c.height); for (let i = 0; i < d.data.length; i += 4) for (let j = 0; j < 3; j++) d.data[i + j] *= K[j]; x.putImageData(d, 0, 0); return tints[k] = c;
}
/* 蓝地毯：把红色的地方换成蓝的，花边不变 */
function blueRug(im, k) {
  if (!im || !im.complete || !im.width) return null; if (tints["rug" + k]) return tints["rug" + k];
  const c = document.createElement("canvas"); c.width = PW; c.height = PH; const x = c.getContext("2d"); x.drawImage(im, 0, 0);
  const d = x.getImageData(92, 126, 146, 50), a = d.data; for (let i = 0; i < a.length; i += 4) { const r = a[i], g = a[i + 1], b = a[i + 2]; if (r > g * 1.5 && b > g * .82) { a[i] = r * .36; a[i + 1] = r * .62; a[i + 2] = Math.min(255, r * .98); } } x.putImageData(d, 92, 126); return tints["rug" + k] = c;
}
function drawHouse(g, h, v) {
  const { cat, f, tip } = h, px = n => Math.round(n / 3), rm = h.room, when = v.hour < 6 || v.hour >= 19 ? "night" : v.hour >= 17 ? "dusk" : "day", pic = when === "night" && !rm.lamp ? "dark" : when, room = v.rooms["room-" + pic], doll = v.rooms["doll-" + pic];
  const K = { day: [1, 1, 1], dusk: [1, .84, .74], night: [.5, .5, .7] }[when], N = c => `rgb(${rgbOf(parseInt(c.slice(1), 16)).map((n, i) => Math.round(n * K[i]))})`; /* 会动的东西也跟着天色变 */
  const R = (x, y, w, b, c) => { g.fillStyle = c; g.fillRect(Math.round(x), Math.round(y), w, b); };
  const sprite = (rows, x, y) => rows.forEach((r, j) => [...r].forEach((k, i) => k !== "." && R(x + i, y + j, 1, 1, INK[k])));
  const line = (x0, y0, x1, y1, w, c) => { const n = Math.max(1, Math.ceil(Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0)))); for (let i = 0; i <= n; i++) R(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, w, w, c); };
  const shade = (x, y, w) => { g.fillStyle = "rgba(40,16,24,.3)"; for (let j = -3; j <= 3; j++) { const q = Math.round(w * Math.sqrt(1 - j * j / 12)); g.fillRect(x - q, y + j, q * 2, 1); } };
  const T = Math.floor(h.clock * 8), wob = t => t > 0 ? Math.round(Math.sin(t * 16) * Math.min(2, t * 2)) : 0;
  function yarn() {
    const y = rm.yarn, cx = px(y.x), cy = px(y.y); shade(cx, cy + 4, 6);
    for (let j = -5; j <= 5; j++) for (let i = -5; i <= 5; i++) { const q = (i * i + j * j) / 28; if (q <= 1) R(cx + i, cy + j, 1, 1, N(q > .82 ? "#6b4a7d" : (((i + j + Math.round(y.roll * 4)) % 4) + 4) % 4 === 0 || j < -3 ? "#c09ad0" : "#9a74ae")); }
  }
  function drawProps() {
    /* 电视 */
    if (rm.tv === 1) { R(207, 19, 38, 23, "#8fd0e8"); R(207, 35, 38, 7, "#7fb06a"); R(209, 32, 34, 1, "#6b4427"); [[212, 0], [222, 5], [233, 9]].forEach(([x, o], i) => { const u = (T + o) % 10 < 2 ? 2 : 0; R(x, 28 - u, 5, 4, ["#c2524a", "#f2c14a", "#3f7fb5"][i]); R(x + 4, 27 - u, 3, 3, ["#d56b5c", "#ffe08a", "#6fa0cc"][i]); R(x + 6, 27 - u, 1, 1, "#26232e"); }); }
    if (rm.tv === 2) { R(207, 19, 38, 23, "#2f6f9a"); R(207, 38, 38, 4, "#d8b987"); [212, 228, 240].forEach((x, i) => R(x, 32 - i % 2 * 3, 1, 7 + i % 2 * 3, "#4f9a5a")); [["#e9762c", 9, 23], ["#f2c14a", 6, 29], ["#ee6a86", 7, 34]].forEach(([c, s, y], i) => { const x = 207 + (T * (i + 1) * .5 + s * 9) % 34; R(x, y, 4, 2, c); R(x - 1, y - (T & 1), 1, 3, c); }); }
    if (rm.tv === 3) { R(207, 19, 38, 23, "#15151b"); R(209, 21, 8, 1, "#2a2a34"); }
    /* 小鸟落在窗外，窗帘 */
    if (rm.bird > 0 && !rm.curtain) { const x = 138 + Math.floor(T / 6) % 3 * 2, y = 50 - (T % 6 === 0 ? 1 : 0); R(x, y, 6, 4, "#3f7fb5"); R(x + 4, y - 3, 4, 4, "#6fa0cc"); R(x + 6, y - 2, 1, 1, "#26232e"); R(x + 8, y - 1, 1, 1, "#f2c14a"); R(x - 2, y + 1, 2, 1, "#33588c"); R(x + 1, y + 3, 4, 1, "#f3e6c4"); R(x + 3, y + 4, 1, 1, "#7b4a2b"); }
    if (rm.curtain) for (let x = 134; x < 188; x++) { const c = ["#a63f3a", "#c2524a", "#d56b5c", "#c2524a"][(x + (x > 160 ? 2 : 0)) & 3]; R(x, 10, 1, 49, N(x === 160 || x === 161 ? "#8a3230" : c)); R(x, 59, 1, 2, N("#e9c46a")); }
    /* 台灯：白天打开也看得见 */
    if (rm.lamp && when !== "night") { R(21, 14, 10, 5, "#ffe08a"); R(23, 11, 6, 3, "#ffd060"); R(20, 19, 12, 1, "#fff6c8"); }
    /* 冰箱打开 */
    if (rm.fridge > 0) { R(6, 27, 36, 46, "#dfeef2"); R(7, 28, 34, 44, "#f7fdff"); [39, 51, 62].forEach(y => R(7, y, 34, 1, "#a9c4cc")); [[9, 32, 4, 7, "#6fa0cc"], [15, 34, 5, 5, "#e9a04c"], [23, 31, 3, 8, "#4f8f4d"], [30, 34, 8, 5, "#c2524a"], [9, 46, 9, 5, "#e9a04c"], [21, 45, 5, 6, "#f2c14a"], [30, 47, 8, 4, "#8cc063"], [10, 57, 6, 5, "#f0a09a"], [20, 58, 14, 4, "#6fa0cc"], [10, 66, 28, 6, "#cfe4ea"]].forEach(a => R(...a)); R(1, 28, 5, 45, "#24242c"); R(1, 28, 1, 45, "#50505e"); R(42, 28, 6, 45, "#24242c"); R(47, 28, 1, 45, "#50505e"); g.fillStyle = "rgba(240,250,255,.22)"; for (let j = 0; j < 14; j++) g.fillRect(4 - j, 97 + j, 40 + j * 2, 1); }
    /* 猫粮、玩偶、收藏、盆栽 */
    if (rm.food > 0) { const n = Math.min(2, rm.food); R(216, 100, 13, 1, N("#6b4226")); R(217, 100 - n, 11, n, N("#7a4a2a")); [218, 221, 224, 226].slice(0, rm.food + 1).forEach((x, i) => R(x, 100 - n + i % 2, 1, 1, N("#d09a5c"))); } else R(216, 101, 13, 1, N("#33506f"));
    if (doll && doll.complete) { const w = wob(rm.doll); g.drawImage(doll, 0, 0, 25, 28, 239 + w, 39, 25, 28); g.drawImage(doll, 0, 28, 25, 8, 239, 67, 25, 8); if (rm.doll > 0) [[238, 0], [262, .4]].forEach(([x, o]) => sprite(GLYPH.h, x, 34 - (1.4 - rm.doll + o) * 9)); }
    if (rm.shelf > 0 && room && room.complete) { const b = Math.abs(wob(rm.shelf)); if (b) for (const [x, y, w, k] of [[57, 12, 18, 10], [97, 12, 17, 10], [87, 26, 28, 10], [57, 40, 18, 10]]) g.drawImage(room, x, y, w, k, x, y - b, w, k); }
    if (rm.plant > 0) { if (room && room.complete) g.drawImage(room, 176, 62, 27, 14, 176 + wob(rm.plant), 62, 27, 14); [[180, 0], [192, 3], [199, 6]].forEach(([x, o]) => R(x + Math.sin(rm.plant * 9 + o) * 3, 78 + (1.2 - rm.plant) * 14 + o, 2, 1, N("#7fb865"))); }
  }
  /* 买来的家具。base 是贴地的那条线：比猫靠前的在猫后面再画一遍 */
  const own = h.own, big = (n, x, y, sy = 0) => { const i = tinted(v.rooms, "big-" + n, K); if (i) g.drawImage(i, 0, sy, i.width, i.height - sy, x, y + sy, i.width, i.height - sy); };
  function furniture(front) {
    const show = base => front ? base * 3 > cat.y && !(cat.perch && cat.perch[1] >= base * 3 - 14) : true;
    if (own[10] && show(107)) { if (!front) shade(142, 107, 13); big("tank", 128, 76); [["#f08a3c", 5, 86], ["#f2c14a", 13, 90]].forEach(([c, s, y], i) => { const u = (T * .5 + s * 3) % 28, x = 132 + (u > 14 ? 28 - u : u), q = u > 14 ? -1 : 1; R(x, y, 4, 2, N(c)); R(x - (q > 0 ? 1 : -4), y - (T >> 1 & 1), 1, 3, N(c)); }); }
    if (own[4]) { if (!front) shade(100, 125, 15); if (!front) big("box", 84, 104); else if (cat.act === "box" || cat.y < 375) big("box", 84, 104, cat.act === "box" ? 6 : 0); }
    if (own[7] && show(122)) { if (!front) shade(261, 122, 20); big("piano", 240, 98); }
    if (own[6] && show(127)) { if (!front) shade(302, 127, 9); const i = tinted(v.rooms, "items", K); if (i) g.drawImage(i, 120, 0, 20, 20, 292, 108, 20, 20); }
    if (own[9] && show(162)) { if (!front) shade(286, 162, 23); big("sofa", 262, 132); }
  }
  function lights() {
    for (let k = 0; k < 4; k++) for (let i = 0; i < 38; i++) { const x = 118 + k * 38 + i, y = 1 + Math.round(5 * Math.sin(i / 38 * Math.PI)); R(x, y, 1, 1, N("#5a4a3c")); if (i % 9 === 5) { const n = k * 4 + (i - 5) / 9, on = rm.lights && (n + (T >> 3)) % 3; if (rm.lights) { g.fillStyle = "rgba(255,214,120,.2)"; g.fillRect(x - 2, y, 5, 6); g.fillRect(x - 1, y - 1, 3, 8); } R(x, y + 1, 1, 1, N("#5a4a3c")); R(x - 1, y + 2, 3, 2, rm.lights ? on ? "#ffe08a" : "#fff6c8" : N("#b8a988")); R(x, y + 4, 1, 1, rm.lights ? "#ffb95a" : N("#8f8268")); } }
  }
  function mouse() {
    const m = rm.mouse, x = px(m.x), y = px(m.y), q = m.vx < 0 ? -1 : 1, i = tinted(v.rooms, "items", K); if (!i) return;
    shade(x, y, 7); g.save(); g.translate(x, 0); g.scale(q, 1); g.drawImage(i, 100, 0, 20, 20, -10, y - 17 - (m.run > 0 ? T & 1 : 0), 20, 20); g.restore();
  }
  const base = own[11] && blueRug(room, pic) || room;
  if (base && base.complete !== false && base.width) g.drawImage(base, 0, 0); else R(0, 0, PW, PH, "#b9793f");
  if (own[8]) lights();
  drawProps(); furniture(false);
  v.gifts.forEach((n, i) => n && !(rm.toy && rm.toy.i === i && cat.act === "bat") && sprite(GIFTPX[i], GIFTX[i % 6], (i < 6 ? 64 : 78) - GIFTPX[i].length));
  const front = rm.yarn.y > cat.y; if (!front) yarn();
  const mf = rm.mouse.y > cat.y; if (own[5] && !mf) mouse();
  if (v.away) { shade(163, 156, 17); R(148, 138, 30, 18, "#c9b68e"); R(147, 137, 30, 18, "#fff6dc"); R(151, 141, 16, 1, "#6b3f24"); R(151, 144, 21, 1, "#6b3f24"); R(151, 147, 9, 1, "#6b3f24"); R(167, 149, 4, 3, "#c2524a"); [166, 168, 170, 172].forEach((x, i) => R(x, i % 3 ? 146 : 147, 1, 2, "#c2524a")); }
  if (h.out && cat.act !== "gone") {
    const t = Math.floor(h.clock * 12) / 12, s = catSprite(cat, v, t), c = small("cat"), X = px(cat.x), Y = px(cat.y - cat.z), bed = POSE[cat.act] === "sleep" || cat.act === "sleep";
    if (!bed && !cat.perch) shade(X, px(cat.y), Math.max(5, Math.round(14 - cat.z / 30)));
    c.cx.putImageData(new ImageData(s.data, CS, CS), 0, 0); g.drawImage(c, X - OX, Y - OY + 1);
    if (bed && room && room.complete) g.drawImage(room, 14, 149, 72, 14, 14, 149, 72, 14);
    drawOutfit(g, v.wear, s, X, Y, cat.dir);
    furniture(true); drawMark(g, s, X, Y, t);
    if (cat.act === "keys") [0, 1, 2].forEach(k => { const u = (h.clock * .8 + k / 3) % 1, x = X - 14 + k * 13 + Math.sin(u * 6) * 2, y = Y - 34 - u * 16; R(x, y, 1, 6, "#fff6dc"); R(x - 2, y + 5, 3, 2, "#fff6dc"); R(x + 1, y, 2, 2, "#fff6dc"); });
    if (cat.act === "treat" && rm.meal >= 0) { const q = Math.min(3, Math.floor(cat.t)); g.save(); g.beginPath(); g.rect(X + cat.dir * 16 - 10 + q * 5, Y - 18, 20, 22); g.clip(); drawItem(g, v.rooms, rm.meal, X + cat.dir * 16 - 10, Y - 15); g.restore(); }
    else if (cat.act === "treat") { const n = Math.max(0, 4 - Math.floor(cat.t)); R(X + cat.dir * 14 - 3, Y - 2, n + 3, 3, N("#e9a04c")); R(X + cat.dir * 14 - 5, Y - 3, 2, 5, N("#c8702c")); }
    if (cat.act === "bat" && rm.toy) sprite(GIFTPX[rm.toy.i], X + cat.dir * 13 + Math.round(Math.sin(cat.t * 13) * 2), Y - GIFTPX[rm.toy.i].length + 1);
  }
  if (front) yarn();
  if (own[5] && mf) mouse();
  if (rm.bubbles > 0) for (let i = 0; i < 9; i++) { const u = ((h.clock * .28 + i / 9) % 1), x = 306 - u * (26 + i * 5) + Math.sin(u * 9 + i) * 4, y = 110 - u * 62, q = 2 + i % 3; if (rm.bubbles < u * 3) continue; for (let a = 0; a < 12; a++) R(x + Math.cos(a * .524) * q, y + Math.sin(a * .524) * q, 1, 1, "#d8f3fa"); R(x - 1, y - 1, 1, 1, "#ffffff"); }
  if (rm.curtain && when === "day") { g.fillStyle = "rgba(34,20,58,.28)"; g.fillRect(0, 0, PW, PH); }
  if (h.over && !h.wand && h.over[3]) { const [, x, y, w, b] = h.over, c = "#fff6dc"; [[x - 2, y - 2, 1, 1], [x + w + 1, y - 2, -1, 1], [x - 2, y + b + 1, 1, -1], [x + w + 1, y + b + 1, -1, -1]].forEach(([a, e, sx, sy]) => { for (let i = 0; i < 4; i++) { R(a + i * sx, e, 1, 1, c); R(a, e + i * sy, 1, 1, c); } }); }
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
if (typeof module !== "undefined") module.exports = { makeHouse, HW, HH, PLANE, ROPE, SPOT, HOT, FURN };
