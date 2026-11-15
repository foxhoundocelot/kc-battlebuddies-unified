// KC Buddy Builder UI. Talks to the local server (bb/server.py) with a per-launch token.
"use strict";
const TOKEN = (location.hash.match(/t=([0-9a-f]+)/) || [])[1] || "";
const $ = (s, el = document) => el.querySelector(s);
const $$ = (s, el = document) => [...el.querySelectorAll(s)];
const esc = s => String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

const TYPE_COL = { NEUTRAL: "#b8bfd6", FIRE: "#ff7a3c", WATER: "#3c9cff", PLANT: "#39f252", MACHINE: "#31e2ff", BUG: "#b6e04a",
  ICE: "#9ef0ff", MYSTICAL: "#c07cff", MYST_MACH: "#a7a0ff", BUG_MACH: "#d4c84a", CYBORG: "#ff3c9c" };
const TYPE_LBL = t => ({ MYST_MACH: "GHOST/MACH", BUG_MACH: "BUG/MACH" }[t] || t);
const ACCENTS = ["#31e2ff", "#ff3c9c", "#ffc239", "#39f252", "#ff6562", "#a7a0ff", "#ff7a3c", "#3c9cff", "#b6e04a", "#eeeeee"];
const ANIMS = [["idle", 0, 8], ["flourish", 8, 4], ["attack", 12, 6], ["hurt", 18, 2], ["happy", 20, 3], ["ko", 23, 3], ["ready", 26, 4], ["victory", 30, 2]];
const STAT_LBL = { hp: "HP", attack: "ATK", defense: "DEF", speed: "SPD" };
const STAT_COL = { hp: "#39f252", attack: "#ff3c9c", defense: "#31e2ff", speed: "#ffc239" };

const S = { cat: null, list: [], id: null, b: null, check: null, tab: "buddy", sheet: null, rival: null, anim: "idle", pv: "card",
  ports: [], port: localStorage.getItem("kc_port") || "", portInfo: {}, job: null, jobSince: 0, slotSel: 0, mvFilter: "mine", mvSort: "power",
  state: null, file: null, editor: null, dirty: false, monitor: null };

// ---------------------------------------------------------------- server calls
async function api(name, args = {}) {
  const r = await fetch("/api/" + name, { method: "POST", headers: { "X-KC-Token": TOKEN, "Content-Type": "application/json" }, body: JSON.stringify(args) });
  if (r.status === 403) throw new Error("This page lost its connection to the app - restart KC Buddy Builder.");
  const j = await r.json();
  if (!j.ok) throw new Error(j.error || "Something went wrong.");
  return j.data;
}
function toast(msg, err) {
  const t = $("#toast"); t.textContent = msg; t.className = "on" + (err ? " err" : "");
  clearTimeout(toast.h); toast.h = setTimeout(() => (t.className = ""), err ? 4200 : 2200);
}
async function safe(fn) { try { return await fn(); } catch (e) { toast(e.message, true); console.error(e); } }

function modal(html, onReady) {
  $("#modal-body").innerHTML = html; $("#modal-body").style.width = ""; $("#modal").classList.add("on");
  onReady && onReady($("#modal-body"));
}
function closeModal() { $("#modal").classList.remove("on"); }
$("#modal").addEventListener("mousedown", e => { if (e.target.id === "modal") closeModal(); });
function confirmBox(title, text, okLabel, danger) {
  return new Promise(res => {
    modal(`<h2>${esc(title)}</h2><p class="hint" style="font-size:13px;color:var(--text)">${text}</p>
      <div class="row" style="justify-content:flex-end;margin-top:14px"><button class="btn dim" id="m-no">CANCEL</button>
      <button class="btn solid ${danger ? "red" : ""}" id="m-yes">${esc(okLabel)}</button></div>`, el => {
      $("#m-no", el).onclick = () => { closeModal(); res(false); };
      $("#m-yes", el).onclick = () => { closeModal(); res(true); };
    });
  });
}

// ---------------------------------------------------------------- boot
async function boot() {
  if (!TOKEN) { document.body.innerHTML = '<div class="empty" style="margin-top:20vh"><b>OPEN FROM THE APP</b>Start KC Buddy Builder - this page needs its private link.</div>'; return; }
  S.state = await api("state");
  S.cat = await api("catalog");
  S.rival = await loadImg(`/asset/lilboom_sheet.png?t=${TOKEN}`).catch(() => null);
  await refreshLib();
  const last = localStorage.getItem("kc_buddy");
  if (S.list.length) await openBuddy(S.list.find(x => x.id === last) ? last : S.list[0].id);
  else renderChecks();
  setTab(localStorage.getItem("kc_tab") || "buddy");
  header();
  setInterval(pollJob, 400);
  requestAnimationFrame(drawPreview);
  refreshPorts();
  setInterval(() => { if (S.tab === "flash" && !S.job) refreshPorts(true); }, 4000);
}
function loadImg(src) { return new Promise((res, rej) => { const i = new Image(); i.onload = () => res(i); i.onerror = rej; i.src = src; }); }

function header() {
  const tc = S.state?.toolchain;
  $("#hdr-pio").className = "chip " + (tc?.installed ? "green" : "amber");
  $("#hdr-pio").innerHTML = `<span class="led ${tc?.installed ? "on" : "warn"}"></span><span>${tc?.installed ? "COMPILER READY" : "COMPILER NOT SET UP"}</span>`;
  const p = S.ports.find(x => x.port === S.port);
  $("#hdr-board").className = "chip " + (p ? "" : "dim");
  const who = S.portInfo[S.port]?.name;
  $("#hdr-board").innerHTML = `<span class="led ${p ? "on" : ""}"></span><span>${p ? esc(S.port + (who ? " · " + who : "")) : "NO BOARD"}</span>`;
  $("#hdr-owner").textContent = S.b ? S.b.owner : "";
  $("#hdr-title").textContent = S.b ? S.b.name.toUpperCase() : "BUDDY BUILDER";
  const dot = $(".tab[data-tab=flash] .dot");
  if (S.job?.state === "running" && !dot) $(".tab[data-tab=flash]").insertAdjacentHTML("beforeend", '<span class="dot"></span>');
  if (S.job?.state !== "running" && dot) dot.remove();
}

// ---------------------------------------------------------------- library
async function refreshLib() {
  S.list = await api("buddies");
  $("#lib").innerHTML = S.list.map(x => `
    <div class="panel lib-item ${x.id === S.id ? "on" : ""}" data-id="${x.id}">
      <canvas width="52" height="52" data-thumb="${x.id}"></canvas>
      <div style="min-width:0"><div class="nm">${esc(x.name)}</div>
        <div class="row" style="gap:4px;margin-top:4px"><span class="chip" style="color:${TYPE_COL[x.element] || "#888"}">${esc(TYPE_LBL(x.element))}</span><span class="chip dim">LV${x.level}</span></div></div>
    </div>`).join("") || '<div class="hint" style="padding:8px">Nothing here yet.</div>';
  $$("#lib .lib-item").forEach(el => el.onclick = () => safe(() => openBuddy(el.dataset.id)));
  for (const c of $$("canvas[data-thumb]")) {
    loadImg(`/sprite/${c.dataset.thumb}?t=${TOKEN}&v=${Date.now()}`).then(img => {
      const g = c.getContext("2d"); g.imageSmoothingEnabled = false; g.clearRect(0, 0, 52, 52); g.drawImage(img, 0, 0, 64, 64, -6, -6, 64, 64);
    }).catch(() => {});
  }
}
$("#btn-new").onclick = () => modal(`<h2>NEW BUDDY</h2>
  <label class="f"><span>NAME <em id="nn-c">0/11</em></span><input class="in" id="nn" maxlength="11" placeholder="e.g. Volt Pup" autofocus></label>
  ${S.list.length ? `<label class="f" style="margin-top:10px"><span>START FROM</span><select class="in" id="nf"><option value="">A fresh template</option>${S.list.map(x => `<option value="${x.id}">A copy of ${esc(x.name)}</option>`).join("")}</select></label>` : ""}
  <div class="row" style="justify-content:flex-end;margin-top:14px"><button class="btn dim" id="m-no">CANCEL</button><button class="btn solid" id="m-yes">CREATE</button></div>`, el => {
  const nn = $("#nn", el); nn.focus();
  nn.oninput = () => $("#nn-c", el).textContent = `${nn.value.length}/11`;
  const go = () => safe(async () => {
    const name = nn.value.trim();
    if (!name) return toast("Give it a name.", true);
    const r = await api("buddy_new", { name, copy_from: $("#nf", el)?.value || null });
    closeModal(); await refreshLib(); await openBuddy(r.id); setTab("buddy"); toast("Created " + name);
  });
  $("#m-yes", el).onclick = go; nn.onkeydown = e => e.key === "Enter" && go(); $("#m-no", el).onclick = closeModal;
});

async function openBuddy(id) {
  await flushSave();
  const r = await api("buddy_get", { id });
  S.id = id; S.b = r.buddy; S.check = r.check; localStorage.setItem("kc_buddy", id);
  await reloadSheet();
  $$("#lib .lib-item").forEach(el => el.classList.toggle("on", el.dataset.id === id));
  renderPage(); renderChecks(); header();
}
async function reloadSheet() { S.sheet = S.id ? await loadImg(`/sprite/${S.id}?t=${TOKEN}&v=${Date.now()}`).catch(() => null) : null; }

// ---------------------------------------------------------------- saving
let saveTimer = null, savePending = false;
function changed(rerender) {
  savePending = true; clearTimeout(saveTimer); saveTimer = setTimeout(() => flushSave(), 450);
  header();
  if (rerender) renderPage();
}
async function flushSave() {
  if (!savePending || !S.id) return;
  clearTimeout(saveTimer); savePending = false;
  const id = S.id, before = JSON.stringify([S.b.facing, S.b.accent]);
  await safe(async () => {
    const r = await api("buddy_save", { id, buddy: S.b });
    if (id !== S.id) return;
    S.check = r.check; renderChecks();
    if (S.tab === "buddy") updateBudget();
    if (before !== S._lastLook) { S._lastLook = before; await reloadSheet(); }
    const li = S.list.find(x => x.id === id);
    if (li && (li.name !== S.b.name || li.element !== S.b.element || li.level !== S.b.level)) refreshLib();
  });
}
window.addEventListener("beforeunload", () => { if (savePending) navigator.sendBeacon && flushSave(); });

