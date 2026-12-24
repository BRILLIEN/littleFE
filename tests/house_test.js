const { makeHouse, HW, PLANE, ROPE, SPOT, HOT, FURN } = require("../web/house.js");
let n = 0, fails = 0;
const ok = (x, m) => { n++; if (!x && fails++ < 15) console.log("FAIL", m, new Error().stack.split("\n")[2].trim()); };
const rng = s => () => ((s = s * 48271 % 2147483647) / 2147483647);
const dt = 1 / 60;
function run(h, secs, wave, env) {
  const seen = new Set();
  let was = h.f.held;
  for (let t = 0; t < secs; t += dt) {
    if (wave) h.aim(...wave(t));
    h.update(dt, env);
    const c = h.cat; seen.add(c.act);
    ok([c.x, c.y, c.z, h.f.x, h.f.y].every(Number.isFinite) && c.z >= 0 && c.z < 260 && c.x > -100 && c.x < HW, "bounds " + c.act);
    if (h.wand && !h.f.held && !was) ok(Math.hypot(h.f.x - h.tip.x, h.f.y - h.tip.y) < ROPE + 90 && h.f.y <= PLANE, `rope ${c.act} t=${t.toFixed(2)} f=${h.f.x|0},${h.f.y|0} tip=${h.tip.x|0},${h.tip.y|0}`);
    was = h.f.held;
  }
  return seen;
}
const swing = t => [480 + Math.sin(t * 2.2) * 260, 230 + Math.sin(t * 1.3) * 90];
let total = 0, miss = 0;
for (let s = 1; s <= 12; s++) {
  const h = makeHouse(rng(s * 7919));
  h.enter(); const calm = run(h, 60); ok(h.out && !calm.has("leap") && !calm.has("crouch"), "不拿逗猫棒不会扑");
  h.setWand(true); const seen = run(h, 90, swing);
  ok(["watch", "crouch", "leap", "spent"].every(a => seen.has(a)), "玩起来 " + [...seen]); total += h.catches; miss += h.misses;
  ok(h.events.filter(e => e === "catch").length === h.catches, "事件数");
  run(h, 25, () => [100, 60]); ok(["groom", "spent"].includes(h.cat.act), "羽毛不动就不理了 " + h.cat.act);
  run(h, 4, swing); ok(h.cat.act !== "groom", "又动起来就回来");
  run(h, .2, null, { asleep: true }); ok(h.cat.act === "sleep" || h.mood() === "sleepy", "回窝路上是困，不是闭眼走");
  run(h, 20, null, { asleep: true }); ok(h.cat.act === "sleep" && !h.wand && h.cat.x === SPOT.bed[0], "睡觉回窝");
  run(h, 1); ok(h.cat.act !== "sleep", "醒来");
  run(h, 1, null, { away: true }); ok(h.cat.act === "gone", "离家"); run(h, 12); ok(h.cat.act !== "gone", "回家");
  h.setWand(true); h.leave(); run(h, 12); ok(!h.out && !h.wand && h.events.includes("left"), "接回板子");
}
/* 家具：每样都点一遍，猫要过来做对应的事，最后能下来 */
const WANT = { window: "gaze", tv: "tv", fridge: "treat", shelf: "peek", gift: "bat", doll: "cuddle", plant: "bat", bowl: "eat", tree: "lounge", post: "scratch", bed: "nap", yarn: "chase", floor: "sit" };
const HIGH = ["window", "doll", "tree"], gifts = Array(12).fill(1), names = Array(12).fill("松果");
const at = k => { const s = HOT.find(s => s[0] === k); return s && [(s[1] + s[3] / 2) * 3, (s[2] + s[4] / 2) * 3]; };
for (let s = 1; s <= 6; s++) for (const [k, want] of Object.entries(WANT)) {
  const h = makeHouse(rng(s * 7907)); h.enter(); run(h, 3 + s * 2.3);
  const p = k === "yarn" ? [h.room.yarn.x, h.room.yarn.y] : k === "floor" ? [600, 400] : at(k); h.room.tv = 3;
  ok(h.spot(...p)[0] === k, "点到 " + k); ok(h.poke(...p, gifts, names).length > 3, "有说明 " + k);
  const seen = run(h, k === "yarn" ? 1 : 5.5); ok(seen.has(want), `点 ${k} 应该 ${want}：` + [...seen]);
  if (HIGH.includes(k)) { ok(h.cat.perch && h.cat.z > 60, "跳上去了 " + k); h.setWand(true); run(h, 2, swing); ok(!h.cat.perch, "拿起逗猫棒就下来"); h.setWand(false); }
  for (let i = 0; i < 6; i++) { h.poke(rng(s * 31 + i)() * 0 + 100 + i * 140, 60 + i * 70, gifts, names); run(h, .7); } /* 乱点 */
  run(h, 12, null, { asleep: true }); ok(h.cat.act === "sleep" && h.cat.z === 0 && !h.cat.perch, "困了会下来回窝 " + k + h.cat.act);
  h.poke(...at("doll")); h.poke(...at("fridge")); run(h, 2, null, { asleep: true }); ok(h.cat.act === "sleep" && h.room.treats < 3, "睡着时点家具不会吵醒");
  run(h, 1); h.poke(...at("tree")); run(h, 2.5); h.leave(); run(h, 14); ok(!h.out, "从高处也能接回去");
}
{ const h = makeHouse(rng(5)); h.enter(); run(h, 8); ok(h.poke(...at("gift"), Array(12).fill(0), names).includes("空着"), "空格子"); h.setWand(true); h.poke(...at("tree")); ok(h.cat.act === "watch", "玩逗猫棒时不分心"); h.setWand(false);
  for (let i = 0; i < 4; i++) { h.poke(...at("fridge")); run(h, 6); } ok(h.poke(...at("fridge")).includes("够了"), "小鱼干有限量");
  h.room.food = 0; h.poke(...at("bowl")); ok(h.room.food === 3, "添粮"); const y = h.room.yarn; for (let i = 0; i < 20; i++) { h.poke(y.x - 3, y.y); run(h, 1); ok(y.x >= 40 && y.x <= HW - 40 && y.y >= 345 && y.y <= 515, "毛线球不出界"); }
  const seen = run(h, 600); ok(["gaze", "lounge", "cuddle", "tv", "chase", "bat", "hop"].every(a => seen.has(a)), "自己也会用家具 " + [...seen]); ok(seen.has("empty"), "碗会空"); }
