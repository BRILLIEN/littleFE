/* 手机版原型。规则全在 core/、face/（编译成 wasm）和 house.js 里，这里只管界面。 */
(async () => {
  const $ = id => document.getElementById(id), NAMES = Object.keys(CN), idx = n => NAMES.indexOf(n);
  const boot = async () => { const e = (await WebAssembly.instantiate(Uint8Array.from(atob(WASM), c => c.charCodeAt(0)), {})).instance.exports; if (e._initialize) e._initialize(); return e; };
  const w = await boot();
  const str = p => { const m = new Uint8Array(w.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.slice(p, e)); };
  const el = (tag, text, cls) => { const e = document.createElement(tag); if (text != null) e.textContent = text; if (cls) e.className = cls; return e; };
  const btn = (box, text, fn) => { const b = el("button", text); b.onclick = fn; box.append(b); return b; };
  const press = (box, i) => [...box.children].forEach((b, k) => b.setAttribute("aria-pressed", k === i));
  const text = (id, s) => { if ($(id).textContent !== s) $(id).textContent = s; };
  const pad = n => String(n).padStart(2, "0"), lim = (v, a, b) => v < a ? a : v > b ? b : v;
  const lookNow = () => new Uint32Array(w.memory.buffer, w.look_ptr(), 13);
  const valid = a => Array.isArray(a) && a.length === 13 && a.every((v, i) => Number.isInteger(v) && v >= 0 && v <= (i < 8 ? 0xFFFFFF : [5, 115, 130, 3, 6][i - 8]));
  const localNow = () => { const d = new Date(); return Math.floor(d / 1000) - d.getTimezoneOffset() * 60; };
  const stamp = () => { const n = w.b_now(), d = Math.floor(n / 86400); return { d, h: Math.floor(n % 86400 / 3600), m: Math.floor(n % 3600 / 60), wd: WD[d % 7] }; };

  /* ---------- 存档：猫的全部状态、外貌、它在哪里、最近的事 ---------- */
  const KEY = "littlefe-app-1", LOGS = [];
  let day0 = 0, speed = 1, dead = false;
  const b64 = u => btoa(String.fromCharCode(...u)), un64 = s => Uint8Array.from(atob(s), c => c.charCodeAt(0));
  const grab = () => { w.save_put(); return { bytes: new Uint8Array(w.memory.buffer, w.save_ptr(), w.save_size()).slice(), sum: w.save_sum() >>> 0 }; };
  function fill(u, sum) { if (u.length !== w.save_size()) return false; new Uint8Array(w.memory.buffer, w.save_ptr(), u.length).set(u); return (sum === undefined || w.save_sum() >>> 0 === sum) && !!w.save_get(); }
  const pack = () => ({ cat: b64(grab().bytes), look: [...lookNow()], out: hs.out, day0, log: LOGS.slice(0, 40) });
  function save() {
    if (dead || demo) return; /* 连着板子时，猫由板子存 */
    try { localStorage.setItem(KEY, JSON.stringify(pack())); } catch { /* 存不了就算了，照常玩 */ }
  }
  function load() {
    try { const s = JSON.parse(localStorage.getItem(KEY)); return valid(s.look) && fill(un64(s.cat)) ? s : null; } catch { return null; }
  }

  /* ---------- 小猫的日子 ---------- */
  const hs = makeHouse();
  /* 连着板子时：link.mine 表示猫在手机里，由这里过日子；否则这里只是板子的镜子，操作都发过去 */
  let link = null, demo = null;
  const mirror = () => !!demo && !link.mine;
  const act = (a, x, y) => { if (!mirror()) return w.b_act(a, x || 0, y || 0); if (link.state === "on") link.act(a, x, y); else tell("板子没连上，等它回来"); return 1; };
  let hold = 0, carry = 0, working = null, over = -1, overUntil = 0, trying = 0, noteUntil = 0, note = "";
  const tell = (s, secs = 3.5) => { if (s) { note = s; noteUntil = performance.now() + secs * 1000; } };
  function drawLog() { $("log").replaceChildren(...LOGS.slice(0, 40).map(([t, s]) => { const li = el("li"); li.append(el("time", t), el("span", s)); return li; })); }
  function log(s) { const t = stamp(); LOGS.unshift([`第${t.d - day0 + 1}天 ${pad(t.h)}:${pad(t.m)}`, s]); LOGS.length = Math.min(LOGS.length, 60); drawLog(); }
  let pushT = 0;
  const PUSH = { 1: "该动一动啦", 2: "说好的运动呢？", 3: "喵！今天还没运动！", 5: "我回来了", 6: "我走了，运动了再来找我", 8: "平时这个点你都在运动，我等你" };
  function push(s) { text("ptxt", s); $("push").hidden = false; pushT = performance.now() + 5000; }
  $("push").onclick = () => { $("push").hidden = true; location.hash = "sport"; };
  function grew() {
    for (let k; (k = w.g_event());) grewOne(k, w.g_id(), w.g_fresh());
  }
  function grewOne(k, id, fresh) {
      if (k === 1) log(`成长值 +${id}`);
      if (k === 2) { log(`亲密度升到 ${id} 级，解锁功能：${str(w.g_feature_name(id - 2))}`); push(`我们的亲密度 ${id} 级了`); }
      if (k === 3) log(`解锁：${str(w.g_unlock_name(id))}`);
      if (k === 4) { const n = str(w.g_gift_name(id)); log(`它叼回来一件${TIER[w.g_gift_tier(id)]}礼物：${n}` + (fresh ? "，第一次收到" : "，重复的换成 3 点成长值")); push(`给你带了${n}`); }
  }
  function drain() {
    if (mirror()) return;
    said(w.b_say());
    grew();
  }
  function said(s) {
    if (s && SAY[s]) { log(SAY[s]); if (PUSH[s]) push(PUSH[s]); if (speed > 60 && PUSH[s] && (speed < 86400 || s === 5 || s === 6)) hold = performance.now() + (s > 4 ? 2500 : speed > 3600 ? 250 : 900); }
  }
  const did = f => { f(); if (!demo) w.b_step(1); drain(); show(); save(); };
  const goal = () => w.cfg(4);
  const away = () => w.b_why() === 6, asleep = () => w.b_mood() === idx("asleep");

  function live(dt) {
    if (!speed || performance.now() < hold || mirror()) return;
    if (demo) carry = localNow() - w.b_now(); /* 和板子用同一个时间 */
    else if (speed === 1) carry = Math.max(carry + dt, Math.min(3600, localNow() - w.b_now())); /* 实时：切回来时补上离开的时间 */
    else carry += dt * speed;
    while (carry >= 1) { const n = Math.min(60, Math.floor(carry)); w.b_step(n); carry -= n; drain(); if (performance.now() < hold) { carry = 0; break; } }
  }

  /* ---------- 各页的内容 ---------- */
  let seen = {};
  const once = (k, v, f) => { if (seen[k] !== v) { seen[k] = v; f(); } };
  function show() {
    const m = working ? idx("workout") : over >= 0 ? over : hs.out && hs.mood() ? idx(hs.mood()) : -1;
    w.b_show(m);
    const t = stamp(), steps = w.b_today_steps(), p = w.b_progress(), why = w.b_why(), day = t.d - day0 + 1;
    text("clock", `第 ${day} 天 周${t.wd} ${pad(t.h)}:${pad(t.m)}`);
    const lost = why === 6;
    text("say", performance.now() < noteUntil ? note : lost ? "它离家出走了，只留下一张字条" : hs.out ? hs.text() : asleep() ? "它在板子上睡着了" : `它在板子上，心情：${CN[NAMES[w.b_mood()]]}`);
    text("state", lost ? `走满 ${goal()} 步，再做一项运动，就能找回它。` : (WHY[why] ? WHY[why] + "。" : "") + `今天走了 ${steps} 步，进度 ${Math.round(p * 100)}%`);
    text("how", lost ? "" : hs.wand && demo ? "拿着板子，顶边指向屏幕，像甩遥控器一样甩羽毛；手指滑动也可以。甩得太快它扑不到，会赌气。" : hs.wand ? "手指在小屋里滑动来甩羽毛，滑到边上画面会跟过去。甩得太快它扑不到，会赌气。" : hs.out ? "点家具它会跑来玩，摸它会开心，左右拖动看整个小屋。" : "来回摸它的脸会开心，戳它会疼。");
    $("wand").disabled = lost || !hs.out; text("wand", hs.wand ? "放下逗猫棒" : "拿起逗猫棒");
    const other = mirror() && link.where === LENT;
    if (other && performance.now() >= noteUntil) text("say", "它还在别的手机里，或者上次没回家");
    $("swap").disabled = lost || (!!demo && link.state !== "on"); text("swap", other ? "叫它回家" : hs.out ? hs.cat.then === "gone" && hs.cat.act !== "gone" ? "正在回去" : "让它回板子" : "叫它来小屋");
    $("big").hidden = hs.out || lost; $("mini").hidden = !hs.out;
    text("where", lost ? "猫不在" : hs.out ? "猫在手机小屋里" : "猫在板子上"); showLink();
    /* 运动 */
    const done = w.b_day(0) === 1, exs = EX.map((_, i) => w.b_ex(i));
    text("steps", steps.toLocaleString("zh-CN")); text("goal", `目标 ${goal().toLocaleString("zh-CN")} 步，加任意一项运动`);
    $("pbar").style.width = p * 100 + "%";
    text("ptext", done ? "今天打卡完成" : w.b_day(0) === 2 ? "今天休息" : p >= .5 && steps >= goal() ? "步数够了，还差一项运动" : steps >= goal() || exs.some((n, i) => n >= EXN[i]) ? `运动做了，还差 ${Math.max(0, goal() - steps)} 步` : `还差 ${goal() - steps} 步和一项运动`);
    once("ex", exs.join(), () => $("ex").replaceChildren(...EX.map((n, i) => { const b = el("button", n), u = i < 3 ? "个" : "秒"; b.className = exs[i] >= EXN[i] ? "ok" : ""; b.append(el("small", exs[i] >= EXN[i] ? `完成，做了 ${exs[i]} ${u}` : exs[i] ? `${exs[i]} / ${EXN[i]} ${u}` : `${EXN[i]} ${u}`)); b.onclick = () => startWork(i); return b; })));
    text("streak", `连续打卡 ${w.b_streak()} 天`);
    const cal = [6, 5, 4, 3, 2, 1, 0].map(b => w.b_day(b));
    once("cal", cal.join() + t.d, () => $("cal").replaceChildren(...cal.map((v, i) => { const d = t.d - 6 + i, e = el("span", WD[d % 7]); if (v > 0 || v === 0 && i < 6 && d > day0) e.className = "d" + v; e.title = v < 0 ? "" : ["没完成", "完成", "休息"][v]; return e; })));
    $("rest").disabled = done || w.b_day(0) === 2;
    /* 成长 */
    once("grow", [w.g_points(), w.g_total(), t.d].join(), () => {
      const g = w.g_points(), s = w.g_level(), top = w.g_features() + 1, a = w.g_level_at(s), z = s < top ? w.g_level_at(s + 1) : 0;
      text("lv", String(s)); $("gbar").style.width = (z ? (g - a) / (z - a) * 100 : 100) + "%";
      text("gnote", `陪伴 ${day} 天，累计打卡 ${w.g_total()} 天，成长值 ${g}。` + (z ? `还差 ${z - g} 分升级，解锁${str(w.g_feature_name(s - 1))}。` : "已经满级。"));
      const F = [], G = []; let n = 0;
      for (let i = 0; i < w.g_features(); i++) { const e = el("span", str(w.g_feature_name(i)), w.g_feature(i) ? "g" : ""); e.append(el("small", w.g_feature(i) ? "已解锁" : `${i + 2} 级`)); F.push(e); }
      for (let i = 0; i < w.g_gifts(); i++) { const c = w.g_gift(i); n += c > 0; G.push(el("span", c ? str(w.g_gift_name(i)) + (c > 1 ? " ×" + c : "") : "？", c ? "g t" + w.g_gift_tier(i) : "")); }
      $("feats").replaceChildren(...F); $("gifts").replaceChildren(...G); text("gh", `它带回来的礼物 ${n}/${w.g_gifts()}`); drawWear();
    });
  }

  /* ---------- 运动计数：原型里自动数，以后由板子数 ---------- */
  function startWork(i) { working = { i, n: 0, t: 0, from: performance.now() }; $("work").hidden = false; text("wname", EX[i]); text("wnote", NATIVE ? (i < 3 ? "做一个，点一下屏幕" : "开始计时了，做完点下面的按钮") : i < 3 ? "演示：假装板子正在帮你数" : "演示：时间走得比实际快 10 倍"); if (NATIVE) NATIVE.awake(true); $("wend").focus(); show(); }
  function tickWork(dt) {
    const k = working; k.t += dt; if (!NATIVE) k.n = Math.min(999, Math.floor(k.t * (k.i < 3 ? 4 : 10))); else if (k.i > 2) k.n = Math.min(999, Math.floor((performance.now() - k.from) / 1000));
    text("cnt", String(k.n)); text("wend", k.n >= EXN[k.i] ? "达标了，完成" : `结束，记下 ${k.n} ${k.i < 3 ? "个" : "秒"}`);
  }
  $("work").onpointerdown = e => { if (NATIVE && working && working.i < 3 && !e.target.closest("button")) working.n = Math.min(999, working.n + 1); };
  $("wend").onclick = () => { const { i, n } = working; working = null; if (NATIVE) NATIVE.awake(false); $("work").hidden = true; if (n) did(() => { act(3, i, n); log(`你做了 ${n} ${i < 3 ? "个" : "秒"}${EX[i]}`); }); else show(); };
  $("rest").onclick = () => mirror() ? act(4) : did(() => log(w.b_rest() ? "你用了本周的休息卡" : "休息卡用不了：这周已经用过了"));
  text("hk", NATIVE ? "还没同步过" : "模拟数据，正式版读手机的步数和运动");
  heard.steps = r => { /* 手机给的是今天的总数，只补差的那部分，不会重复算 */
    if (!r.from) { text("hk", "没有读步数的权限，点同步再试一次"); return; }
    if (mirror() && link.state !== "on") return;
    did(() => {
      const more = r.steps - w.b_today_steps(); if (more > 0) { act(2, more); log(`从手机同步了 ${more} 步`); }
      if (r.minutes >= 1) act(6, Math.min(1439, r.minutes));
      const t = new Date(); text("hk", `手机今天 ${r.steps} 步` + (r.minutes ? `，运动 ${r.minutes} 分钟` : "") + `（${pad(t.getHours())}:${pad(t.getMinutes())}，${r.from === "health" ? "Health Connect" : "手机计步"}）`);
    });
  };
  $("sync").onclick = () => NATIVE ? NATIVE.steps(true) : did(() => { const n = 300 + Math.floor(Math.random() * 900); act(2, n); text("hk", `刚同步了 ${n} 步（模拟）`); log(`从手机同步了 ${n} 步`); });

  /* ---------- 捏脸 ---------- */
  const inputs = [], WEARS = 6, itemOn = (i, v) => i < WEARS ? v[12] === i + 1 : v[8] === i - 3, put = (i, on) => { if (i < WEARS) lookNow()[12] = on ? i + 1 : 0; else lookNow()[8] = on ? i - 3 : 0; };
  const strip = () => { let n = 0; for (let i = 0; i < w.g_unlocks(); i++) if (!w.g_unlocked(i) && itemOn(i, lookNow())) { put(i, false); n++; } return n; };
  let queued = false, lookDirty = false, lookSent = 0;
  function changed(quiet) {
    const v = lookNow(), now = [...v]; let hit = -1;
    inputs.forEach((f, i) => f && f(now[i])); $("code").value = JSON.stringify(now); drawWear();
    for (let i = 0; i < w.presets(); i++) { w.preset(i); if ([...lookNow()].every((x, k) => x === now[k])) hit = i; }
    lookNow().set(now); press($("presets"), hit);
    if (!queued) { queued = true; requestAnimationFrame(() => { queued = false; trying = 0; w.apply(); save(); }); }
    if (!quiet) lookDirty = true;
  }
  function drawWear() {
    $("wear").replaceChildren();
    for (let i = 0; i < w.g_unlocks(); i++) {
      const ok = w.g_unlocked(i), n = w.g_unlock_n(i), by = w.g_unlock_by(i), b = btn($("wear"), str(w.g_unlock_name(i)), () => {
        if (ok) { put(i, !itemOn(i, lookNow())); changed(); return; }
        const keep = [...lookNow()]; put(i, true); w.apply(); lookNow().set(keep); trying = performance.now() + 4000;
      });
      b.setAttribute("aria-pressed", !!ok && itemOn(i, lookNow()));
      if (!ok) { b.className = "lock"; b.append(el("small", `${BY[by]} ${Math.min(w.g_have(i), n)}/${n} ${UNIT[by]}`)); }
    }
  }
  for (let i = 0; i < w.presets(); i++) btn($("presets"), str(w.preset_name(i)), () => { w.preset(i); changed(); });
  COLORS.forEach((n, i) => { const l = el("label"), c = el("input"); c.type = "color"; c.id = "color" + i; l.append(c, n); $("colors").append(l); c.oninput = () => { lookNow()[i] = parseInt(c.value.slice(1), 16); changed(); }; inputs[i] = v => { c.value = "#" + v.toString(16).padStart(6, "0"); }; });
  const PAT = [0, 1, 2, 5]; ["头顶", "虎斑", "三花", "额头一点"].forEach((n, i) => btn($("pattern"), n, () => { lookNow()[8] = PAT[i]; changed(); })); inputs[8] = v => press($("pattern"), PAT.indexOf(v));
  [["眼睛大小", 80, 115, "%"], ["瞳孔大小", 50, 130, "%"], ["每侧胡须", 0, 3, "根"]].forEach(([n, a, b, u], k) => { const l = el("label", null, "sl"), r = el("input"), o = el("output"); r.type = "range"; r.id = "slider" + k; r.min = a; r.max = b; l.append(el("span", n), r, o); $("sliders").append(l); r.oninput = () => { lookNow()[9 + k] = +r.value; changed(); }; inputs[9 + k] = v => { r.value = v; o.textContent = v + u; }; });
  const react = (n, secs) => { over = idx(n); overUntil = performance.now() + secs * 1000; };
  NAMES.forEach(n => btn($("moods"), CN[n], () => react(n, 4)));
  $("copy").onclick = async () => { try { await navigator.clipboard.writeText($("code").value); text("msg", "已复制。"); } catch { $("code").select(); text("msg", "已选中，长按复制。"); } };
  $("load").onclick = () => { let a; try { a = JSON.parse($("code").value); } catch { /* 下面会提示 */ } if (!valid(a)) { text("msg", "这段代码不完整，没有套用。"); return; } lookNow().set(a); const n = strip(); changed(); text("msg", n ? "已套用，还没解锁的配饰或花纹先去掉了。" : "已套用。"); };

  /* 摸脸、戳脸 */
  for (const cv of [$("bigface"), $("lookface")]) {
    let x0 = 0, y0 = 0, rub = 0, paid = 0;
    const at = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * 2 - 1, (e.clientY - r.top) / r.height * 2 - 1]; };
    cv.onpointerdown = e => { [x0, y0] = at(e); rub = paid = 0; cv.setPointerCapture(e.pointerId); w.look_at(x0, y0, 1.2); };
    cv.onpointermove = e => { const [x, y] = at(e); w.look_at(x, y, 1.2); if (e.buttons) { rub += Math.hypot(x - x0, y - y0); if (rub - paid > 2 && !away()) { paid = rub; over = -1; if (hs.out) react("love", 1.5); act(0); drain(); } } x0 = x; y0 = y; };
    cv.onpointerup = () => { if (rub < .15 && !away()) { over = -1; if (hs.out) react("ouch", 1); act(1); drain(); show(); } };
  }

  /* ---------- 小屋：竖屏只看得到一截，画面跟着猫走 ---------- */
  const stage = $("stage"), hc = $("hc"), hx = hc.getContext("2d"), low = document.createElement("canvas"), rooms = {}; low.width = PW; low.height = PH;
  for (const k in ROOMS) { rooms[k] = new Image(); rooms[k].src = ROOMS[k]; }
  let zoom = 2, dpr = 1, vw = PW, cam = PW * .25, panned = 0, finger = null, drag = null;
  function size() {
    dpr = devicePixelRatio || 1; const W = $("app").clientWidth, H = Math.min($("main").clientHeight * .69, W * 1.4);
    zoom = Math.max(1, Math.floor(H * dpr / PH)); const bw = Math.min(Math.ceil(W * dpr), PW * zoom);
    vw = bw / zoom; if (hc.width !== bw || hc.height !== PH * zoom) { hc.width = bw; hc.height = PH * zoom; hc.style.width = bw / dpr + "px"; hc.style.height = PH * zoom / dpr + "px"; hc.style.margin = "0 auto"; }
  }
  new ResizeObserver(size).observe($("main"));
  const hat = e => { const r = hc.getBoundingClientRect(); return [(e.clientX - r.left) * dpr / zoom, (e.clientY - r.top) * dpr / zoom]; }; /* 屏幕上的像素格 */
  const world = ([x, y]) => [(x + cam) * 3, y * 3];
  hc.onpointerdown = e => { hc.setPointerCapture(e.pointerId); finger = hat(e); const [x, y] = world(finger); drag = { x: finger[0], cam, moved: 0, rub: 0, cat: !hs.wand && hs.hit(x, y), touch: e.pointerType !== "mouse" }; };
  hc.onpointermove = e => {
    const p = hat(e), old = finger || p; if (!drag && !hs.wand) { const [x, y] = world(p); hs.over = hs.hit(x, y) ? null : hs.spot(x, y); finger = p; return; }
    finger = p; if (!drag) return; const d = Math.hypot(p[0] - old[0], p[1] - old[1]); drag.moved += d;
    if (hs.wand) return;
    if (drag.cat) { drag.rub += d; if (drag.rub > 45) { drag.rub = 0; w.b_stroke(); tell("它眯起眼睛，很舒服", 2); drain(); } }
    else if (Math.abs(p[0] - drag.x) > 4) { cam = lim(drag.cam + drag.x - p[0], 0, PW - vw); panned = performance.now() + 5000; }
  };
  const lift = e => {
    if (!drag) return; const k = drag; drag = null; hs.over = null; if (e.type === "pointercancel" || hs.wand || k.moved > 5) return;
    const [x, y] = world(finger);
    if (k.cat) { w.b_stroke(); tell("你摸了摸它", 2); drain(); return; }
    const n = w.g_gifts(), gs = Array.from({ length: n }, (_, i) => w.g_gift(i)), nm = gs.map((_, i) => str(w.g_gift_name(i)));
    tell(hs.poke(x, y, gs, nm));
  };
  hc.onpointerup = lift; hc.onpointercancel = lift; hc.onpointerleave = () => { hs.over = null; };
  $("wand").onclick = () => {
    if (!hs.wand && asleep()) { tell("它睡着了，先摸摸它叫醒"); return; }
    if (!hs.wand && speed !== 1) setSpeed(1);
    hs.setWand(!hs.wand); finger = null; show();
  };
  $("swap").onclick = $("mini").onclick = () => { if (hs.out) hs.leave(); else if (demo) { if (link.where === LENT) link.recall(); else { link.take(); tell("正在叫它过来", 5); } } else { over = -1; hs.enter(); cam = 0; } show(); save(); };
  function drawStage(dt) {
    hs.update(dt, { asleep: asleep(), away: away(), fast: speed >= 3600 });
    for (const e of hs.events.splice(0)) {
      if (e === "catch" || e === "play") { if (w.b_play()) log(e === "play" ? "你陪它在小屋里玩，成长值 +3" : "你陪它玩逗猫棒，成长值 +3"); if (e === "catch") tell(`它抓住了！抓到 ${hs.catches} 次`, 1.8); drain(); }
      if (e === "left") { tell("它回到板子上了", 2); if (demo && link.mine) link.give(grab()); save(); }
    }
    if (tab !== "house") return;
    if (hs.wand) {
      const tilt = link && link.aim && performance.now() - link.aimAt < 500 ? link.aim : null; /* 甩板子 */
      if (tilt && !drag) finger = [(tilt[0] + 1) / 2 * vw, 18 + (tilt[1] + 1) / 2 * (PH - 48)];
      const p = finger || [vw / 2, 60], edge = vw * .2, v = p[0] < edge ? p[0] / edge - 1 : p[0] > vw - edge ? (p[0] - vw + edge) / edge : 0;
      if (drag || tilt || !finger) cam += (finger ? lim(v, -1, 1) * 150 : lim(hs.cat.x / 3 - vw / 2 - cam, -80, 80)) * dt;
      const [x, y] = world(p); hs.aim(x, y - (drag && drag.touch ? 75 : 0));
    } else if (!drag && performance.now() > panned) cam += ((hs.out && hs.cat.act !== "gone" ? hs.cat.x / 3 : PW / 2) - vw / 2 - cam) * (1 - Math.exp(-dt * 2.5));
    cam = lim(cam, 0, Math.max(0, PW - vw));
    const c = world(finger || [vw / 2, 60]), g = hs.gaze(c[0], c[1]); if (hs.out) w.look_at(g[0], g[1], .3);
    drawHouse(low.getContext("2d"), hs, { look: lookNow(), mood: hs.mood() || NAMES[w.b_mood()], gaze: g, hour: stamp().h, gifts: Array.from({ length: w.g_gifts() }, (_, i) => w.g_gift(i)), pat: lookNow()[8], away: away(), rooms });
    hx.imageSmoothingEnabled = false; hx.drawImage(low, -Math.round(cam * zoom), 0, PW * zoom, PH * zoom);
    if (hs.out) drawNest($("nest").getContext("2d"), hs.wand, lim((hs.f.x - hs.tip.x) / 90, -1, 1));
  }

  /* ---------- 我的 ---------- */
  const hours = (a, b) => Array.from({ length: b - a + 1 }, (_, i) => [a + i, `${a + i}:00`]);
  const CFG = [[4, "每天目标步数", [3000, 4000, 6000, 8000, 10000].map(n => [n, n + " 步"])], [2, "没达标时几点开始催", hours(16, 21)], [3, "久坐多久叫我", [[0, "不叫"], [30, "30 分钟"], [60, "60 分钟"], [90, "90 分钟"]]], [0, "几点后安静", hours(21, 23)], [1, "几点起可以叫我", hours(6, 10)]];
  function drawCfg() { $("cfg").replaceChildren(...CFG.map(([k, n, opts]) => { const l = el("label", null, "line"), s = el("select"); s.id = "cfg" + k; for (const [v, t] of opts) { const o = el("option", t); o.value = v; s.append(o); } s.value = w.cfg(k); s.onchange = () => { act(5, k, +s.value); did(() => 0); }; l.append(el("span", n), s); return l; })); }
  const SPEEDS = [["实时", 1], ["10 分钟/秒", 600], ["1 小时/秒", 3600], ["1 天/秒", 86400]];
  function setSpeed(v) { speed = v; carry = 0; press($("speed"), SPEEDS.findIndex(s => s[1] === v)); }
  SPEEDS.forEach(([n, v]) => btn($("speed"), n, () => setSpeed(v)));
  $("walk").onclick = () => did(() => { act(2, 2000); log("你走了 2000 步"); text("rmsg", `今天一共 ${w.b_today_steps()} 步。`); });
  $("gym").onclick = () => did(() => { act(6, 20); log("手机记下了 20 分钟运动"); text("rmsg", "运动已记下。"); });

  /* ---------- 联动 ---------- */
  let sim = null, wandSent = false, linkMsg = "", backAt = 0;
  const say1 = s => { linkMsg = s; showLink(); };
  function phoneKey() { /* 板子靠它认出这台手机 */
    try { const s = localStorage.getItem("littlefe-key"); if (s) return un64(s); } catch { /* 下面新做一把 */ }
    const k = crypto.getRandomValues(new Uint8Array(16)); try { localStorage.setItem("littlefe-key", b64(k)); } catch { /* 下次要重新允许 */ } return k;
  }
  function enterLink() { demo = pack(); LOGS.length = 0; drawLog(); seen = {}; over = -1; setSpeed(1); hs.out = false; hs.setWand(false); $("demo").hidden = true; }
  function leaveLink() {
    link = null; if (sim) { $("sim").hidden = true; sim = null; }
    if (!demo) return; const s = demo; demo = null; fill(un64(s.cat)); lookNow().set(s.look); day0 = s.day0; LOGS.length = 0; LOGS.push(...s.log); drawLog(); seen = {}; changed(true); w.apply(); drawCfg();
    hs.out = false; hs.setWand(false); if (s.out) hs.enter(); $("demo").hidden = false; wandSent = false; setSpeed(1);
  }
  const on = {
    state() {
      if (link.state === "off") { leaveLink(); showLink(); return; }
      if (link.state === "on") { linkMsg = ""; $("push").hidden = true; if (!demo) { enterLink(); log("连上了板子"); } wandSent = false; }
      if (link.state === "ask") push("在板子上按一下 BOOT 键，允许这台手机");
      showLink();
    },
    info() { showLink(); },
    error(s) { say1(s); if (s) tell(s); },
    cat(bytes, sum, hand) { if (link.mine && !hand) return false; const g = w.cfg(4) + "," + w.cfg(0); if (!fill(bytes, sum)) return false; day0 = w.b_start_day(); if (g !== w.cfg(4) + "," + w.cfg(0) || !demo.shown) { demo.shown = true; drawCfg(); } return true; },
    look(v) { if (valid(v) && !lookDirty) { lookNow().set(v); changed(true); } },
    say(k, id, fresh) { if (link.mine) return; if (k) grewOne(k, id, fresh); else said(id); },
    got() { hs.enter(); cam = 0; over = -1; tell("它从板子跳过来了"); log("它从板子跳进手机小屋"); location.hash = "house"; },
    gone() { if (hs.out) { hs.out = false; hs.setWand(false); } log("它回到板子上了"); },
    come() { if (hs.out) { hs.leave(); tell("你摇了摇板子，它要回去了"); } },
  };
  function showLink() {
    const s = link ? link.state : "off", bat = link && link.battery >= 0 ? `，电量 ${link.battery}%` : "";
    text("lk", { off: linkMsg || (NATIVE || navigator.bluetooth ? "还没连接" : "这个浏览器没有蓝牙功能，可以先用模拟板子"), opening: "正在连接", ask: "在板子上按一下 BOOT 键，允许这台手机", on: (sim ? "已连上模拟板子" : "已连上") + bat, wait: "断开了，正在重连。两分钟连不上，猫会自己回板子" }[s]);
    $("ble").hidden = $("mock").hidden = s !== "off"; $("ble").disabled = !NATIVE && !navigator.bluetooth; $("cut").hidden = s === "off";
    $("aimc").hidden = !(demo && hs.wand);
  }
  function connect(wire) { linkMsg = ""; link = makeLink(wire, { key: phoneKey(), now: localNow, on }); link.open(); }
  $("ble").onclick = () => connect(NATIVE ? nativeWire() : bleWire());
  $("cut").onclick = () => { if (link.mine) link.give(grab()); const l = link; setTimeout(() => l.close(), l.mine ? 400 : 0); };
  $("aimc").onclick = () => link.center();
  addEventListener("pagehide", () => { if (link && link.mine) link.give(grab()); });
  $("mock").onclick = async () => {
    const b = await boot(), power = { on: true }; b.preset(0); b.start((Math.random() * 1e9 | 0) + 1); b.p_start(localNow(), (Math.random() * 1e9 | 0) + 1);
    const c = document.createElement("canvas"); c.width = c.height = 466; const x = c.getContext("2d");
    sim = { b, power, wire: simWire(b, power), c, x, img: x.createImageData(466, 466), out: $("simface").getContext("2d"), t0: performance.now(), aim: [0, 0], n: 0 };
    text("sfar", "拿远"); $("sim").hidden = false; connect(sim.wire);
  };
  $("sboot").onclick = () => { if (sim) { sim.b.p_boot(); if (hs.wand) sim.aim = [0, 0]; } };
  $("sshake").onclick = () => sim && sim.b.p_shake();
  $("sfar").onclick = () => { if (!sim) return; sim.power.on = !sim.power.on; text("sfar", sim.power.on ? "拿远" : "拿近"); if (!sim.power.on) sim.wire.cut(); };
  { const f = $("simface"); let x0 = 0, y0 = 0, rub = 0, paid = 0;
    const at = e => { const r = f.getBoundingClientRect(); return [lim((e.clientX - r.left) / r.width * 2 - 1, -1, 1), lim((e.clientY - r.top) / r.height * 2 - 1, -1, 1)]; };
    f.onpointerdown = e => { if (!sim) return; f.setPointerCapture(e.pointerId); [x0, y0] = at(e); rub = paid = 0; if (sim.b.p_state() & 8) sim.aim = [x0, y0]; };
    f.onpointermove = e => { if (!sim || !e.buttons) return; const [x, y] = at(e); if (sim.b.p_state() & 8) sim.aim = [x, y]; else { sim.b.look_at(x, y, 1.2); rub += Math.hypot(x - x0, y - y0); if (rub - paid > 2) { paid = rub; sim.b.p_touch(0); } } x0 = x; y0 = y; };
    f.onpointerup = () => { if (sim && !(sim.b.p_state() & 8) && rub < .15) sim.b.p_touch(1); };
  }
  function tickLink(t, dt) {
    if (sim) {
      const b = sim.b; b.p_tick(t - sim.t0); if ((sim.n += dt) > .033) { sim.n = 0; b.p_aim(...sim.aim); }
      const s = b.p_state(); if (link) sim.wire.pump(); if (!sim) return;
      if (b.frame(dt)) { sim.img.data.set(new Uint8ClampedArray(b.memory.buffer, b.pixels(), 466 * 466 * 4)); sim.x.putImageData(sim.img, 0, 0); sim.out.drawImage(sim.c, 0, 0); }
      text("simtxt", s & 4 ? "有手机想连，按 BOOT 允许" : s & 8 ? "在板子上拖动，当作甩它" : (s & 3) === 1 ? "猫在手机里，摇一摇叫它回来" : "可以摸它、戳它");
    }
    if (!link) return;
    link.tick();
    if (!demo) return;
    if (wandSent !== hs.wand && link.state === "on") { wandSent = hs.wand; link.wand(hs.wand); }
    if (lookDirty && t - lookSent > 120 && link.state === "on") { lookDirty = false; lookSent = t; link.look(lookNow()); }
    if (link.mine && t - backAt > 4000) { backAt = t; link.backup(grab()); }
  }
  /* 外壳：回到前台和每 5 分钟同步一次步数；告诉它今天做完没有，晚上好提醒 */
  let told = "", hiddenT = 0;
  if (NATIVE) {
    for (const id of ["speed", "walk", "gym"]) $(id).hidden = true; text("dh", "其他"); $("dn").hidden = true;
    heard.resumed = () => { NATIVE.steps(false); $("noti").hidden = NATIVE.canNotify(); }; $("noti").onclick = () => NATIVE.askNotify();
    setInterval(() => { if (!document.hidden) NATIVE.steps(false); }, 300000); setTimeout(heard.resumed, 1500);
  }
  function tellNative() { const done = w.b_day(0) > 0, s = w.cfg(2) + "," + done + stamp().d; if (s !== told) { told = s; NATIVE.remind(w.cfg(2), done); } }
  /* 切到别的 App 满一分钟，猫先回板子，由板子接着催你 */
  document.addEventListener("visibilitychange", () => { clearTimeout(hiddenT); if (document.hidden && link && link.mine) { link.backup(grab()); hiddenT = setTimeout(() => { if (document.hidden && link && link.mine) link.give(grab()); }, 60000); } });
  let sure = 0;
  $("reset").onclick = () => { if (performance.now() > sure) { sure = performance.now() + 4000; text("rmsg", "会清掉现在这只猫的进度，再点一次确认。"); return; } sure = 0; adopt(); text("rmsg", "新的小猫到家了。"); };
  function adopt() { const s = (Math.random() * 1e9 | 0) + 1; w.b_start(localNow(), s); day0 = stamp().d; LOGS.length = 0; log("它来到你家"); hold = carry = 0; seen = {}; strip(); changed(); drawCfg(); setSpeed(1); hs.out = false; hs.setWand(false); hs.enter(); show(); save(); }

  /* ---------- 标签页 ---------- */
  const ICON = { house: "M11 3h2v2h2v2h2v2h2v2h2v2h-2v8h-5v-6h-4v6H5v-8H3v-2h2V9h2V7h2V5h2z", sport: "M3 9h2V7h3v4h8V7h3v2h2v6h-2v2h-3v-4H8v4H5v-2H3z", look: "M4 4h2v2h2v2h8V6h2V4h2v14h-2v2H6v-2H4zM8 11v3h2v-3zM14 11v3h2v-3zM11 15v2h2v-2z", growth: "M5 5h5v2h4V5h5v2h2v5h-2v2h-2v2h-2v2h-2v2h-2v-2H9v-2H7v-2H5v-2H3V7h2z", me: "M9 3h6v2h2v6h-2v2H9v-2H7V5h2zM6 15h12v2h2v4H4v-4h2z" };
  const TABS = { house: "小屋", sport: "运动", look: "捏脸", growth: "成长", me: "我的" };
  let tab = "house";
  $("nav").innerHTML = Object.keys(TABS).map(k => `<a href="#${k}"><svg viewBox="0 0 24 24" aria-hidden="true"><path fill-rule="evenodd" d="${ICON[k]}"/></svg>${TABS[k]}</a>`).join("");
  function route() { const h = location.hash.slice(1); tab = TABS[h] ? h : "house"; if (tab !== "house" && hs.wand) hs.setWand(false); for (const k in TABS) $(k).classList.toggle("on", k === tab); [...$("nav").children].forEach(a => a.getAttribute("href") === "#" + tab ? a.setAttribute("aria-current", "page") : a.removeAttribute("aria-current")); $("main").scrollTop = 0; }
  $("nav").onclick = e => { const a = e.target.closest("a"); if (a) { e.preventDefault(); location.hash = a.getAttribute("href"); route(); } };
  addEventListener("hashchange", route);

  /* ---------- 开始 ---------- */
  w.preset(0); w.b_start(localNow(), 1); const old = load(); /* 先有一只猫，读档时才能核对版本 */
  w.start((Math.random() * 1e9 | 0) + 1);
  if (old) {
    lookNow().set(old.look); w.apply(); day0 = old.day0; LOGS.push(...old.log); drawLog(); changed(); drawCfg(); setSpeed(1);
    const gone = localNow() - w.b_now(); /* 补上没打开的这段时间；快进过的存档比现在晚，就不动 */
    for (let left = lim(gone, 0, 40 * 86400); left > 0; left -= 600) { w.b_step(Math.min(600, left)); w.b_say(); grew(); }
    if (old.out) hs.enter();
  } else adopt();
  size(); route(); show();
  const fc = document.createElement("canvas"), fx = fc.getContext("2d"); fc.width = fc.height = 466;
  const img = fx.createImageData(466, 466), faces = [...document.querySelectorAll("canvas.face")].map(c => [c, c.getContext("2d")]);
  let last = performance.now(), tick = 0;
  setInterval(save, 5000); addEventListener("pagehide", save); document.addEventListener("visibilitychange", save);
  self.claude?.hot?.snapshot?.(() => { save(); return {}; });
  function frame(t) {
    const dt = lim((t - last) / 1000, 0, .1); last = t;
    live(dt);
    tickLink(t, dt);
    if (working) tickWork(dt);
    if (trying && t > trying) { trying = 0; w.apply(); }
    if (over >= 0 && t > overUntil) over = -1;
    if (!$("push").hidden && t > pushT) $("push").hidden = true;
    if ((tick += dt) > .1) { tick = 0; show(); if (NATIVE) tellNative(); }
    drawStage(dt);
    if (w.frame(dt)) { img.data.set(new Uint8ClampedArray(w.memory.buffer, w.pixels(), 466 * 466 * 4)); fx.putImageData(img, 0, 0); }
    for (const [c, x] of faces) if (c.offsetParent) x.drawImage(fc, 0, 0);
    requestAnimationFrame(frame);
  }
  requestAnimationFrame(frame);
})().catch(e => { document.getElementById("say").textContent = "没能启动：" + e.message; });