function renderChecks() {
  const c = S.check;
  if (!c) { $("#checks").innerHTML = '<div class="hint">Make a buddy to see if it\'s ready.</div>'; return; }
  const rows = c.errors.map(e => `<div class="e">${esc(e.msg)}</div>`).concat(c.warnings.map(w => `<div class="w">${esc(w.msg)}</div>`));
  $("#checks").innerHTML = rows.join("") || '<div class="ok">Ready to build. It plays fair with every other buddy.</div>';
  $("#check-panel").className = "panel " + (c.errors.length ? "red" : c.warnings.length ? "amber" : "green");
  $("#check-sum").textContent = c.errors.length ? `${c.errors.length} TO FIX` : c.warnings.length ? `${c.warnings.length} NOTE${c.warnings.length > 1 ? "S" : ""}` : "ALL GOOD";
  const dot = $(".tab[data-tab=buddy] .dot");
  if (c.errors.length && !dot) $(".tab[data-tab=buddy]").insertAdjacentHTML("beforeend", '<span class="dot red"></span>');
  if (!c.errors.length && dot) dot.remove();
}

// ---------------------------------------------------------------- tabs
$$("#tabs .tab").forEach(t => t.onclick = () => setTab(t.dataset.tab));
function setTab(tab) {
  S.tab = tab; localStorage.setItem("kc_tab", tab);
  $$("#tabs .tab").forEach(t => t.classList.toggle("on", t.dataset.tab === tab));
  $("#main").classList.toggle("wide", tab === "code" || tab === "setup" || tab === "bench");
  renderPage();
}
function renderPage() {
  const needsBuddy = ["buddy", "moves", "look", "voice"].includes(S.tab);
  $$(".page").forEach(p => p.classList.remove("on"));
  if (needsBuddy && !S.b) { $("#page-none").classList.add("on"); return; }
  const el = $("#page-" + S.tab); el.classList.add("on");
  ({ buddy: pageBuddy, moves: pageMoves, look: pageLook, voice: pageVoice, flash: pageFlash, bench: pageBench, code: pageCode, setup: pageSetup })[S.tab](el);
}

