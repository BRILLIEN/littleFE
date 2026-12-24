/* 手机这一边的联动：和 core/pet.h 说同一种话。线路可以是真蓝牙，也可以是页面里的模拟板子。
   线路：{ open(onFrame, onClose) → Promise<每帧最多几个字节>, send(Uint8Array) → Promise, close() } */
const M = { HELLO: 1, TAKE: 2, GOT: 3, GIVE: 4, BACKUP: 5, LOOK: 6, ACT: 7, WAND: 8, CENTER: 9, RECALL: 10, INFO: 0x81, CAT: 0x82, SAY: 0x83, AIM: 0x84, COME: 0x85 };
const HOME = 0, LENT = 1;
function makeLink(wire, { key, now, on }) {
  const L = { state: "off", mine: false, where: HOME, lease: 0, battery: -1, charging: false, aim: null, aimAt: 0 };
  let max = 20, chain = Promise.resolve(), rx = [], next = -1, stopped = false, timer = 0, lostAt = 0, asked = 0, giving = 0, gift = null;
  const u32 = (d, i) => new DataView(d.buffer, d.byteOffset).getUint32(i, true);
  const cat = v => { const d = new Uint8Array(9 + v.bytes.length), z = new DataView(d.buffer); z.setUint32(1, L.lease, true); z.setUint32(5, v.sum, true); d.set(v.bytes, 9); return d; };
  function send(type, d = new Uint8Array(0)) {
    const room = max - 2, fs = [];
    for (let at = 0, i = 0; at < d.length || !i; i++) { const k = Math.min(room, d.length - at), f = new Uint8Array(k + 2); f[0] = type; f[1] = i | (at + k >= d.length ? 128 : 0); f.set(d.subarray(at, at + k), 2); fs.push(f); at += k; }
    chain = chain.then(async () => { for (const f of fs) await wire.send(f); }).catch(() => { /* 断了：onClose 会处理 */ });
    return chain;
  }
  function hello() { const d = new Uint8Array(25); d[0] = 1; d.set(key, 1); new DataView(d.buffer).setBigInt64(17, BigInt(now()), true); send(M.HELLO, d); }
  function drop() { if (L.mine) { L.mine = false; giving = 0; on.gone(); } }
  function message(t, d) {
    if (t === M.INFO && d.length === 11) {
      if (d[0] !== 1) { on.error("板子的程序版本和这个 App 对不上，请更新固件。"); L.close(); return; }
      L.where = d[2]; const lease = u32(d, 3); L.battery = d[7] > 100 ? -1 : d[7]; L.charging = !!d[8];
      if (L.mine && (L.where !== LENT || lease !== L.lease)) drop(); /* 板子说了算 */
      if (!d[1]) { if (L.state !== "ask") { L.state = "ask"; on.state(); } return; }
      if (L.state !== "on") { L.state = "on"; on.state(); }
      if (L.where !== LENT) asked = 0;
      on.info();
    } else if (t === M.CAT && d.length > 9) {
      const lease = u32(d, 1), ok = on.cat(d.slice(9), u32(d, 5), !!d[0] && !!asked);
      if (d[0] && asked && ok) { asked = 0; L.lease = lease; L.mine = true; L.where = LENT; const g = new Uint8Array(4); new DataView(g.buffer).setUint32(0, lease, true); send(M.GOT, g); on.got(); }
    } else if (t === M.LOOK && d.length === 52) on.look(Array.from({ length: 13 }, (_, i) => u32(d, i * 4)));
    else if (t === M.SAY && d.length === 3) on.say(d[0], d[1], !!d[2]);
    else if (t === M.AIM && d.length === 4) { const z = new DataView(d.buffer, d.byteOffset); L.aim = [z.getInt16(0, true) / 1e4, z.getInt16(2, true) / 1e4]; L.aimAt = performance.now(); }
    else if (t === M.COME) on.come();
  }
  function frame(f) {
    if (f.length < 2) return; const i = f[1] & 127;
    if (!i) { rx = []; next = 0; }
    if (i !== next) { next = -1; return; }
    rx.push(...f.subarray(2)); next++;
    if (f[1] & 128) { next = -1; message(f[0], new Uint8Array(rx)); }
  }
  async function open() {
    try { max = Math.max(20, Math.min(244, await wire.open(frame, closed))); if (stopped) { wire.close(); return; } next = -1; lostAt = 0; chain = Promise.resolve(); hello(); }
    catch (e) { if (L.state === "wait") again(); else { L.state = "off"; stopped = true; on.error(e.name === "NotFoundError" ? "" : "没连上：" + e.message); on.state(); } }
  }
  function again() { if (stopped) return; if (performance.now() - lostAt > 110000) { finish(); return; } timer = setTimeout(open, 2500); }
  function closed() { if (stopped || L.state === "wait") return; L.state = "wait"; L.aim = null; lostAt = performance.now(); on.state(); again(); }
  function finish() { stopped = true; clearTimeout(timer); L.state = "off"; drop(); on.state(); } /* 两分钟到了，猫已经自己回板子 */
  L.open = () => { L.state = "opening"; on.state(); return open(); };
  L.close = () => { if (stopped) return; finish(); wire.close(); };
  L.take = () => { asked = performance.now(); send(M.TAKE); };
  L.give = v => { gift = v; giving = performance.now(); send(M.GIVE, cat(v)); };
  L.backup = v => { if (L.mine && !giving && L.state === "on") send(M.BACKUP, cat(v)); };
  L.act = (a, x = 0, y = 0) => { const d = new Uint8Array(9), z = new DataView(d.buffer); d[0] = a; z.setInt32(1, x, true); z.setInt32(5, y, true); send(M.ACT, d); };
  L.look = v => { const d = new Uint8Array(52), z = new DataView(d.buffer); v.forEach((x, i) => z.setUint32(i * 4, x, true)); send(M.LOOK, d); };
  L.wand = v => { L.aim = null; send(M.WAND, new Uint8Array([v ? 1 : 0])); };
  L.center = () => send(M.CENTER);
  L.recall = () => send(M.RECALL);
  L.tick = () => { /* 每秒几次 */
    const t = performance.now(); if (L.state !== "on") return;
    if (asked && t - asked > 6000) { asked = 0; on.error("它没跳过来，再试一次。"); }
    if (giving && L.mine && t - giving > 3000) { giving = t; send(M.GIVE, cat(gift)); } /* 没收到回话就重送，编号一样，重复了也没关系 */
  };
  return L;
}

