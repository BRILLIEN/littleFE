/* 探险画面的走走停停：node tests/trek_web_test.js */
const { makeTrek, TLEG, CATX, CATY, FR, SAYS } = require("../web/trek.js");
let n = 0, bad = 0; const ok = (c, m) => { n++; if (!c) { bad++; if (bad < 20) console.log("FAIL", m); } };
FR.forEach((f, i) => f.rows.forEach(r => { ok(r.length === f.rows[0].length, "第 " + i + " 个朋友每行一样宽 " + r); for (const c of r) ok(c === "." || f.pal[c], "颜色 " + i + c); }));
ok(FR.length === 12 && SAYS.length === 12, "12 个朋友");
for (const click of [false, true]) {
  let bank = 60000, pos = 0; const got = [];
  const api = { bank: () => bank, pos: () => pos, walk(k) { k = Math.min(k, bank, TLEG - pos % TLEG); pos += k; bank -= k; if (!k || pos % TLEG) return null; const s = pos / TLEG, p = Math.floor(s / 4) % 6; return s % 4 === 0 ? { kind: 1, id: p, fresh: true } : s % 4 === 2 ? { kind: 3, id: p, fresh: true } : { kind: 2, id: p * 2 + (s % 4 === 3 ? 1 : 0), fresh: true }; } };
  const k = makeTrek(api); k.start(); let last = 0, t = 0;
  while ((bank || k.stop) && t < 900) {
    k.update(1 / 30); t += 1 / 30; ok(k.pos >= last && k.pos === pos, "只往前走"); last = k.pos;
    for (const e of k.events.splice(0)) { e.name = "x"; got.push(e); ok([0, 1, 2, 1][e.n % 4] === e.kind - 1, "画面和规则对得上"); if (e.kind === 2) ok(k.friendAt(e.n) === e.id, "画的朋友对得上"); }
    ok(k.text("某地").length > 3 && k.mood(), "有说明和表情"); if (k.stop) ok(k.cat.act !== "walk", "停下来了");
    if (click && k.stop && k.stop.kind > 1 && !k.stop.done && k.stop.t > .3) { const s = [k.screenX(k.stop.n), CATY - 5]; ok(k.click(...s) === (k.stop.kind === 2 ? "friend" : "gift") && k.stop.done, "点得到"); }
  }
  ok(got.length === 24 && pos === 60000, "走完一圈 " + got.length); ok(t < 420, "时间 " + t); console.log((click ? "点着走 " : "不点 ") + Math.round(t) + " 秒走完一圈");
  k.update(.05); ok(k.dry() && k.cat.act !== "walk" && k.text("某地").includes("走完"), "没步数就停"); ok(k.click(CATX, CATY - 10) === "cat" && k.mood() === "love", "能摸它");
  bank = 100; k.update(.05); ok(k.cat.act === "walk", "有步数又走"); k.update(.05, { asleep: true }); ok(k.cat.act === "sleep" && k.mood() === "asleep", "困了就睡"); const p = pos; k.update(.05, { asleep: true }); ok(pos === p, "睡着不走");
}
console.log(`${n} checks, ${bad} failed`); process.exit(bad ? 1 : 0);