// ---------------------------------------------------------------- BUDDY page
function pageBuddy(el) {
  const b = S.b, c = S.cat;
  el.innerHTML = `
  <div class="panel cyan"><h2>IDENTITY</h2>
    <div class="grid2">
      <label class="f"><span>NAME <em id="c-name"></em></span><input class="in" data-k="name" maxlength="11" value="${esc(b.name)}"></label>
      <label class="f"><span>OWNER <em>MUST MATCH YOUR HANDHELD</em></span><input class="in" data-k="owner" maxlength="11" value="${esc(b.owner)}"></label>
      <label class="f"><span>SHORT NAME <em>SMALL SCREENS</em></span><input class="in" data-k="short_name" maxlength="23" placeholder="${esc(b.name.split(" ")[0])}" value="${esc(b.short_name)}"></label>
      <label class="f"><span>STARTING LEVEL</span><div class="seg" data-seg="level">${[1, 2, 3, 4, 5].slice(0, c.budget.max_level).map(l => `<button data-v="${l}" class="${b.level == l ? "on" : ""}">LV ${l}</button>`).join("")}</div></label>
    </div>
  </div>
  <div class="panel"><h2>TYPE <span class="sub">DECIDES WHO IT HITS HARD</span></h2>
    <div class="types">${c.elements.map(t => `<div class="type ${b.element === t ? "on" : ""}" style="--c:${TYPE_COL[t] || "#888"}" data-type="${t}"><i></i>${esc(TYPE_LBL(t))}</div>`).join("")}</div>
  </div>
  <div class="panel mag"><h2>STATS <span class="sub" id="pts-lbl"></span></h2>
    <div class="meter" id="meter" style="margin-bottom:12px"></div>
    <div style="display:flex;flex-direction:column;gap:10px">${Object.keys(STAT_LBL).map(k => statRow(k)).join("")}</div>
    <p class="hint" style="margin:10px 0 0">Same strength as the official buddies: 5 HP cost 1 point, every ATK / DEF / SPD point costs 1. Make it tough, fast or a glass cannon - your call.</p>
  </div>
  <div class="panel"><h2>STARTING STANCE <span class="sub">CHANGE IT ANY TIME FROM A HANDHELD</span></h2>
      <div class="seg" data-seg="stance">${c.stances.map(s => `<button data-v="${s}" class="${b.stance === s ? "on" : ""}">${s}</button>`).join("")}</div>
      <p class="hint" style="margin:8px 0 0">AGGRESSIVE fights anything nearby · PASSIVE ignores fights · FRIENDLY & PLAYFUL make friends${c.stances.includes("WILD") ? " · WILD goes exploring: wild creatures find it (timer + your steps)" : ""}.</p></div>
  <div class="grid2">
    <div class="panel green"><h2>TRUST HEAL <span class="sub">SLOT 5 SKILL</span></h2>
      <div class="stat" style="grid-template-columns:1fr 58px"><div class="segbar" style="--c:var(--green)"><div class="fill" style="width:${b.trust_heal * 2}%"></div><input type="range" min="0" max="50" value="${b.trust_heal}" data-k="trust_heal" data-num></div><div class="val">${b.trust_heal}%</div></div>
      <p class="hint" style="margin:8px 0 0">Heals this much of max HP once per fight, after you've built up trust.</p></div>
    <div class="panel"><h2>STAT TOTAL <span class="sub">FIRMWARE LIMIT</span></h2>
      <div class="val" style="font:700 22px var(--pixel)" id="tot-lbl"></div><p class="hint" style="margin:6px 0 0">Other buddies' firewalls reject anything over this.</p></div>
  </div>
  <div class="panel"><h2>HARDWARE <span class="sub">WHAT IT RUNS ON</span></h2>
    <div class="grid3">${c.kits.map(k => `<div class="panel dark kit ${b.kit === k.id ? "on" : ""}" data-kit="${k.id}"><h3>${esc(k.label.toUpperCase())}</h3><div class="hint">${esc(k.about)}</div></div>`).join("")}</div>
    <div class="row" style="margin-top:12px"><span class="hint" style="font-family:var(--pixel);font-size:11px;letter-spacing:1px">USB CONSOLE</span>
      <div class="seg" data-seg="usb" style="width:360px"><button data-v="ttl" class="${b.usb !== "usb" ? "on" : ""}">CH340 / TTL PORT</button><button data-v="usb" class="${b.usb === "usb" ? "on" : ""}">BOARD'S OWN USB</button></div>
      <span class="hint">Which USB-C port you'll read its messages on.</span></div>
  </div>`;
  bindInputs(el);
  $$("[data-type]", el).forEach(t => t.onclick = () => { b.element = t.dataset.type; changed(true); });
  $$("[data-kit]", el).forEach(t => t.onclick = () => { b.kit = t.dataset.kit; changed(true); });
  updateBudget();
}
function statRow(k) {
  const r = S.cat.balance.stats[k], v = S.b[k];
  const pct = Math.max(0, Math.min(100, (v - r.min) / (r.max - r.min) * 100));
  return `<div class="stat"><b style="color:${STAT_COL[k]}">${STAT_LBL[k]}</b>
    <div class="segbar" style="--c:${STAT_COL[k]}"><div class="fill" style="width:${pct}%"></div>
      <input type="range" min="${r.min}" max="${r.max}" step="${k === "hp" ? 5 : 1}" value="${v}" data-k="${k}" data-num data-stat></div>
    <div class="val" style="color:${STAT_COL[k]}">${v}</div></div>`;
}
function points() { const st = S.cat.balance.stats; return Object.keys(st).reduce((a, k) => a + (S.b[k] - st[k].min) / st[k].per_point, 0); }
function updateBudget() {
  const pool = S.cat.balance.pool, p = points();
  const m = $("#meter"); if (!m) return;
  m.innerHTML = Array.from({ length: Math.max(pool, Math.ceil(p)) }, (_, i) => `<i class="${i < Math.min(p, pool) ? "on" : i < p ? "over" : ""}"></i>`).join("");
  $("#pts-lbl").innerHTML = p > pool ? `<span style="color:var(--red)">${p} / ${pool} POINTS - TOO MANY</span>` : `${p} / ${pool} POINTS`;
  const n = $("#c-name"); if (n) n.textContent = `${S.b.name.length}/11`;
  const tl = $("#tot-lbl"); if (tl) { const tot = S.b.hp + S.b.attack + S.b.defense + S.b.speed, lim = S.cat.budget.base + S.b.level * S.cat.budget.per_level;
    tl.innerHTML = `${tot} <span style="font-size:13px;color:var(--dim)">/ ${lim}</span>`; tl.style.color = tot > lim ? "var(--red)" : "var(--green)"; }
}
function bindInputs(el) {
  $$("[data-k]", el).forEach(inp => {
    inp.oninput = () => {
      const k = inp.dataset.k; let v = inp.value;
      if (inp.dataset.num !== undefined) v = +v;
      S.b[k] = v;
      if (inp.type === "range") {
        const bar = inp.closest(".segbar"), lo = +inp.min, hi = +inp.max;
        bar.querySelector(".fill").style.width = Math.max(0, Math.min(100, (v - lo) / (hi - lo) * 100)) + "%";
        inp.closest(".stat").querySelector(".val").textContent = k === "trust_heal" ? v + "%" : v;
      }
      updateBudget(); changed(false);
    };
  });
  $$("[data-seg]", el).forEach(seg => $$("button", seg).forEach(btn => btn.onclick = () => {
    const k = seg.dataset.seg; S.b[k] = k === "level" || k === "facing" ? +btn.dataset.v : btn.dataset.v;
    $$("button", seg).forEach(x => x.classList.toggle("on", x === btn)); changed(k === "facing");
  }));
}

// ---------------------------------------------------------------- MOVES page
const byId = id => S.cat.moves.find(m => m.id === id);
const trustName = () => (S.cat.trust_names || {})[S.b.element] || (S.cat.trust_names || {}).default || "Core_Surge";
const mvName = m => (m.id === "MV_AUTO_TRUST" ? trustName() : m.name).replace(/_/g, " ");
function pageMoves(el) {
  const b = S.b;
  const slot = (i) => {
    const m = byId(b.moves[i]); const trust = i === 4;
    const nm = m ? mvName(m) : "— pick a move —";
    return `<div class="panel slot ${trust ? "trust" : ""} ${S.slotSel === i ? "sel" : ""}" data-slot="${i}">
      <div class="k">${trust ? "SLOT 5 · TRUST SKILL" : "MOVE " + (i + 1)}</div><div class="mv">${esc(nm)}</div>
      ${m ? `<div class="row" style="gap:5px">${m.heal ? `<span class="chip green">HEAL</span>` : `<span class="chip" style="color:${TYPE_COL[m.element]}">${esc(TYPE_LBL(m.element))}</span><span class="chip amber">PWR ${m.power}</span><span class="chip dim">${m.charges < 0 ? "∞ USES" : m.charges + " USES"}</span>`}${m.status !== "none" ? `<span class="chip mag">${m.status.toUpperCase()} ${m.chance}%</span>` : ""}</div>` : ""}
    </div>`;
  };
  const trustSel = S.slotSel === 4;
  let list = S.cat.moves.filter(m => trustSel ? m.trust : !m.trust || (m.heal && m.id !== "MV_AUTO_TRUST" && false));
  if (!trustSel && S.mvFilter === "mine") list = list.filter(m => m.element === b.element || m.element === "NEUTRAL");
  const key = S.mvSort;
  list.sort((a, z) => key === "name" ? a.name.localeCompare(z.name) : key === "type" ? a.element.localeCompare(z.element) || z.power - a.power : z.power - a.power);
  el.innerHTML = `
  <div class="panel mag"><h2>LOADOUT <span class="sub">CLICK A SLOT, THEN A MOVE</span></h2><div class="slots">${[0, 1, 2, 3, 4].map(slot).join("")}</div></div>
  <div class="panel"><h2>${trustSel ? "TRUST SKILLS" : "MOVE LIBRARY"} <span class="sub">${list.length} MOVES</span></h2>
    ${trustSel ? "" : `<div class="row" style="margin-bottom:10px"><div class="seg" id="mvf" style="width:330px"><button data-v="mine" class="${S.mvFilter === "mine" ? "on" : ""}">${b.element === "NEUTRAL" ? "NEUTRAL" : esc(TYPE_LBL(b.element)) + " + NEUTRAL"}</button><button data-v="all" class="${S.mvFilter === "all" ? "on" : ""}">ALL TYPES</button></div>
      <span class="hint">Every buddy picks from the same master list, so all buddies can understand each other's attacks.</span></div>`}
    <div style="max-height:360px;overflow:auto"><table class="mvtable"><thead><tr><th data-sort="name">MOVE</th><th data-sort="type">TYPE</th><th data-sort="power">POWER</th><th>USES</th><th>EFFECT</th></tr></thead><tbody>
    ${list.map(m => `<tr data-mv="${m.id}" class="${b.moves.includes(m.id) ? "used" : ""}"><td><b>${esc(mvName(m))}</b>${m.id === "MV_AUTO_TRUST" ? ' <span class="hint">(its type\'s own heal)</span>' : ""}</td>
      <td><span class="chip" style="color:${TYPE_COL[m.element]}">${esc(TYPE_LBL(m.element))}</span></td>
      <td>${m.heal ? '<span class="chip green">HEAL</span>' : `<span class="pow" style="width:${m.power * 0.9}px"></span> ${m.power}`}</td>
      <td>${m.heal ? "1×/FIGHT" : m.charges < 0 ? "∞" : m.charges}</td><td>${m.status !== "none" ? `${m.status} ${m.chance}%` : '<span class="hint">—</span>'}</td></tr>`).join("")}
    </tbody></table></div></div>`;
  $$("[data-slot]", el).forEach(s => s.onclick = () => { S.slotSel = +s.dataset.slot; renderPage(); });
  $$("#mvf button", el).forEach(x => x.onclick = () => { S.mvFilter = x.dataset.v; renderPage(); });
  $$("th[data-sort]", el).forEach(x => x.onclick = () => { S.mvSort = x.dataset.sort; renderPage(); });
  $$("[data-mv]", el).forEach(r => r.onclick = () => {
    const id = r.dataset.mv, i = S.slotSel;
    const other = b.moves.indexOf(id);
    if (other >= 0 && other !== i && other < 4 && i < 4) [b.moves[other], b.moves[i]] = [b.moves[i], id];   // swap
    else b.moves[i] = id;
    if (i < 4) S.slotSel = Math.min(4, i + 1);
    changed(true);
  });
}

// ---------------------------------------------------------------- LOOK page
function pageLook(el) {
  const b = S.b, c = S.cat;
  const face = (k, lbl) => `<label class="f"><span>${lbl}</span><select class="in" data-face="${k}">${c.expressions.map(x => `<option ${b.faces[k] === x ? "selected" : ""} value="${x}">${x.replace("EYE_", "").replace(/_/g, " ")}</option>`).join("")}</select></label>`;
  el.innerHTML = `
  <div class="panel cyan"><h2>SPRITE <span class="sub">64×64 · 32 FRAMES · 63 COLOURS</span></h2>
    <div class="grid2">
      <div class="drop" id="drop1"><b>DROP ONE DRAWING</b><span class="hint">PNG / GIF / JPG of your creature - we animate it for you (idle, attack, hurt, KO...). Transparent background works best.</span></div>
      <div class="drop" id="drop2"><b>DROP A FULL SHEET</b><span class="hint">Advanced: 2048×64 PNG, 32 hand-drawn frames in a row (same layout as the official buddies).</span></div>
    </div>
    <canvas class="sheet" id="sheetview" width="2048" height="64" style="margin-top:12px"></canvas>
    <div class="row" style="margin-top:6px">${ANIMS.map(a => `<span class="hint" style="font-size:11px">${a[1]}-${a[1] + a[2] - 1} ${a[0]}</span>`).join(" · ")}</div>
  </div>
  <div class="grid2">
    <div class="panel"><h2>FACING</h2><div class="seg" data-seg="facing"><button data-v="1" class="${b.facing >= 0 ? "on" : ""}">FACES RIGHT ▶</button><button data-v="-1" class="${b.facing < 0 ? "on" : ""}">◀ FACES LEFT</button></div>
      <p class="hint" style="margin:8px 0 0">Which way your drawing looks. Handhelds flip it so it always faces its rival.</p></div>
    <div class="panel"><h2>ACCENT COLOUR</h2><div class="swatches">${ACCENTS.map(a => `<div class="swatch ${b.accent === a ? "on" : ""}" style="background:${a}" data-acc="${a}"></div>`).join("")}</div>
      <p class="hint" style="margin:8px 0 0">Its colour on the radar, battle sparks and victory sparkles.</p></div>
  </div>
  <div class="panel"><h2>FACE EXPRESSIONS <span class="sub">${b.kit === "core" ? "SCREENLESS: SHOWN IN HANDHELD LOGS" : "ON ITS OWN FACE"}</span></h2>
    <div class="grid2">${face("home", "RESTING")}${face("combat", "IN A FIGHT")}${face("hurt", "HURT")}${face("ko", "KNOCKED OUT")}${face("AGGRESSIVE", "AGGRESSIVE STANCE")}${face("FRIENDLY", "FRIENDLY STANCE")}${face("PASSIVE", "PASSIVE STANCE")}${face("PLAYFUL", "PLAYFUL STANCE")}${c.stances.includes("WILD") ? face("WILD", "WILD STANCE") : ""}</div>
    <label class="f" style="margin-top:10px"><span>EMOJI <em>SHOWN BEFORE ITS RADIO CHATTER</em></span><input class="in" data-k="emoji" maxlength="4" value="${esc(b.emoji)}" placeholder="⚡" style="width:120px"></label>
  </div>`;
  bindInputs(el);
  $$("[data-face]", el).forEach(s => s.onchange = () => { b.faces[s.dataset.face] = s.value; changed(false); });
  $$("[data-acc]", el).forEach(s => s.onclick = () => { b.accent = s.dataset.acc; changed(true); });
  for (const [id, mode] of [["drop1", "single"], ["drop2", "sheet"]]) {
    const d = $("#" + id, el);
    d.onclick = () => { const f = $("#file"); f.value = ""; f.onchange = () => f.files[0] && importSprite(f.files[0], mode); f.click(); };
    d.ondragover = e => { e.preventDefault(); d.classList.add("over"); };
    d.ondragleave = () => d.classList.remove("over");
    d.ondrop = e => { e.preventDefault(); d.classList.remove("over"); e.dataTransfer.files[0] && importSprite(e.dataTransfer.files[0], mode); };
  }
  drawSheet();
}
function drawSheet() {
  const c = $("#sheetview"); if (!c) return;
  const g = c.getContext("2d"); g.imageSmoothingEnabled = false; g.fillStyle = "#081020"; g.fillRect(0, 0, 2048, 64);
  for (let i = 1; i < 32; i++) { g.fillStyle = [8, 12, 18, 20, 23, 26, 30].includes(i) ? "#29448b" : "#101c39"; g.fillRect(i * 64, 0, 1, 64); }
  if (S.sheet) g.drawImage(S.sheet, 0, 0);
}
function importSprite(file, mode) {
  if (file.size > 12e6) return toast("That picture is too big (12 MB max).", true);
  const rd = new FileReader();
  rd.onload = () => safe(async () => {
    await flushSave();
    const up = await api("sprite_upload", { data: rd.result });
    if (mode === "sheet") {
      const r = await api("sprite_import", { id: S.id, key: up.key, mode });
      await reloadSheet(); drawSheet(); refreshLib(); toast(`Sprite sheet imported · ${r.colours} colours`); return;
    }
    cropDialog(rd.result, up);
  });
  rd.readAsDataURL(file);
}
// Crop + background dialog: drag a box around the creature, preview the 64x64 result.
function cropDialog(src, up) {
  modal(`<h2>FRAME YOUR CREATURE <span class="sub">${up.w}×${up.h}</span></h2>
    <div class="row" style="align-items:flex-start;flex-wrap:nowrap;gap:14px">
      <div style="position:relative;width:300px;height:300px;background:var(--bg);border:1px solid var(--line);flex:none" id="cbox">
        <img id="cimg" src="${src}" style="position:absolute;max-width:300px;max-height:300px;left:50%;top:50%;transform:translate(-50%,-50%);user-select:none;-webkit-user-drag:none">
        <div id="csel" style="position:absolute;border:1px dashed var(--cyan);box-shadow:0 0 0 9999px #05091699;pointer-events:none"></div></div>
      <div style="display:flex;flex-direction:column;gap:10px;flex:1">
        <div class="screen" style="width:132px;height:132px;background-size:12px 12px"><img id="cprev" style="width:128px;height:128px;image-rendering:pixelated;margin:2px"></div>
        <label class="f"><span>BACKGROUND</span><div class="seg" id="cbg"><button data-v="auto" class="on">AUTO</button><button data-v="remove">REMOVE</button><button data-v="keep">KEEP</button></div></label>
        <p class="hint" style="margin:0">Drag a box around just the creature. AUTO keeps a see-through PNG as it is and clears plain backgrounds.</p>
      </div></div>
    <div class="row" style="justify-content:flex-end;margin-top:14px"><button class="btn dim" id="m-no">CANCEL</button><button class="btn dim" id="c-all">WHOLE PICTURE</button><button class="btn solid" id="m-yes">USE THIS</button></div>`, el => {
    el.style.width = "640px";
    const img = $("#cimg", el), box = $("#cbox", el), sel = $("#csel", el);
    let crop = null, bg = "auto", drag = null, timer = null;
    const geo = () => { const r = img.getBoundingClientRect(), b = box.getBoundingClientRect(); return { ox: r.left - b.left, oy: r.top - b.top, k: r.width / up.w, w: r.width, h: r.height }; };
    const show = () => { const g = geo(), c = crop || [0, 0, up.w, up.h];
      Object.assign(sel.style, { left: g.ox + c[0] * g.k + "px", top: g.oy + c[1] * g.k + "px", width: c[2] * g.k + "px", height: c[3] * g.k + "px" }); };
    const preview = () => { clearTimeout(timer); timer = setTimeout(() => safe(async () => { $("#cprev", el).src = (await api("sprite_preview", { key: up.key, crop, bg })).png; }), 150); };
    img.onload = () => { show(); preview(); }; if (img.complete) { show(); preview(); }
    box.onmousedown = e => { const g = geo(), b = box.getBoundingClientRect(); drag = { x: (e.clientX - b.left - g.ox) / g.k, y: (e.clientY - b.top - g.oy) / g.k }; e.preventDefault(); };
    const move = e => { if (!drag) return; const g = geo(), b = box.getBoundingClientRect();
      const x = Math.max(0, Math.min(up.w, (e.clientX - b.left - g.ox) / g.k)), y = Math.max(0, Math.min(up.h, (e.clientY - b.top - g.oy) / g.k));
      crop = [Math.min(x, drag.x), Math.min(y, drag.y), Math.abs(x - drag.x), Math.abs(y - drag.y)]; show(); };
    const upH = () => { if (!drag) return; drag = null; if (crop && (crop[2] < 8 || crop[3] < 8)) crop = null; show(); preview(); };
    window.addEventListener("mousemove", move); window.addEventListener("mouseup", upH);
    const done = () => { window.removeEventListener("mousemove", move); window.removeEventListener("mouseup", upH); closeModal(); };
    $$("#cbg button", el).forEach(x => x.onclick = () => { bg = x.dataset.v; $$("#cbg button", el).forEach(y => y.classList.toggle("on", y === x)); preview(); });
    $("#c-all", el).onclick = () => { crop = null; show(); preview(); };
    $("#m-no", el).onclick = done;
    $("#m-yes", el).onclick = () => safe(async () => {
      const r = await api("sprite_import", { id: S.id, key: up.key, mode: "single", crop, bg });
      done(); await reloadSheet(); drawSheet(); refreshLib(); toast(`Sprite animated · ${r.colours} colours`);
    });
  });
}

// ---------------------------------------------------------------- VOICE page
function pageVoice(el) {
  const b = S.b, L = S.cat.limits;
  const lines = (k, title, sub, max, ph, need) => `<div class="panel"><h2>${title} <span class="sub">${sub}</span></h2>
    <div style="display:flex;flex-direction:column;gap:6px" data-list="${k}" data-max="${max}" data-need="${need}">
      ${(b[k] || []).map((t, i) => lineRow(k, i, t, max, need)).join("")}</div>
    <div class="row" style="margin-top:8px"><button class="btn small" data-add="${k}" ${(b[k] || []).length >= 8 ? "disabled" : ""}>+ ADD LINE</button><span class="hint">${ph}</span></div></div>`;
  el.innerHTML = `
  ${lines("ping_texts", "RADIO CHATTER", "SENT TO HANDHELDS WHILE IDLE", L.ping, "Use {name} for its name.", "{name}")}
  ${lines("attack_texts", "ATTACK LINES", "WHEN IT FIRES A MOVE", L.attack, "Use {name} and {move}.", "{name}|{move}")}
  ${lines("quotes", "QUOTES", "ON SCREENS THAT SHOW TEXT", L.quote, "Short and sweet.", "")}
  <div class="panel mag"><h2>REACTIONS <span class="sub">WHAT IT SAYS WHEN...</span></h2><div class="grid2">
    ${[["KC_EVT_CHALLENGER", "A FIGHT STARTS"], ["KC_EVT_VICTORY", "IT WINS"], ["KC_EVT_DEFEAT", "IT LOSES"], ["KC_EVT_LEVEL_UP", "IT LEVELS UP"], ["KC_EVT_TRUST_HEAL", "IT USES TRUST HEAL"], ["KC_EVT_RECOVERED", "IT'S HEALED UP"]].map(([ev, lbl]) =>
      `<label class="f"><span>${lbl} <em data-cnt="${ev}">${((b.reactions || {})[ev] || "").length}/${L.speech}</em></span><input class="in" data-react="${ev}" maxlength="${L.speech}" value="${esc((b.reactions || {})[ev] || "")}" placeholder="(default line)"></label>`).join("")}</div></div>
  <div class="panel"><h2>IDLE SOUNDS <span class="sub">PLAYED WITH ITS CHATTER (BUZZER)</span></h2>
    <div class="row" style="gap:6px">${S.cat.sounds.filter(s => s !== "SFX_NONE").map(s => `<label class="check chip ${b.idle_sounds.includes(s) ? "" : "dim"}" style="height:26px"><input type="checkbox" data-snd="${s}" ${b.idle_sounds.includes(s) ? "checked" : ""}>${s.replace("SFX_", "").replace(/_/g, " ")}</label>`).join("")}</div>
    <p class="hint" style="margin:8px 0 0">Pick none for a quiet buddy. Long sounds briefly pause its face animation.</p></div>`;
  $$("[data-list]", el).forEach(list => bindLines(list));
  $$("[data-add]", el).forEach(btn => btn.onclick = () => { (b[btn.dataset.add] = b[btn.dataset.add] || []).push(""); changed(true); });
  $$("[data-react]", el).forEach(i => i.oninput = () => { b.reactions = b.reactions || {}; b.reactions[i.dataset.react] = i.value; $(`[data-cnt=${i.dataset.react}]`, el).textContent = `${i.value.length}/${L.speech}`; changed(false); });
  $$("[data-snd]", el).forEach(i => i.onchange = () => { const s = i.dataset.snd; b.idle_sounds = b.idle_sounds.filter(x => x !== s); if (i.checked) b.idle_sounds.push(s); i.closest("label").classList.toggle("dim", !i.checked); changed(false); });
}
function lineRow(k, i, t, max, need) {
  return `<div class="row" style="flex-wrap:nowrap"><input class="in" data-line="${i}" maxlength="${max}" value="${esc(t)}"><em class="hint" style="width:52px;text-align:right;font-style:normal" data-c>${t.length}/${max}</em><button class="btn small red" data-del="${i}" title="Remove">✕</button></div>`;
}
function bindLines(list) {
  const k = list.dataset.list, max = +list.dataset.max, need = list.dataset.need ? list.dataset.need.split("|") : [];
  $$("[data-line]", list).forEach(inp => {
    const check = () => {
      const v = inp.value, bad = need.some(n => v.split(n).length !== 2) || v.includes("%");
      inp.classList.toggle("bad", bad && v.length > 0); inp.nextElementSibling.textContent = `${v.length}/${max}`;
    };
    check();
    inp.oninput = () => { S.b[k][+inp.dataset.line] = inp.value; check(); changed(false); };
  });
  $$("[data-del]", list).forEach(btn => btn.onclick = () => { S.b[k].splice(+btn.dataset.del, 1); changed(true); });
}

// ---------------------------------------------------------------- FLASH page
async function refreshPorts(quiet) {
  const ports = await (quiet ? api("ports").catch(() => null) : safe(() => api("ports")));
  if (!ports) return;
  const sig = JSON.stringify(ports);
  if (sig === S._portSig) return;
  S._portSig = sig; S.ports = ports;
  if (S.port && !ports.find(p => p.port === S.port)) S.port = "";
  if (!S.port && ports.length === 1) S.port = ports[0].port;
  header();
  if (S.tab === "flash") renderPorts();
}
function pageFlash(el) {
  const tc = S.state.toolchain, b = S.b, ok = S.check && S.check.ok;
  el.innerHTML = `
  <div class="panel cyan"><h2>BUILD + FLASH ${b ? `<span class="sub">${esc(b.name.toUpperCase())}</span>` : ""}</h2>
    <div class="steps">
      <div class="stepn ${tc.installed ? "done" : "now"}">1</div>
      <div><b style="font-family:var(--pixel);letter-spacing:1px">COMPILER</b>
        <div class="hint">${tc.installed ? `Ready (${esc(tc.where === "private" ? "installed by this app" : tc.where === "platformio-ide" ? "your PlatformIO" : tc.path)}).` + (tc.first_build_done ? "" : " The first build downloads the ESP32 tools (~1 GB, one time).") : "One-time download (~100 MB now, ~1 GB more on the first build). Needs internet."}</div>
        ${tc.installed ? "" : `<button class="btn amber" id="btn-install" style="margin-top:8px">SET UP THE COMPILER</button>`}</div>
      <div class="stepn ${S.port ? "done" : tc.installed ? "now" : ""}">2</div>
      <div><div class="row"><b style="font-family:var(--pixel);letter-spacing:1px">PICK THE BOARD</b><span class="spacer"></span><button class="btn small" id="btn-ports">↻ RESCAN</button></div>
        <div class="ports" id="ports" style="margin-top:8px"></div></div>
      <div class="stepn ${S.port && ok ? "now" : ""}">3</div>
      <div><b style="font-family:var(--pixel);letter-spacing:1px">GO</b>
        <div class="row" style="margin-top:8px">
          <label class="check"><input type="checkbox" id="chk-backup" ${localStorage.getItem("kc_backup") !== "0" ? "checked" : ""}> Back up the board first <span class="hint">(recommended the first time - lets you put it back exactly)</span></label></div>
        <div class="row" style="margin-top:10px">
          <button class="btn big solid" id="btn-flash" ${!b || !ok || !S.port || !tc.installed ? "disabled" : ""}>⚡ FLASH ${b ? esc(b.name.toUpperCase()) : ""}</button>
          <button class="btn" id="btn-build" ${!b || !ok || !tc.installed ? "disabled" : ""}>BUILD ONLY</button>
          <span class="hint">${!b ? "Make a buddy first." : !ok ? "Fix the items in CHECK first." : !tc.installed ? "Set up the compiler first." : !S.port ? "Plug in the board and pick it." : ""}</span></div>
      </div>
    </div>
  </div>
  <div class="panel" id="job-panel"><h2>OUTPUT <span class="sub" id="job-title">NOTHING RUNNING</span></h2>
    <div class="prog" id="job-prog" style="margin-bottom:8px"><div style="width:0"></div></div>
    <div class="console" id="console"></div>
    <div class="row" style="margin-top:8px"><button class="btn small red" id="btn-cancel" disabled>STOP</button><span class="spacer"></span>
      <input class="in" id="mon-in" placeholder="type a command for the buddy (e.g. status, help)" style="width:300px;display:none"><button class="btn small" id="btn-mon">SERIAL MONITOR</button></div>
  </div>
  <div class="panel amber"><h2>BACKUPS + OFFICIAL FIRMWARE</h2>
    <div class="row"><button class="btn small amber" id="btn-backup">BACK UP SELECTED BOARD</button>
      <select class="in" id="off-env" style="width:220px"></select><button class="btn small" id="btn-official">FLASH OFFICIAL FIRMWARE</button></div>
    <table class="tbl" style="margin-top:10px"><thead><tr><th>BOARD</th><th>WHEN</th><th>NOTE</th><th>SIZE</th><th></th></tr></thead><tbody id="backups"></tbody></table>
  </div>`;
  $("#btn-install", el) && ($("#btn-install", el).onclick = () => safe(async () => { startJob(await api("install_toolchain")); }));
  $("#btn-ports", el).onclick = () => { S._portSig = ""; refreshPorts(); };
  $("#chk-backup", el).onchange = e => localStorage.setItem("kc_backup", e.target.checked ? "1" : "0");
  $("#btn-flash", el).onclick = () => safe(async () => {
    await flushSave();
    const who = S.portInfo[S.port];
    if (who?.found && who.type === "buddy" && !$("#chk-backup").checked) {
      if (!await confirmBox("REPLACE " + who.name.toUpperCase() + "?", `<b>${esc(S.port)}</b> is running <b>${esc(who.name)}</b> (owner ${esc(who.owner)}). Flashing replaces it. Without a backup you'd need its original firmware to get it back.`, "FLASH ANYWAY", true)) return;
    }
    startJob(await api("build", { id: S.id, port: S.port, upload: true, backup: $("#chk-backup").checked }));
  });
  $("#btn-build", el).onclick = () => safe(async () => { await flushSave(); startJob(await api("build", { id: S.id, upload: false })); });
  $("#btn-cancel", el).onclick = () => S.job && api("job_cancel", { id: S.job.id });
  $("#btn-mon", el).onclick = () => safe(async () => {
    if (S.job?.kind === "monitor" && S.job.state === "running") { await api("job_cancel", { id: S.job.id }); return; }
    if (!S.port) return toast("Pick a board first.", true);
    startJob(await api("monitor_start", { port: S.port }));
  });
  $("#mon-in", el).onkeydown = e => { if (e.key === "Enter" && S.job) { api("monitor_send", { id: S.job.id, text: e.target.value }); e.target.value = ""; } };
  $("#btn-backup", el).onclick = () => safe(async () => { if (!S.port) return toast("Pick a board first.", true); startJob(await api("backup", { port: S.port, label: S.portInfo[S.port]?.name || "" })); });
  $("#btn-official", el).onclick = () => safe(async () => {
    const env = $("#off-env").value; if (!S.port) return toast("Pick a board first.", true);
    if (!await confirmBox("FLASH " + env.toUpperCase() + "?", `This puts the official <b>${esc(env)}</b> firmware on <b>${esc(S.port)}</b>.`, "FLASH")) return;
    startJob(await api("flash_official", { env, port: S.port, backup: $("#chk-backup").checked }));
  });
  api("envs").then(envs => { const s = $("#off-env"); if (s) s.innerHTML = envs.filter(e => !e.startsWith("my_buddy")).map(e => `<option>${e}</option>`).join(""); });
  renderBackups(); renderPorts(); renderJob(true);
}
function renderPorts() {
  const el = $("#ports"); if (!el) return;
  el.innerHTML = S.ports.length ? S.ports.map(p => {
    const who = S.portInfo[p.port];
    const tag = who ? (who.found ? `<span class="chip ${who.type === "buddy" ? "mag" : ""}">${esc(who.name)}${who.owner ? " · " + esc(who.owner) : ""}</span>` : `<span class="chip dim">NO ANSWER</span>`) : `<button class="btn small dim" data-ident="${p.port}">WHO'S THIS?</button>`;
    return `<div class="port ${S.port === p.port ? "on" : ""}" data-port="${p.port}"><span class="radio"></span><span class="p">${esc(p.port)}</span>
      <span class="hint">${esc(p.chip || p.desc)}${p.busy ? ` · <span style="color:var(--amber)">${esc(p.busy)}</span>` : ""}</span>${tag}</div>`;
  }).join("") : '<div class="hint">No boards found. Plug one in with a data USB cable (some cables only charge).</div>';
  $$("[data-port]", el).forEach(r => r.onclick = e => {
    if (e.target.dataset.ident) return;
    S.port = r.dataset.port; localStorage.setItem("kc_port", S.port); header(); renderPage();
    if (!S.portInfo[S.port]) identify(S.port);
  });
  $$("[data-ident]", el).forEach(b => b.onclick = () => identify(b.dataset.ident));
}
async function identify(port) {
  const r = await safe(() => api("identify", { port }));
  if (r) { S.portInfo[port] = r; if (!r.found && r.hint) toast(r.hint); renderPorts(); header(); }
}
async function renderBackups() {
  const rows = await api("backups").catch(() => []);
  const el = $("#backups"); if (!el) return;
  el.innerHTML = rows.length ? rows.map(r => `<tr><td>${esc(r.mac || "?")}</td><td>${esc(r.when || "")}</td><td>${esc(r.label || "")}</td><td>${Math.round(r.bytes / 1048576)} MB</td>
    <td><button class="btn small amber" data-restore="${esc(r.file)}">RESTORE TO ${esc(S.port || "…")}</button></td></tr>`).join("") : '<tr><td colspan="5" class="hint">No backups yet.</td></tr>';
  $$("[data-restore]", el).forEach(b => b.onclick = () => safe(async () => {
    if (!S.port) return toast("Pick a board first.", true);
    if (!await confirmBox("RESTORE BACKUP?", `Write <b>${esc(b.dataset.restore)}</b> onto <b>${esc(S.port)}</b>? Everything on that board is replaced.`, "RESTORE", true)) return;
    startJob(await api("restore", { port: S.port, file: b.dataset.restore }));
  }));
}

