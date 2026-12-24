/* 逛街：进出店、买东西、猫自己买零食、乱点不出错 */
const { makeStreet, SHOPS } = require("../web/street.js");
let n = 0, fails = 0; const ok = (c, m) => { n++; if (!c) { fails++; if (fails < 20) console.log("FAIL", m); } };
const rng = s => () => (s = (s * 16807) % 2147483647) / 2147483647;
const PRICE = [8, 12, 18, 30, 30, 60, 90, 150, 100, 180, 260, 140, 60, 50, 80, 120], names = PRICE.map((_, i) => "物" + i);
const wallet = coins => { const a = { c: coins, p: 0, w: 5, have: Array(16).fill(0), treated: 0 }; const full = i => a.have[i] >= (i < 4 ? 9 : 1);
  return Object.assign(a, { coins: () => a.c, price: i => PRICE[i], full, wish: () => a.w, canTreat: () => a.p >= 8, treat: () => { if (a.p < 8) return -1; a.p -= 8; a.treated++; return 0; }, buy: i => { if (full(i)) return 3; if (a.c < PRICE[i]) return 2; a.c -= PRICE[i]; a.have[i]++; if (i === a.w) { a.w = -1; return 1; } return 0; } }); };
const run = (k, sec, env) => { for (let i = 0; i < sec * 60; i++) { k.update(1 / 60, env); ok(k.cat.x > -5 && k.cat.x < 485 && k.cat.y > 120 && k.cat.y < 175 && k.cam >= 0 && k.cam <= 160 && k.text(names).length > 2 && k.mood(), `状态 ${k.cat.x} ${k.cat.y} ${k.cam}`); } };
for (let s = 0; s < 4; s++) {
  const a = wallet(100), k = makeStreet(a, rng(s + 3)); k.start(); run(k, 2);
  while (Math.abs(k.cam - Math.max(0, Math.min(160, SHOPS[s].x - 100))) > 40) { k.click(k.cam < SHOPS[s].x - 100 ? 300 : 30, 150); run(k, 2); }
  ok(k.click(SHOPS[s].x + 20 - k.cam, 80) === "shop", "点店铺"); run(k, 7); ok(k.mode === "shop" && k.shop === s, "进店 " + s); ok(k.click(60, 85) === "keeper" && k.text(names).includes("店长"), "店长说话");
  const b = k.slot(1); ok(k.click(b[0] + 9, b[1] + 9) === "item" && k.sel === s * 4 + 1 && a.c === 100, "先选中，不花钱"); run(k, 4); ok(k.text(names).includes("币"), "报价");
  const id = k.sel, had = a.c, res = k.buy(); ok(a.c === (PRICE[id] <= had ? had - PRICE[id] : had) && (res < 2) === (PRICE[id] <= had), "买 " + id); ok(!!k.got === res < 2 && k.events.length === (res < 2 ? 1 : 0), "买到才庆祝");
  if (res === 2) ok(k.mood() === "sad" && k.text(names).includes("还差"), "钱不够");
  if (id >= 4 && res < 2) ok(k.buy() === 3 && a.have[id] === 1, "不重复买");
  k.back(); run(k, 3); ok(k.mode === "street" && k.sel === -1, "回街上");
}
{ const a = wallet(0), k = makeStreet(a, rng(9)); a.p = 8; k.start(); run(k, 14); ok(a.treated === 1 && a.p === 0 && a.c === 0 && k.events.some(e => e.kind === "treat"), "自己买零食"); run(k, 30); ok(a.treated === 1, "没钱就不买"); }
{ const a = wallet(0), k = makeStreet(a, rng(11)); k.start(); run(k, 3); run(k, 3, { asleep: true }); ok(k.cat.act === "sleep" && k.mood() === "asleep" && k.click(100, 80) === "" && k.buy() === -1, "睡着不逛"); run(k, 2); ok(k.cat.act !== "sleep", "醒来"); }
for (let s = 1; s <= 12; s++) { const a = wallet(3000), r = rng(s * 911), k = makeStreet(a, rng(s)); a.p = 40; k.start(); for (let i = 0; i < 150; i++) { k.click(r() * 320, r() * 180); if (r() < .1) k.back(); run(k, r() * 1.5, { asleep: r() < .05 }); ok(a.c >= 0 && a.have.every((v, j) => v <= (j < 4 ? 9 : 1)), "乱点"); } }
console.log(`${n} checks, ${fails} failed`); process.exit(fails ? 1 : 0);