/* 买来的东西 */
const NEW = { box: "box", sofa: "sofa", tank: "fish", piano: "keys", bubble: "pop", mouse: "chase" };
for (let s = 1; s <= 6; s++) for (const [k, want] of Object.entries(NEW)) {
  const h = makeHouse(rng(s * 6007)); h.enter(); run(h, 4 + s); const q = FURN.find(b => b[1] === k), p = q ? [(q[2] + q[4] / 2) * 3, (q[3] + q[5] / 2) * 3] : [h.room.mouse.x, h.room.mouse.y];
  ok((h.spot(...p) || [])[0] !== k, "没买就没有 " + k); h.own = Array(16).fill(1); ok(h.spot(...p)[0] === k, "买了能点 " + k); h.poke(...p);
  const seen = run(h, k === "mouse" ? 1 : 7); ok(seen.has(want), `点 ${k} 应该 ${want}：` + [...seen]);
  h.setWand(true); run(h, 2, swing); ok(!h.cat.perch && h.cat.act !== want, "拿起逗猫棒就过来 " + k); h.setWand(false); h.poke(...p); run(h, 4);
  run(h, 14, null, { asleep: true }); ok(h.cat.act === "sleep" && h.cat.z === 0 && h.cat.x === SPOT.bed[0], "困了回窝 " + k); run(h, 1); h.poke(...p); run(h, 5); h.leave(); run(h, 14); ok(!h.out, "接得回去 " + k);
}
{ const h = makeHouse(rng(8)); let food = [2, 0]; h.pantry = () => food.length ? food.shift() : -1; h.names = ["小鱼干", "猫条", "鲷鱼烧", "罐头"]; h.enter(); run(h, 8);
  h.poke(...at("fridge")); run(h, 5); ok(h.room.meal === 2 && food.length === 1, "吃买来的"); run(h, 5); h.poke(...at("fridge")); run(h, 9); ok(h.poke(...at("fridge")).includes("空了"), "冰箱空了");
  h.own = Array(16).fill(1); const m = h.room.mouse; const seen = run(h, 500); ok(["box", "sofa", "fish", "keys", "chase"].every(a => seen.has(a)), "自己会用买来的 " + [...seen]); ok(m.x >= 60 && m.x <= HW - 60 && m.y >= 350 && m.y <= 512, "老鼠不出界"); }
/* 羽毛贴地慢慢拖：该很好抓。一直甩很快很高：容易扑空，会赌气 */
let easy = 0, sulk = false;
for (let s = 1; s <= 8; s++) {
  let h = makeHouse(rng(s * 104729)); h.enter(); run(h, 8); h.setWand(true); run(h, 40, t => [480 + Math.sin(t) * 200, 400]); easy += h.catches / (h.catches + h.misses);
  h = makeHouse(rng(s * 1299709)); h.enter(); run(h, 8); h.setWand(true); run(h, 90, t => [480 + Math.sin(t * 7) * 400, 60]); sulk = sulk || h.events.includes("sulk");
}
ok(easy / 8 > .6, "慢拖好抓 " + easy / 8); ok(sulk, "甩太快会赌气");
const rate = total / (total + miss); ok(rate > .25 && rate < .85, "难度 " + rate);
console.log(`${n} checks, ${fails} failed; 普通挥动抓到 ${Math.round(rate * 100)}%，慢拖 ${Math.round(easy / 8 * 100)}%`);
process.exit(fails ? 1 : 0);