// ---------------------------------------------------------------- jobs
function startJob(view) { S.job = view; S.jobSince = 0; S.jobLines = []; if (!["flash", "code", "bench"].includes(S.tab)) setTab("flash"); renderJob(true); header(); }
async function pollJob() {
  if (!S.job || S.job.state !== "running" || S._polling) return;
  S._polling = true;
  try {
    const v = await api("job", { id: S.job.id, since: S.jobSince });
    S.jobLines = (S.jobLines || []).concat(v.lines); if (S.jobLines.length > 4000) S.jobLines = S.jobLines.slice(-3000);
    S.jobSince = v.next; S.job = v; renderJob(false, v.lines);
    if (v.state !== "running") {
      header();
      if (v.kind === "install") { S.state = await api("state"); header(); if (S.tab === "flash") renderPage(); }
      if (v.kind === "backup" || v.kind === "build") renderBackups();
      if (v.state === "done" && v.kind === "build") { toast("✔ " + v.title.replace(/^Flashing/, "Flashed").replace(/^Building/, "Built")); delete S.portInfo[S.port]; }
      if (v.state === "failed") toast(((v.result || {}).hints || [])[0] || v.title + " failed - see OUTPUT.", true);
      if (S.tab === "flash") renderPage();
    }
  } catch (e) { /* server busy; retry */ }
  S._polling = false;
}
function lineClass(l) { return /^(✔|SUCCESS|Hash of data verified)|\[SUCCESS\]/.test(l) ? "ok" : /(✖|ERROR|error:|FAILED|Error \d|fatal)/i.test(l) ? "err" : /^──/.test(l) ? "step" : /^> /.test(l) ? "cmd" : ""; }
function renderJob(full, add) {
  const con = $("#console"); if (!con) return;
  const j = S.job;
  $("#job-title").textContent = j ? `${j.title.toUpperCase()} · ${j.state.toUpperCase()}${j.elapsed ? " · " + Math.round(j.elapsed) + "S" : ""}` : "NOTHING RUNNING";
  const p = $("#job-prog"); p.classList.toggle("indet", !!j && j.state === "running" && j.progress == null);
  p.firstElementChild.style.width = j ? (j.state === "done" ? 100 : j.progress || 0) + "%" : "0";
  $("#btn-cancel").disabled = !j || j.state !== "running";
  const mon = j && j.kind === "monitor" && j.state === "running";
  if ($("#mon-in")) { $("#mon-in").style.display = mon ? "" : "none"; $("#btn-mon").textContent = mon ? "STOP MONITOR" : "SERIAL MONITOR"; }
  const atBottom = con.scrollTop + con.clientHeight >= con.scrollHeight - 30;
  const lines = full ? (S.jobLines || []) : (add || []);
  if (full) con.innerHTML = "";
  if (lines.length) con.insertAdjacentHTML("beforeend", lines.map(l => `<div class="${lineClass(l)}">${esc(l)}</div>`).join(""));
  while (con.childElementCount > 3000) con.firstElementChild.remove();
  if (full && j && j.state !== "running" && j.result?.hints?.length) con.insertAdjacentHTML("beforeend", j.result.hints.map(h => `<div class="err">✖ ${esc(h)}</div>`).join(""));
  if (atBottom || full) con.scrollTop = con.scrollHeight;
}

