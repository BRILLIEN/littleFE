const { makeHouse, HW, PLANE, ROPE, SPOT } = require("../web/house.js");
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