const BLE = { service: "6c666531-1c5a-4d0e-9a57-0c6174000001", rx: "6c666531-1c5a-4d0e-9a57-0c6174000002", tx: "6c666531-1c5a-4d0e-9a57-0c6174000003" };
function bleWire() {
  let dev, rx, lost;
  return {
    async open(onFrame, onClose) {
      if (!dev) { dev = await navigator.bluetooth.requestDevice({ filters: [{ services: [BLE.service] }] }); dev.addEventListener("gattserverdisconnected", () => lost && lost()); }
      const s = await (await dev.gatt.connect()).getPrimaryService(BLE.service), tx = await s.getCharacteristic(BLE.tx);
      rx = await s.getCharacteristic(BLE.rx); lost = onClose;
      if (!tx.mine) { tx.mine = true; tx.addEventListener("characteristicvaluechanged", e => { const v = e.target.value; onFrame(new Uint8Array(v.buffer.slice(v.byteOffset, v.byteOffset + v.byteLength))); }); }
      await tx.startNotifications();
      return 182;
    },
    send: f => rx.writeValueWithResponse(f),
    close() { lost = null; if (dev && dev.gatt.connected) dev.gatt.disconnect(); },
  };
}
/* 安卓 App：蓝牙由外壳去连，见 android/。外壳用 nativeEvent(名字, 值) 回话 */
const NATIVE = typeof Native === "object" && Native.bleOpen ? Native : null, heard = {};
const nativeEvent = (name, v) => { const f = heard[name]; if (f) f(v); };
if (NATIVE) self.nativeEvent = nativeEvent;
function nativeWire() {
  let sent = null;
  const quiet = () => { for (const k of ["opened", "failed", "sent", "frame", "closed"]) heard[k] = null; if (sent) { sent.no(new Error("断开了")); sent = null; } };
  return {
    open(onFrame, onClose) {
      return new Promise((yes, no) => {
        heard.opened = yes; heard.failed = s => no(new Error(s));
        heard.frame = s => onFrame(Uint8Array.from(atob(s), c => c.charCodeAt(0)));
        heard.sent = ok => { const p = sent; sent = null; if (p) ok ? p.yes() : p.no(new Error("没发出去")); };
        heard.closed = () => { quiet(); onClose(); };
        NATIVE.bleOpen();
      });
    },
    send(f) { return new Promise((yes, no) => { sent = { yes, no }; NATIVE.bleSend(btoa(String.fromCharCode(...f))); }); },
    close() { quiet(); NATIVE.bleClose(); },
  };
}
/* 模拟的板子：b 是另一个 wasm 实例 */
function simWire(b, power) {
  let onF = null, onC = null;
  const w = {
    async open(f, c) { await new Promise(r => setTimeout(r, 300)); if (!power.on) throw new Error("模拟板子走远了"); onF = f; onC = c; b.p_up(182); return 182; },
    async send(f) { await new Promise(r => setTimeout(r, 6)); if (!onF) throw new Error("断开了"); new Uint8Array(b.memory.buffer, b.p_in(), 256).set(f); b.p_rx(f.length); },
    pump() { const n = b.p_take(); if (!n) return; const m = new Uint8Array(b.memory.buffer).slice(b.p_box(), b.p_box() + n); for (let i = 0; i < n; i += m[i] + 1) if (onF) onF(m.subarray(i + 1, i + 1 + m[i])); },
    cut() { if (!onF) return; onF = null; b.p_down(); const c = onC; onC = null; c(); },
    close() { onF = onC = null; b.p_down(); },
  };
  return w;
}