// ---------------------------------------------------------------- BENCH page (test + debug)
// Log every plugged-in board to a file, mark moments, send console commands to one board or
// all of them, flash while logging, then scan the logs for the bugs a player would notice.
const QA_COL = { PASS: "green", QUIET: "dim", WARN: "amber", FAIL: "red", INFO: "dim" };
function benchState() { return S.bench || (S.bench = { boards: [], sel: localStorage.getItem("kc_bench_sel") || "", seen: {}, lines: [], filter: "", qa: null, lastMark: "" }); }
function pageBench(el) {
  const B = benchState();
  el.innerHTML = `
  <div class="panel cyan"><h2>BENCH <span class="sub">LOG EVERY BOARD · MARK · SCAN FOR BUGS</span></h2>
    <div class="row" style="flex-wrap:wrap;gap:8px">
      <button class="btn solid" id="bn-all">▶ LOG ALL BOARDS</button><button class="btn small red" id="bn-stop">■ STOP ALL</button><button class="btn small dim" id="bn-folder">LOG FOLDER</button>
</div>
    <div class="row" style="margin-top:8px;gap:8px"><span class="hint">Test</span>
      <input class="in" id="bn-mark" placeholder="mark name (e.g. WILD TEST)" style="flex:1"><button class="btn small amber" id="bn-markb">⚑ MARK</button>
      <span class="hint">then scan</span><select class="in" id="bn-win" style="width:170px"><option value="mark">since last mark</option><option value="15">last 15 min</option><option value="60">last 60 min</option><option value="1440">last 24 h</option></select>
      <button class="btn small solid" id="bn-qa">⚕ SCAN FOR BUGS</button></div>
    <div class="row" style="margin-top:8px;gap:8px"><span class="hint">Send to</span><select class="in" id="bn-to" style="width:200px"></select>
      <input class="in" id="bn-cmd" placeholder="console command (status, help, wild, stance wild ...)" style="flex:1"><button class="btn small" id="bn-send">SEND</button></div>
    <div class="benchgrid" id="bn-boards" style="margin-top:10px"></div>
  </div>
  <div class="grid2" style="grid-template-columns:3fr 2fr;align-items:start">
    <div class="panel"><h2 id="bn-ltitle">LIVE LOG <span class="sub">PICK A BOARD</span></h2>
      <div class="row" style="margin-bottom:6px"><input class="in" id="bn-filter" placeholder="filter (e.g. WILD, error, HP)" style="flex:1" value="${esc(B.filter)}"><label class="check"><input type="checkbox" id="bn-follow" checked> follow</label></div>
      <div class="console" id="bn-log" style="height:340px"></div></div>
    <div>
      <div class="panel" id="bn-qa-panel" style="margin-bottom:12px"><h2>BUG SCAN <span class="sub" id="bn-qa-sum">NOT RUN YET</span></h2><div id="bn-qa-out" class="hint">Log your boards, play for a while (or mark a test and let it run), then press SCAN FOR BUGS. It flags crashes, unexpected reboots, failed flashes, stuck HP, frozen loops, error spam, repeating sounds, lost partners and wild fights that never end.</div></div>
      <div class="panel" id="job-panel"><h2>FLASH OUTPUT <span class="sub" id="job-title">NOTHING RUNNING</span></h2>
        <div class="prog" id="job-prog" style="margin-bottom:8px"><div style="width:0"></div></div>
        <div class="console" id="console" style="height:150px"></div>
        <div class="row" style="margin-top:8px"><button class="btn small red" id="btn-cancel" disabled>STOP</button></div></div>
    </div>
  </div>
  <div class="panel mag"><h2>TEST SCRIPT <span class="sub" id="sc-state">IDLE</span></h2>
    <div class="grid2" style="grid-template-columns:2fr 3fr;align-items:start">
      <div><textarea class="in" id="sc-text" spellcheck="false" style="height:190px;font:12px var(--mono);resize:vertical">${esc(localStorage.getItem("kc_script") || SCRIPT_EXAMPLE)}</textarea>
        <div class="row" style="margin-top:8px"><button class="btn small solid" id="sc-run">▶ RUN SCRIPT</button><button class="btn small red" id="sc-stop">■ STOP</button></div>
        <div class="hint" style="margin-top:8px;font:11px/1.6 var(--mono)">!log all · !unlog all · !mark NAME · !wait SECONDS · !flash BOARD ENV [backup] · !flashbuddy BOARD BUDDY · !build ENV · !qa since NAME | !qa MINUTES · !project FOLDER|bundled · BOARD: command · all: command<br>Scripts can also be dropped as .txt files into Documents\\KC Buddy Builder\\bench\\inbox</div></div>
      <div class="console" id="sc-out" style="height:226px"></div></div></div>`;
  $("#bn-all", el).onclick = () => safe(async () => { toast("Asking each board who it is..."); const r = await api("bench_start_all"); toast(r.started.length ? "Logging " + r.started.join(", ") : "Already logging everything"); benchPoll(true); });
  $("#bn-stop", el).onclick = () => safe(async () => { await api("bench_stop", {}); benchPoll(true); });
  const doMark = () => safe(async () => { const r = await api("bench_mark", { name: $("#bn-mark").value }); B.lastMark = r.mark; $("#bn-mark").value = ""; toast(`⚑ ${r.mark} (${r.boards} boards)`); });
  $("#bn-markb", el).onclick = doMark; $("#bn-mark", el).onkeydown = e => { if (e.key === "Enter") doMark(); };
  $("#bn-qa", el).onclick = () => safe(async () => {
    const w = $("#bn-win").value;
    if (w === "mark" && !B.lastMark) return toast("No mark yet this session - press MARK first, or pick a time window.", true);
    B.qa = await api("bench_qa", w === "mark" ? { since: B.lastMark } : { minutes: +w }); renderBenchQa();
  });
  $("#bn-folder", el).onclick = () => safe(async () => { const r = await api("bench_folder"); toast(r.dir); });
  const doSend = () => safe(async () => { const to = $("#bn-to").value, text = $("#bn-cmd").value; const r = await api("bench_send", { port: to, text }); $("#bn-cmd").value = ""; if (to === "*") toast(`Sent to ${r.sent} boards`); });
  $("#bn-send", el).onclick = doSend; $("#bn-cmd", el).onkeydown = e => { if (e.key === "Enter") doSend(); };
  $("#bn-filter", el).oninput = e => { B.filter = e.target.value; renderBenchLog(true); };
  $("#btn-cancel", el).onclick = () => S.job && api("job_cancel", { id: S.job.id });
  $("#sc-text", el).oninput = e => { try { localStorage.setItem("kc_script", e.target.value); } catch (x) {} };
  $("#sc-run", el).onclick = () => safe(async () => { await api("script_run", { text: $("#sc-text").value }); toast("Script queued"); benchPoll(true); });
  $("#sc-stop", el).onclick = () => safe(async () => { await api("script_stop"); toast("Stopping the script"); });
  B.scSeen = 0; $("#sc-out", el).innerHTML = "";
  renderBenchBoards(); renderBenchLog(true); renderBenchQa(); renderJob(true);
  api("envs").then(envs => { S.envs = envs.filter(e => !e.startsWith("my_buddy")); renderBenchBoards(true); }).catch(() => {});
  benchPoll(true);
}
async function benchPoll(force) {
  if (S.tab !== "bench" || (S._bpoll && !force)) return;
  S._bpoll = true;
  const B = benchState();
  try {
    const since = {}; if (B.sel) since[B.sel] = B.seen[B.sel] || 0;
    const [st, ports, sc] = await Promise.all([api("bench_status", { since }), api("ports").catch(() => S.ports), api("script_status", { since: B.scSeen || 0 }).catch(() => null)]);
    if (sc) renderScript(sc);
    S.ports = ports || S.ports;
    B.boards = st.boards; B.dir = st.dir;
    if (!B.sel || !B.boards.find(b => b.port === B.sel)) { if (B.boards.length) { B.sel = B.boards[0].port; B.seen = {}; B.lines = []; } }
    const cur = B.boards.find(b => b.port === B.sel);
    if (cur && cur.tail.length) { B.lines = B.lines.concat(cur.tail.map(t => t[1])); if (B.lines.length > 3000) B.lines = B.lines.slice(-2000); B.seen[B.sel] = cur.tail[cur.tail.length - 1][0]; renderBenchLog(false, cur.tail.map(t => t[1])); }
    renderBenchBoards();
  } catch (e) { /* keep polling */ }
  S._bpoll = false;
}
setInterval(() => benchPoll(), 1000);
const SCRIPT_EXAMPLE = `# A test script: one step per line (the steps are listed below)
!log all
!mark MY TEST
all: status
!wait 60
!qa since MY TEST`;
function renderScript(sc) {
  const B = benchState(), out = $("#sc-out"); if (!out) return;
  $("#sc-state").textContent = sc.running ? `RUNNING ${sc.running.toUpperCase()} · STEP ${sc.line}/${sc.total}` + (sc.queued.length ? ` · ${sc.queued.length} QUEUED` : "") : "IDLE";
  if (sc.out.length) {
    out.insertAdjacentHTML("beforeend", sc.out.map(o => `<div class="${/FAILED|ERROR|unknown|no board/.test(o[1]) ? "err" : /^\[[\d:]+\] =====/.test(o[1]) ? "step" : /OK in|PASS/.test(o[1]) ? "ok" : /\] > /.test(o[1]) ? "cmd" : ""}">${esc(o[1])}</div>`).join(""));
    B.scSeen = sc.out[sc.out.length - 1][0];
    while (out.childElementCount > 1500) out.firstElementChild.remove();
    out.scrollTop = out.scrollHeight;
  }
}
function renderBenchBoards(force) {
  const B = benchState(), el = $("#bn-boards"); if (!el) return;
  const logged = new Set(B.boards.map(b => b.port));
  const sig = JSON.stringify([B.boards.map(b => [b.port, b.state, b.paused_by, b.per_min, b.last.slice(0, 90), b.lines]), S.ports.map(p => [p.port, p.busy]), B.sel, (S.envs || []).length]);
  if (sig === B._sig && !force) return; B._sig = sig;
  const envOpts = (S.envs || []).map(e => `<option>${esc(e)}</option>`).join("");
  const cards = B.boards.map(b => {
    const st = b.state === "open" ? ["green", "LOGGING"] : b.state === "paused" ? ["amber", "PAUSED"] : b.state === "waiting" ? ["red", "NO PORT"] : ["dim", b.state.toUpperCase()];
    const guess = (S.envs || []).find(e => b.label === e || b.label.startsWith(e) || e.startsWith(b.label)) || "";
    return `<div class="bcard ${B.sel === b.port ? "on" : ""}" data-bsel="${esc(b.port)}">
      <div class="row"><b>${esc(b.label.toUpperCase())}</b><span class="spacer"></span><span class="chip ${st[0]}"><span class="led ${st[0] === "green" ? "on" : st[0] === "amber" ? "warn" : st[0] === "red" ? "bad" : ""}"></span>${st[1]}</span></div>
      <div class="hint">${esc(b.port)} · ${b.lines} lines · ${b.per_min}/min${b.paused_by ? " · " + esc(b.paused_by) : ""}</div>
      <div class="bl">${esc(b.last.replace(/^\[[\d:.]+\] /, "").slice(0, 110))}</div>
      <div class="row" style="gap:6px;margin-top:6px"><select class="in" data-benv="${esc(b.port)}" style="flex:1;height:26px;padding:2px 6px"><option value="">firmware...</option>${envOpts.replace(`<option>${guess}</option>`, `<option selected>${guess}</option>`)}</select>
        <button class="btn small" data-bflash="${esc(b.port)}">⚡ FLASH</button><button class="btn small dim" data-bstop="${esc(b.port)}">■</button></div></div>`;
  }).join("");
  const idle = S.ports.filter(p => !logged.has(p.port) && p.kind !== "other").map(p => `<div class="bcard idle"><div class="row"><b>${esc(p.port)}</b><span class="spacer"></span><span class="chip dim">NOT LOGGED</span></div>
      <div class="hint">${esc(p.chip || p.desc)}${p.busy ? " · " + esc(p.busy) : ""}</div><button class="btn small" style="margin-top:8px" data-bstart="${esc(p.port)}" ${p.busy ? "disabled" : ""}>▶ LOG</button></div>`).join("");
  el.innerHTML = cards + idle || '<div class="hint">No boards found. Plug them in with data USB cables, then press LOG ALL BOARDS.</div>';
  $$("[data-bsel]", el).forEach(c => c.onclick = e => { if (e.target.closest("button,select")) return; B.sel = c.dataset.bsel; localStorage.setItem("kc_bench_sel", B.sel); B.seen = {}; B.lines = []; renderBenchLog(true); renderBenchBoards(true); benchPoll(true); });
  $$("[data-bstart]", el).forEach(btn => btn.onclick = () => safe(async () => { btn.disabled = true; await api("bench_start", { port: btn.dataset.bstart }); benchPoll(true); }));
  $$("[data-bstop]", el).forEach(btn => btn.onclick = () => safe(async () => { await api("bench_stop", { port: btn.dataset.bstop }); benchPoll(true); }));
  $$("[data-bflash]", el).forEach(btn => btn.onclick = () => safe(async () => {
    const port = btn.dataset.bflash, env = $(`[data-benv="${port}"]`).value, b = B.boards.find(x => x.port === port);
    if (!env) return toast("Pick the firmware to flash.", true);
    if (!await confirmBox("FLASH " + env.toUpperCase() + "?", `Flash <b>${esc(env)}</b> onto <b>${esc(b ? b.label : port)}</b> (${esc(port)}). Logging pauses while it flashes and the log notes it, so the bug scan knows the reboot was expected - or that the flash failed.`, "FLASH")) return;
    startJob(await api("flash_official", { env, port, backup: false }));
  }));
  const to = $("#bn-to"); if (to) { const v = to.value; to.innerHTML = `<option value="*">ALL LOGGED BOARDS</option>` + B.boards.map(b => `<option value="${esc(b.port)}">${esc(b.label)} (${esc(b.port)})</option>`).join(""); if ([...to.options].some(o => o.value === v)) to.value = v; else if (B.sel) to.value = B.sel; }
  const cur = B.boards.find(b => b.port === B.sel);
  $("#bn-ltitle").innerHTML = `LIVE LOG <span class="sub">${cur ? esc(cur.label.toUpperCase() + " · " + cur.port) : "PICK A BOARD"}</span>`;
}
function benchLineClass(l) {
  const t = l.replace(/^\[[\d:.]+\] /, "");
  return /^#{5,}/.test(t) ? "step" : /^=== BENCH/.test(t) ? "cmd" : /^>>> /.test(t) ? "cmd" : /Guru Meditation|Backtrace|abort\(\)|\[E\]\[|FAILED|ERROR/i.test(t) ? "err" : /^\[WILD\]|Victory|SUCCESS|\[SUCCESS\]/.test(t) ? "ok" : "";
}
function renderBenchLog(full, add) {
  const B = benchState(), con = $("#bn-log"); if (!con) return;
  const f = (B.filter || "").toLowerCase();
  const pick = ls => f ? ls.filter(l => l.toLowerCase().includes(f)) : ls;
  const follow = $("#bn-follow")?.checked !== false;
  if (full) con.innerHTML = "";
  const lines = pick(full ? B.lines : (add || []));
  if (lines.length) con.insertAdjacentHTML("beforeend", lines.map(l => `<div class="${benchLineClass(l)}">${esc(l)}</div>`).join(""));
  while (con.childElementCount > 2000) con.firstElementChild.remove();
  if (follow) con.scrollTop = con.scrollHeight;
}
function renderBenchQa() {
  const B = benchState(), out = $("#bn-qa-out"); if (!out || !B.qa) return;
  const q = B.qa, worst = ["green", "amber", "red"][q.worst];
  $("#bn-qa-panel").className = "panel " + worst;
  $("#bn-qa-sum").textContent = ["ALL PASS", "WARNINGS", "FAILURES"][q.worst];
  out.className = ""; out.innerHTML = `<div class="hint" style="margin-bottom:4px">${esc(q.verdict)} · ${esc(q.window)}</div>` + q.devices.length ? q.devices.map(d => `<div class="qa-dev"><div class="row"><span class="chip ${QA_COL[d.level]}">${d.level}</span><b>${esc(d.name)}</b><span class="hint">${d.lines} lines</span></div>
    ${d.items.map(([l, m]) => `<div class="qa-item ${QA_COL[l]}"><span>${l}</span>${esc(m)}</div>`).join("")}</div>`).join("") : '<div class="hint">No logs in that window.</div>';
}

// ---------------------------------------------------------------- CODE page (advanced)
async function pageCode(el) {
  el.innerHTML = `<div class="code">
    <div class="panel dark tree" id="tree"><h2>FIRMWARE</h2><div class="hint">loading...</div></div>
    <div class="editor-wrap"><div class="edbar"><span class="path" id="ed-path">PICK A FILE</span><span class="spacer"></span>
      <button class="btn small" id="ed-gen">VIEW GENERATED my_buddy.h</button><button class="btn small dim" id="ed-revert" disabled>REVERT</button><button class="btn small solid" id="ed-save" disabled>SAVE <span class="kbd">CTRL+S</span></button></div>
      <div id="ed-banner"></div><div id="editor"></div>
      <div class="row" style="margin-top:8px"><span class="hint">Build any environment:</span><select class="in" id="ed-env" style="width:200px"></select>
        <button class="btn small" id="ed-build">BUILD</button><button class="btn small solid" id="ed-flash">FLASH TO ${esc(S.port || "…")}</button></div></div></div>`;
  const files = await api("files");
  const groups = {};
  files.forEach(f => { const d = f.includes("/") ? f.slice(0, f.lastIndexOf("/")) : "."; (groups[d] = groups[d] || []).push(f); });
  $("#tree").innerHTML = "<h2>FIRMWARE</h2>" + Object.keys(groups).sort().map(d => `<div class="dir">${esc(d === "." ? "PROJECT" : d.toUpperCase())}</div>` + groups[d].map(f => `<div data-f="${esc(f)}" class="${/my_buddy/.test(f) ? "gen" : ""} ${S.file === f ? "on" : ""}">${esc(f.split("/").pop())}</div>`).join("")).join("");
  $$("[data-f]").forEach(x => x.onclick = () => openFile(x.dataset.f));
  api("envs").then(envs => { $("#ed-env").innerHTML = envs.map(e => `<option>${e}</option>`).join(""); });
  $("#ed-save").onclick = saveFile; $("#ed-revert").onclick = () => safe(async () => {
    if (!await confirmBox("REVERT FILE?", `Put <b>${esc(S.file)}</b> back to how it was before your first edit?`, "REVERT", true)) return;
    await api("file_revert", { path: S.file }); toast("Reverted"); openFile(S.file, true);
  });
  $("#ed-gen").onclick = () => safe(async () => {
    if (!S.id) return toast("Make a buddy first.", true);
    const r = await api("profile_preview", { id: S.id });
    showEditor(r.text, true); $("#ed-path").textContent = "GENERATED FROM THE FORM (READ ONLY)"; S.file = null;
    $("#ed-banner").innerHTML = `<div class="banner" style="margin-bottom:8px">This is what FLASH writes to <b>src/profiles/my_buddy.h</b> for ${esc(S.b.name)}. Change the buddy with the forms; edit other files freely.</div>`;
  });
  $("#ed-build").onclick = () => safe(async () => startJob(await api("advanced_build", { env: $("#ed-env").value })));
  $("#ed-flash").onclick = () => safe(async () => { if (!S.port) return toast("Pick a board on the FLASH tab.", true); startJob(await api("advanced_build", { env: $("#ed-env").value, upload: true, port: S.port })); });
  if (S.file) openFile(S.file, true);
}
function showEditor(text, ro, lang) {
  const host = $("#editor"); host.innerHTML = "";
  S.editor = window.KCEditor.create(host, text, lang, () => { if (!S.dirty) { S.dirty = true; $("#ed-save").disabled = false; $("#ed-path").textContent = S.file + " •"; } }, ro);
}
async function openFile(path, force) {
  if (S.dirty && !force && !await confirmBox("UNSAVED CHANGES", `Discard your changes to <b>${esc(S.file)}</b>?`, "DISCARD", true)) return;
  const r = await safe(() => api("file_get", { path })); if (!r) return;
  S.file = path; S.dirty = false;
  $$("[data-f]").forEach(x => x.classList.toggle("on", x.dataset.f === path));
  $("#ed-path").textContent = path; $("#ed-save").disabled = true; $("#ed-revert").disabled = !r.has_original;
  $("#ed-banner").innerHTML = r.generated ? `<div class="banner" style="margin-bottom:8px">The app rewrites this file every time you FLASH a buddy from the forms - edits here won't last.</div>` : "";
  showEditor(r.text, false, path.endsWith(".py") ? "py" : "cpp");
}
async function saveFile() {
  if (!S.file || !S.editor) return;
  await safe(async () => { await api("file_put", { path: S.file, text: window.KCEditor.text(S.editor) }); S.dirty = false; $("#ed-save").disabled = true; $("#ed-revert").disabled = false; $("#ed-path").textContent = S.file; toast("Saved " + S.file.split("/").pop()); });
}
document.addEventListener("keydown", e => { if ((e.ctrlKey || e.metaKey) && e.key === "s" && S.tab === "code") { e.preventDefault(); saveFile(); } if (e.key === "Escape") closeModal(); });

// ---------------------------------------------------------------- SETUP page
function pageSetup(el) {
  const st = S.state, tc = st.toolchain;
  el.innerHTML = `
  <div class="panel cyan"><h2>KC BUDDY BUILDER <span class="sub">v${esc(st.version)}</span></h2>
    <table class="tbl"><tbody>
      <tr><td class="hint">Your files</td><td>${esc(st.home)}</td></tr>
      <tr><td class="hint">Firmware copy</td><td>${esc(st.workspace.dir)} ${st.workspace.ok ? '<span class="chip green">OK</span>' : '<span class="chip red">MISSING</span>'}</td></tr>
      <tr><td class="hint">Compiler</td><td>${tc.installed ? esc(tc.path) + ' <span class="chip green">READY</span>' : '<span class="chip amber">NOT SET UP</span> (FLASH tab)'}</td></tr>
    </tbody></table></div>
  <div class="panel"><h2>USE YOUR OWN PROJECT FOLDER <span class="sub">ADVANCED</span></h2>
    <p class="hint">By default the app keeps its own copy of the firmware. Point it at your KC_BattleBuddies folder instead to build your working copy.</p>
    <div class="row"><input class="in" id="set-proj" placeholder="C:\\Users\\you\\Documents\\KC_BattleBuddies_Unified" value="${esc(st.settings.project_dir || "")}" style="flex:1"><button class="btn" id="btn-proj">SAVE</button></div></div>
  <div class="panel"><h2>COMPILER LOCATION <span class="sub">ADVANCED</span></h2>
    <div class="row"><input class="in" id="set-pio" placeholder="auto (leave empty)" value="${esc(st.settings.pio_path || "")}" style="flex:1"><button class="btn" id="btn-pio">SAVE</button></div></div>
  <div class="panel mag"><h2>HOW IT WORKS</h2><div class="hint" style="color:var(--text)">
    <p>1 · <b>BUDDY / MOVES / LOOK / VOICE</b> - design your creature. Everything saves as you go.</p>
    <p>2 · <b>CHECK</b> (right) keeps it fair: same strength as the official buddies, names that fit the radio, moves every buddy understands.</p>
    <p>3 · <b>FLASH</b> - writes it into the firmware, builds it and puts it on your board. It backs the board up first so you can always go back.</p>
    <p>4 · <b>CODE</b> - for makers: edit any firmware file and build any environment.</p></div></div>`;
  $("#btn-proj").onclick = () => safe(async () => { await api("settings", { project_dir: $("#set-proj").value.trim() }); S.state = await api("state"); S.cat = await api("catalog"); toast("Saved"); renderPage(); });
  $("#btn-pio").onclick = () => safe(async () => { await api("settings", { pio_path: $("#set-pio").value.trim() }); S.state = await api("state"); header(); toast("Saved"); });
}

// ---------------------------------------------------------------- live preview (a handheld screen)
$$("#pv-seg button").forEach(b => b.onclick = () => { S.pv = b.dataset.pv; $$("#pv-seg button").forEach(x => x.classList.toggle("on", x === b)); });
function renderAnims() {
  $("#anims").innerHTML = ANIMS.map(a => `<span class="chip ${S.anim === a[0] ? "on" : "dim"}" data-anim="${a[0]}">${a[0].toUpperCase()}</span>`).join("");
  $$("[data-anim]").forEach(c => c.onclick = () => { S.anim = c.dataset.anim; renderAnims(); });
}
renderAnims();
const SCALE = 344 / 320;
function px(g, x, y, w, h, c) { g.fillStyle = c; g.fillRect(Math.round(x * SCALE), Math.round(y * SCALE), Math.ceil(w * SCALE), Math.ceil(h * SCALE)); }
function txt(g, s, x, y, c, size = 8, align = "left") { g.fillStyle = c; g.font = `${Math.round(size * SCALE)}px Silkscreen`; g.textAlign = align; g.textBaseline = "top"; g.fillText(s, x * SCALE, y * SCALE); }
function cutPanel(g, x, y, w, h, border, fill = "#10244a", cut = 6) {
  const s = SCALE; g.beginPath();
  g.moveTo((x + cut) * s, y * s); g.lineTo((x + w - cut) * s, y * s); g.lineTo((x + w) * s, (y + cut) * s); g.lineTo((x + w) * s, (y + h - cut) * s);
  g.lineTo((x + w - cut) * s, (y + h) * s); g.lineTo((x + cut) * s, (y + h) * s); g.lineTo(x * s, (y + h - cut) * s); g.lineTo(x * s, (y + cut) * s); g.closePath();
  g.fillStyle = fill; g.fill(); g.strokeStyle = border; g.lineWidth = 1; g.stroke();
}
function segBar(g, x, y, w, h, f, col) { px(g, x, y, w, 1, "#29448b"); px(g, x, y + h - 1, w, 1, "#29448b"); px(g, x, y, 1, h, "#29448b"); px(g, x + w - 1, y, 1, h, "#29448b");
  const n = Math.round((w - 4) * Math.max(0, Math.min(1, f))); for (let i = 0; i < n; i++) if (i % 4 !== 3) px(g, x + 2 + i, y + 2, 1, h - 4, col); }
function sprite(g, sheet, frame, x, y, scale, flip) {
  if (!sheet) return;
  g.save(); g.imageSmoothingEnabled = false;
  const s = 64 * scale * SCALE;
  if (flip) { g.translate((x * SCALE) + s, y * SCALE); g.scale(-1, 1); g.drawImage(sheet, frame * 64, 0, 64, 64, 0, 0, s, s); }
  else g.drawImage(sheet, frame * 64, 0, 64, 64, x * SCALE, y * SCALE, s, s);
  g.restore();
}
function drawPreview(t) {
  requestAnimationFrame(drawPreview);
  const c = $("#pv"); if (!c || !S.b || $("#main").classList.contains("wide")) return;
  const g = c.getContext("2d"); g.clearRect(0, 0, c.width, c.height);
  const b = S.b, a = ANIMS.find(x => x[0] === S.anim) || ANIMS[0];
  const frame = a[1] + Math.floor(t / 125) % a[2];
  const tc = TYPE_COL[b.element] || "#b8bfd6";
  // status bar
  px(g, 0, 0, 320, 16, "#101c39"); px(g, 0, 16, 320, 1, "#29448b");
  txt(g, "KC LINK", 20, 4, "#31e2ff"); txt(g, b.owner, 66, 4, "#7b7d94"); txt(g, S.pv === "card" ? "BUDDY" : "BATTLE", 160, 4, "#eeeeee", 8, "center");
  px(g, 8, 5, 6, 6, "#ff3c9c"); px(g, 10, 7, 2, 2, "#101c39");
  const mhp = b.hp;
  if (S.pv === "card") {
    cutPanel(g, 8, 24, 304, 184, tc);
    txt(g, b.name, 18, 32, "#eeeeee", 13);
    const lv = `LV${b.level}`; txt(g, lv, 300, 34, "#31e2ff", 8, "right");
    txt(g, TYPE_LBL(b.element), 18, 50, tc, 8);
    txt(g, b.stance, 18, 62, "#7b7d94", 8);
    sprite(g, S.sheet, frame, 170, 40, 2, b.facing < 0);
    txt(g, "HP", 18, 82, "#7b7d94"); segBar(g, 34, 81, 120, 9, 1, "#39f252"); txt(g, `${mhp}/${mhp}`, 158, 82, "#eeeeee");
    [["ATK", b.attack, 24, "#ff3c9c"], ["DEF", b.defense, 22, "#31e2ff"], ["SPD", b.speed, 24, "#ffc239"]].forEach(([l, v, m, col], i) => {
      txt(g, l, 18, 100 + i * 14, "#7b7d94"); segBar(g, 44, 99 + i * 14, 80, 8, v / m, col); txt(g, String(v), 130, 100 + i * 14, "#eeeeee"); });
    b.moves.slice(0, 4).forEach((id, i) => { const m = byId(id); if (!m) return;
      cutPanel(g, 16 + (i % 2) * 146, 148 + Math.floor(i / 2) * 26, 140, 22, TYPE_COL[m.element] || "#29448b", "#101c39", 4);
      txt(g, mvName(m), 22 + (i % 2) * 146, 155 + Math.floor(i / 2) * 26, "#eeeeee", 7); });
  } else {
    // battle layout like hhScreenBattle: rival top-right, you bottom-left
    cutPanel(g, 8, 24, 140, 36, "#ff6562"); txt(g, "Lil Boom", 14, 29, "#eeeeee", 9); txt(g, "LV5", 142, 30, "#7b7d94", 7, "right"); segBar(g, 14, 45, 128, 8, 0.8, "#39f252");
    sprite(g, S.rival, Math.floor(t / 125) % 8, 196, 22, 1.5, false);
    px(g, 192, 116, 104, 4, "#29448b55");
    sprite(g, S.sheet, frame, 26, 82, 1.5, b.facing < 0);
    px(g, 22, 176, 104, 4, "#29448b55");
    cutPanel(g, 170, 150, 142, 40, tc); txt(g, b.name, 176, 155, "#eeeeee", 9); txt(g, `LV${b.level}`, 306, 156, "#7b7d94", 7, "right");
    segBar(g, 176, 171, 110, 8, 1, "#39f252"); txt(g, String(mhp), 306, 171, "#eeeeee", 7, "right");
  }
  // tab bar
  px(g, 0, 212, 320, 28, "#101c39"); px(g, 0, 212, 320, 1, "#29448b");
  ["BUDDY", "RADAR", "LOG", "CMD", "MUSIC", "INFO"].forEach((n, i) => {
    const on = (S.pv === "card" ? 0 : -1) === i; const x = i * 320 / 6;
    if (on) px(g, x + 2, 215, 320 / 6 - 4, 22, "#31e2ff");
    txt(g, n, x + 320 / 12, 222, on ? "#081020" : "#7b7d94", 7, "center");
  });
}

boot().catch(e => { console.error(e); toast(e.message, true); });
