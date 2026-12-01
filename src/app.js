/* =========================================================================
   app.js — the trial itself: rank, XP, quick battles, the paper.
   ========================================================================= */

"use strict";

/* ---------------- storage ---------------- */

const STORE_KEY = "calc4phyx.v1";

const FRESH = {
  xp: 0,
  answered: {},        /* qid -> { t, c, r } */
  totals: { tried: 0, right: 0 },
  solved: {},          /* formula id -> 1 */
  notes: {},           /* realm -> 1 */
  exams: 0,
  best: 0,
  bestTotal: 0,
  bestCombo: 0,
  mute: false,
  badges: {}
};

function clone(o){ return JSON.parse(JSON.stringify(o)); }

let S = clone(FRESH);

function load(){
  try {
    const raw = localStorage.getItem(STORE_KEY);
    if (!raw) return;
    const p = JSON.parse(raw);
    S = Object.assign(clone(FRESH), p);
    S.totals   = Object.assign({ tried:0, right:0 }, p.totals || {});
    S.answered = p.answered || {};
    S.solved   = p.solved || {};
    S.notes    = p.notes || {};
    S.badges   = p.badges || {};
  } catch(e){ /* a lost record is annoying, not fatal */ }
}

function save(){
  try { localStorage.setItem(STORE_KEY, JSON.stringify(S)); } catch(e){}
}

/* ---------------- ranks ---------------- */

const TITLES = ["","Novice","Apprentice","Tinkerer","Mechanic","Analyst","Scholar",
                "Physicist","Laureate","Oracle of Motion","CALC4PHYX"];

function levelInfo(xp){
  let lv = 1, acc = 0, need = 100;
  while (lv < 99 && xp >= acc + need){
    acc += need;
    lv++;
    need = 100 + (lv - 1) * 60;
  }
  return { lv, title: TITLES[lv] || "CALC4PHYX", into: xp - acc, need };
}

function accuracy(){
  if (!S.totals.tried) return 0;
  return Math.round(100 * S.totals.right / S.totals.tried);
}

function chapterStats(r){
  let tried = 0, right = 0;
  for (const id in S.answered){
    const a = S.answered[id];
    if (a.r !== r) continue;
    tried += a.t || 0;
    right += a.c || 0;
  }
  return { tried, right };
}

function touchedChapters(){
  const seen = {};
  for (const id in S.answered) seen[S.answered[id].r] = 1;
  return Object.keys(seen).length;
}

function realmLabel(r){ return "F" + REALMS[r].form + " ch" + REALMS[r].ch + " · " + REALMS[r].title; }

/* ---------------- badges ---------------- */

const BADGES = [
  { id:"first",   g:"🎯", name:"First marks",  test:s => s.totals.right >= 1 },
  { id:"onfire",  g:"🔥", name:"On a roll",    test:s => s.bestCombo >= 10 },
  { id:"solver",  g:"🧮", name:"Calculator",   test:s => Object.keys(s.solved).length >= 10 },
  { id:"map",     g:"🗺️", name:"Cartographer", test:s => touchedChapters() >= 13 },
  { id:"reader",  g:"📖", name:"Bookworm",     test:s => Object.keys(s.notes).length >= 13 },
  { id:"exam",    g:"⏱️", name:"Under the clock", test:s => s.exams >= 1 },
  { id:"ace",     g:"🏆", name:"Ace",          test:s => s.bestTotal > 0 && s.best / s.bestTotal >= 0.8 },
  { id:"clean",   g:"💎", name:"Clean paper",  test:s => s.bestTotal >= 20 && s.best === s.bestTotal },
  { id:"grind",   g:"📚", name:"Grinder",      test:s => s.totals.tried >= 100 }
];

function checkBadges(){
  const won = [];
  BADGES.forEach(b => {
    if (!S.badges[b.id] && b.test(S)){ S.badges[b.id] = 1; won.push(b); }
  });
  if (won.length){
    save();
    won.forEach((b, i) => setTimeout(() => {
      toast(b.g + "  " + b.name + " unlocked");
      sfx("xp");
    }, i * 700));
  }
  return won;
}

/* ---------------- xp ---------------- */

function addXp(n){
  if (!n) return;
  const before = levelInfo(S.xp).lv;
  S.xp += n;
  const after = levelInfo(S.xp).lv;
  save();
  if (after > before){
    sfx("level");
    setTimeout(() => toast("Level " + after + " — " + levelInfo(S.xp).title), 150);
  }
}

/* ---------------- sound ---------------- */

let AC = null;
function beep(freq, dur, type, gain){
  if (S.mute) return;
  try {
    AC = AC || new (window.AudioContext || window.webkitAudioContext)();
    if (AC.state === "suspended") AC.resume();
    const o = AC.createOscillator(), g = AC.createGain();
    o.type = type || "sine";
    o.frequency.value = freq;
    const t = AC.currentTime;
    g.gain.setValueAtTime(gain || 0.05, t);
    g.gain.exponentialRampToValueAtTime(0.0001, t + (dur || 0.08));
    o.connect(g); g.connect(AC.destination);
    o.start(t); o.stop(t + (dur || 0.08) + 0.02);
  } catch(e){}
}

function sfx(kind){
  if (S.mute) return;
  if (kind === "good"){ beep(660, .07); setTimeout(() => beep(880, .1), 70); }
  else if (kind === "bad"){ beep(190, .16, "sawtooth", .04); }
  else if (kind === "xp"){ beep(980, .05); setTimeout(() => beep(1240, .06), 55); }
  else if (kind === "level"){ [523, 659, 784, 1046].forEach((f, i) => setTimeout(() => beep(f, .11), i * 95)); }
  else { beep(430, .025, "triangle", .02); }
}

/* ---------------- toast ---------------- */

let toastTimer = null;
function toast(msg){
  const el = document.getElementById("toast");
  if (!el) return;
  el.textContent = msg;
  el.classList.add("on");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove("on"), 2200);
}

/* ---------------- small helpers ---------------- */

const $ = s => document.querySelector(s);

function esc(s){
  return String(s).replace(/[&<>"]/g, c => ({ "&":"&amp;", "<":"&lt;", ">":"&gt;", '"':"&quot;" }[c]));
}

function questionsIn(r){ return QUESTIONS.filter(q => q.r === r); }

function shuffle(a){
  for (let i = a.length - 1; i > 0; i--){
    const j = Math.floor(Math.random() * (i + 1));
    const t = a[i]; a[i] = a[j]; a[j] = t;
  }
  return a;
}

/* pick the question a student has seen least, so practice actually varies */
function pickQuestion(realm){
  let pool = QUESTIONS.filter(q => q.r === realm);
  if (!pool.length) return null;
  let least = Infinity;
  pool.forEach(q => { const a = S.answered[q.id]; const t = a ? a.t : 0; if (t < least) least = t; });
  const fresh = pool.filter(q => ((S.answered[q.id] && S.answered[q.id].t) || 0) === least);
  return fresh[Math.floor(Math.random() * fresh.length)];
}

function recordAnswer(q, correct){
  const a = S.answered[q.id] || { t:0, c:0, r:q.r };
  a.t++; a.r = q.r;
  if (correct) a.c++;
  S.answered[q.id] = a;
  S.totals.tried++;
  if (correct) S.totals.right++;
  save();
}

/* ---------------- markup pieces ---------------- */

function meter(pct, cls){
  const w = Math.max(0, Math.min(100, pct));
  return '<div class="meter' + (cls ? " " + cls : "") + '"><i style="width:' + w.toFixed(1) + '%"></i></div>';
}

function ringHTML(pct){
  const r = 32, c = 2 * Math.PI * r, off = c * (1 - Math.max(0, Math.min(1, pct)));
  return '<div class="ring"><svg width="78" height="78" viewBox="0 0 78 78" aria-hidden="true">' +
    '<circle cx="39" cy="39" r="32" fill="none" stroke="rgba(255,255,255,.09)" stroke-width="7"/>' +
    '<circle cx="39" cy="39" r="32" fill="none" stroke="#3ce0d0" stroke-width="7" stroke-linecap="round" ' +
    'stroke-dasharray="' + c.toFixed(1) + '" stroke-dashoffset="' + off.toFixed(1) + '"/>' +
    '</svg><div class="lbl"><b>' + pct.toFixed(0) + '%</b><small>OF LEVEL</small></div></div>';
}

function hudHTML(){
  const li = levelInfo(S.xp);
  const pct = Math.min(100, 100 * li.into / li.need);
  return '<header class="hud"><div class="hud-in">' +
    (cur.name !== "home" ? '<button class="icon" data-act="back" aria-label="Back">←</button>' : '') +
    '<button class="rank" data-act="rank" aria-label="Your rank">' +
      '<span class="rank-lv">' + li.lv + '</span>' +
      '<span><b>' + li.title + '</b><small>' + S.xp + ' XP · ' + li.into + '/' + li.need + ' to next</small></span>' +
    '</button>' +
    '<div class="hud-right">' +
      '<div class="xp" title="Progress to the next level"><i style="width:' + pct.toFixed(1) + '%"></i></div>' +
      '<button class="icon" data-act="mute" aria-label="Sound">' + (S.mute ? "🔇" : "🔊") + '</button>' +
    '</div></div></header>';
}

const TAB_OF = { lab:"lab", labChapter:"lab", formula:"lab",
                 codex:"codex", note:"codex",
                 quick:"quick", exam:"exam", examResult:"exam", examReview:"exam",
                 rank:"rank", home:"home" };

function tabsHTML(){
  const on = TAB_OF[cur.name] || "home";
  const t = (id, g, label) =>
    '<button class="tab' + (on === id ? " on" : "") + '" data-act="tab" data-to="' + id + '">' +
    '<span class="g">' + g + '</span>' + label + '</button>';
  return '<nav class="tabbar"><div class="tabbar-in">' +
    t("home", "🏠", "Home") + t("lab", "🧪", "Lab") + t("codex", "📖", "Codex") +
    t("quick", "⚡", "Quick") + t("exam", "⏱️", "Paper") + t("rank", "🏅", "Rank") +
    '</div></nav>';
}

/* ---------------- navigation ---------------- */

let cur = null;
let history = [];
let tick = null;
let actions = {};
const SCREENS = {};

function go(name, arg, mode){
  if (cur && mode !== "replace") history.push(cur);
  cur = { name, arg: arg === undefined ? null : arg };
  render();
}

function back(){
  if (history.length){ cur = history.pop(); render(); }
  else go("home", null, "replace");
}

function render(){
  if (tick){ clearInterval(tick); tick = null; }
  const s = SCREENS[cur.name](cur.arg) || {};
  actions = s.actions || {};
  const app = document.getElementById("app");
  app.innerHTML = hudHTML() + '<main id="screen">' + (s.html || "") + '</main>' + tabsHTML();
  if (s.mount) s.mount();
  window.scrollTo(0, 0);
}

/* ---------------- home ---------------- */

function weakestChapter(){
  let best = -1, bestScore = 2;
  for (let r = 0; r < REALMS.length; r++){
    if (!questionsIn(r).length && !formulasIn(r).length) continue;
    const st = chapterStats(r);
    const sc = st.tried ? st.right / st.tried : 0;
    if (sc < bestScore){ bestScore = sc; best = r; }
  }
  return best;
}

SCREENS.home = () => {
  const li = levelInfo(S.xp);
  const acc = accuracy();
  const next = weakestChapter();
  const st = next >= 0 ? chapterStats(next) : { tried:0, right:0 };

  const html =
    '<section class="hero">' +
      '<div class="kicker">Physics 4531 · offline trials</div>' +
      '<h1>CALC4PHYX</h1>' +
      '<p class="sub">SPM Physics, Form 4 &amp; Form 5 — solve, practise, sit the paper.</p>' +
    '</section>' +

    '<div class="stats">' +
      '<div class="stat"><b>' + S.xp + '</b><small>Total XP</small></div>' +
      '<div class="stat"><b>' + (S.totals.tried ? acc + "%" : "—") + '</b><small>Accuracy</small></div>' +
      '<div class="stat"><b>' + S.bestCombo + '</b><small>Best combo</small></div>' +
    '</div>' +

    '<div class="modes">' +
      modeCard("lab", "🧪", "The Lab", "Solve any relationship for any symbol", formulasInRealmCount() + " formulas") +
      modeCard("codex", "📖", "Codex", "Chapter notes and the traps that cost marks", Object.keys(S.notes).length + "/13 read") +
      modeCard("quick", "⚡", "Quick Battle", "Ten questions, timed, explained", S.totals.tried + " answered") +
      modeCard("exam", "⏱️", "The Paper", "40 questions · 60 minutes · marked", S.exams ? S.best + "/" + S.bestTotal + " best" : "not sat") +
      modeCard("rank", "🏅", "Rank", "Level, mastery and badges", li.title) +
    '</div>' +

    (next >= 0 ?
      '<div class="sect"><div class="sect-h"><h2>Next move</h2><span>weakest ground first</span></div>' +
      '<div class="card">' +
        '<span class="label">' + realmLabel(next) + '</span>' +
        '<p>' + esc(REALMS[next].flavour) + '</p>' +
        (st.tried ? '<p class="dim">' + st.right + " right out of " + st.tried + " tries here.</p>" : "") +
        '<div class="btnrow">' +
          '<button class="btn primary" data-act="drill" data-r="' + next + '">Drill this chapter</button>' +
          '<button class="btn ghost" data-act="openNote" data-r="' + next + '">Read the notes</button>' +
        '</div>' +
      '</div></div>' : '') +

    '<p class="dim" style="text-align:center;font-size:11.5px;margin-top:22px">' +
      'Works offline · progress stays on this device</p>';

  return { html, actions: {
    drill: d => { startQuick(5, Number(d.r)); go("quick"); },
    openNote: d => go("note", Number(d.r))
  }};
};

function formulasInRealmCount(){
  return FORMULAS.length;
}

function modeCard(tab, g, title, sub, tag){
  return '<button class="mode" data-act="tab" data-to="' + tab + '">' +
    '<span class="g">' + g + '</span>' +
    '<span><h3>' + title + '</h3><p>' + sub + '</p></span>' +
    '<span class="tag">' + tag + '</span></button>';
}

/* ---------------- the lab ---------------- */

SCREENS.lab = () => {
  let rows = "";
  for (let r = 0; r < REALMS.length; r++){
    const n = formulasIn(r).length;
    if (!n) continue;
    const solved = formulasIn(r).filter(f => S.solved[f.id]).length;
    rows += '<button class="row" data-act="open" data-r="' + r + '">' +
      '<span><span class="t">' + realmLabel(r) + '</span>' +
      '<span class="s">' + n + ' relationships · ' + solved + ' solved</span></span>' +
      '<span class="chev ' + (solved === n ? "done" : "") + '">' + (solved === n ? "✓" : "›") + '</span></button>';
  }
  return {
    html: '<div class="sect" style="margin-top:10px"><div class="sect-h"><h2>The Lab</h2><span>pick a chapter</span></div>' +
          '<div class="rows">' + rows + '</div></div>',
    actions: { open: d => go("labChapter", Number(d.r)) }
  };
};

SCREENS.labChapter = r => {
  const list = formulasIn(r);
  let rows = "";
  list.forEach((f, i) => {
    rows += '<button class="row" data-act="pick" data-id="' + f.id + '">' +
      '<span><span class="t mono">' + esc(f.e) + '</span>' +
      '<span class="s">' + esc(f.n) + '</span></span>' +
      '<span class="chev ' + (S.solved[f.id] ? "done" : "") + '">' + (S.solved[f.id] ? "✓" : "›") + '</span></button>';
  });
  return {
    html: '<div class="kicker" style="margin-top:8px">Form ' + REALMS[r].form + ' · Chapter ' + REALMS[r].ch + '</div>' +
          '<h2 style="font-size:20px;margin:4px 0 2px">' + esc(REALMS[r].title) + '</h2>' +
          '<p class="dim" style="margin:0 0 12px">' + esc(REALMS[r].flavour) + '</p>' +
          '<div class="rows">' + rows + '</div>',
    actions: { pick: d => go("formula", { id:d.id }) }
  };
};

SCREENS.formula = arg => {
  const f = FORMULAS.find(x => x.id === arg.id);
  if (!f) return { html:'<p>That relationship is missing.</p>' };

  const head =
    '<div class="formula-head">' +
      '<span class="label">' + realmLabel(f.r) + '</span>' +
      '<h2>' + esc(f.n) + '</h2>' +
      '<div class="eq">' + esc(f.e) + '</div>' +
      '<p style="margin:8px 0 0;font-size:14px">' + esc(f.m) + '</p>' +
    '</div>' +
    '<div class="card" style="margin-top:10px">' +
      '<span class="label">Use it when</span><p>' + esc(f.u) + '</p>' +
      '<div class="notes">' +
        '<div class="note-box"><b>Applies.</b> ' + esc(f.c) + '</div>' +
        '<div class="note-box warn"><b>Watch.</b> ' + esc(f.w) + '</div>' +
        '<div class="note-box"><b>Rearranged.</b> <span class="mono">' + esc(f.re) + '</span></div>' +
      '</div>' +
    '</div>';

  if (arg.target == null){
    let chips = "";
    f.vars.forEach((v, i) => {
      chips += '<button class="btn" data-act="target" data-i="' + i + '">' +
        '<span class="mono">' + esc(v.sym) + '</span> <span class="dim" style="font-size:12px">' + esc(v.name) + '</span></button>';
    });
    return {
      html: head +
        '<div class="sect"><div class="sect-h"><h2>Solve for</h2><span>anything can be the subject</span></div>' +
        '<div class="btnrow">' + chips + '</div></div>',
      actions: { target: d => go("formula", { id:f.id, target:Number(d.i) }, "replace") }
    };
  }

  const ti = arg.target;
  let fields = "";
  f.vars.forEach((v, i) => {
    if (i === ti) return;
    const ph = v.isConst ? numToText(v.def) + " (default)" : (v.unit || "number");
    fields += '<div class="field"><div class="fl"><span><b>' + esc(v.sym) + '</b> &nbsp;' + esc(v.name) + '</span>' +
      '<span>' + esc(v.unit) + '</span></div>' +
      '<input type="text" inputmode="decimal" id="in' + i + '" placeholder="' + esc(ph) + '" autocomplete="off"></div>';
  });

  return {
    html: head +
      '<div class="sect"><div class="sect-h"><h2>Solve for ' + esc(f.vars[ti].sym) + '</h2>' +
      '<span>' + esc(f.vars[ti].name) + '</span></div>' +
      fields +
      '<div class="btnrow"><button class="btn primary" data-act="solve" style="flex:1">Solve</button>' +
      '<button class="btn ghost" data-act="targets">change subject</button></div>' +
      '<div id="result"></div></div>',
    actions: {
      targets: () => go("formula", { id:f.id }, "replace"),
      solve: () => {
        const given = new Array(f.vars.length).fill(0);
        for (let i = 0; i < f.vars.length; i++){
          if (i === ti) continue;
          const box = document.getElementById("in" + i);
          box.style.borderColor = "";
          const raw = (box.value || "").trim().replace(/,/g, ".");
          if (raw === ""){
            if (f.vars[i].isConst) given[i] = f.vars[i].def;
            else { invalid(box, "Enter a value for " + f.vars[i].sym); return; }
            continue;
          }
          const num = Number(raw);
          if (!isFinite(num)) { invalid(box, "That is not a number."); return; }
          given[i] = num;
        }
        const out = solveWith(f, ti, given);
        const box = document.getElementById("result");
        if (!out.ok){
          sfx("bad");
          box.innerHTML = '<div class="result pop" style="border-color:rgba(255,107,125,.5);background:rgba(255,107,125,.08)">' +
            '<span class="label">cannot solve</span><div class="big err" style="font-size:15px">' + esc(out.err) + '</div></div>';
          return;
        }
        const fresh = !S.solved[f.id];
        if (fresh){ S.solved[f.id] = 1; addXp(5); checkBadges(); }
        sfx("good");
        box.innerHTML =
          '<div class="result pop">' +
            '<span class="label">working</span>' +
            '<div class="work">' + out.lines.map(esc).join("\n") + '</div>' +
            '<div style="margin-top:12px"><span class="label">answer</span>' +
            '<div class="big">' + esc(f.vars[ti].sym) + ' = ' + numToText(out.value) + fmtUnit(f.vars[ti].unit) + '</div></div>' +
            (out.value < 0 ? '<p style="font-size:12.5px;margin:8px 0 0;color:#ffe1a8">Negative answer — check the direction convention, or whether these values can all be true at once.</p>' : '') +
            (fresh ? '<p style="font-size:12.5px;margin:8px 0 0;color:var(--green)">+5 XP · first solve</p>' : '') +
          '</div>';
        box.scrollIntoView({ block:"nearest" });
      }
    }
  };

  function invalid(box, msg){
    sfx("bad");
    box.style.borderColor = "rgba(255,107,125,.8)";
    box.focus();
    toast(msg);
  }
};

/* ---------------- the codex ---------------- */

SCREENS.codex = () => {
  let rows = "";
  REALMS.forEach((R, r) => {
    const st = chapterStats(r);
    const read = !!S.notes[r];
    rows += '<button class="row" data-act="open" data-r="' + r + '">' +
      '<span><span class="t">F' + R.form + ' ch' + R.ch + ' · ' + esc(R.title) + '</span>' +
      '<span class="s">' + (st.tried ? st.right + "/" + st.tried + " right" : (read ? "read" : "not opened")) + '</span></span>' +
      '<span class="chev ' + (read ? "done" : "") + '">' + (read ? "✓" : "›") + '</span></button>';
  });
  return {
    html: '<div class="sect" style="margin-top:10px"><div class="sect-h"><h2>Codex</h2><span>the notes behind the numbers</span></div>' +
          '<div class="rows two">' + rows + '</div></div>',
    actions: { open: d => go("note", Number(d.r)) }
  };
};

SCREENS.note = r => {
  const n = NOTES[r], R = REALMS[r];

  let points = "", traps = "";
  n.points.forEach((p, i) => {
    points += '<div class="pt"><span class="n">' + (i + 1) + '</span><span>' + esc(p) + '</span></div>';
  });
  n.traps.forEach(t => {
    traps += '<div class="trap"><span class="d">▸</span><span>' + esc(t) + '</span></div>';
  });

  return {
    html: '<div class="kicker" style="margin-top:8px">F' + R.form + ' · Chapter ' + R.ch + '</div>' +
      '<h2 style="font-size:20px;margin:4px 0 8px">' + esc(R.title) + '</h2>' +
      '<div class="card" style="border-color:rgba(60,224,208,.3)">' +
        '<p style="font-size:15px;color:#eafffb">' + esc(n.headline) + '</p></div>' +
      '<div class="card" style="margin-top:10px">' +
        '<span class="label">What gets marked</span>' + points +
        '<div style="margin-top:14px"><span class="label" style="color:var(--amber)">Where marks are lost</span>' + traps + '</div>' +
      '</div>' +
      '<div class="btnrow">' +
        '<button class="btn primary" data-act="drill" style="flex:1">Drill this chapter</button>' +
        (formulasIn(r).length ? '<button class="btn ghost" data-act="lab">Open the formulas</button>' : '') +
      '</div>',
    mount: () => {
      if (!S.notes[r]){ S.notes[r] = 1; addXp(4); save(); checkBadges(); }
    },
    actions: {
      drill: () => { startQuick(5, r); go("quick"); },
      lab: () => go("labChapter", r)
    }
  };
};

/* ---------------- quick battle ---------------- */

let Q = null;

function startQuick(n, realm){
  let picks = [];
  if (realm != null){
    for (let k = 0; k < n; k++){
      const q = pickQuestion(realm);
      if (q) picks.push(q.id);
    }
  } else {
    const chapters = REALMS.map((_, r) => r).filter(r => questionsIn(r).length);
    shuffle(chapters);
    for (let k = 0; k < chapters.length && picks.length < n; k++){
      const q = pickQuestion(chapters[k]);
      if (q) picks.push(q.id);
    }
    while (picks.length < n){
      const q = pickQuestion(chapters[Math.floor(Math.random() * chapters.length)]);
      if (!q) break;
      picks.push(q.id);
    }
  }
  Q = { picks, i:0, score:0, combo:0, best:0, chosen:-1, reveal:false, left:30, xp:0, done:false, realm, wrong:[] };
}

SCREENS.quick = () => {
  if (!Q) startQuick(10, null);
  if (Q.done) return quickSummary();
  return quickQuestion();
};

function quickQuestion(){
  const q = QUESTIONS.find(x => x.id === Q.picks[Q.i]);
  const chosen = Q.chosen, reveal = Q.reveal;
  const combo = Q.combo;

  const fb = reveal
    ? '<div class="fb ' + (chosen === q.k ? "good" : "bad") + '">' +
        '<span class="lbl">' + (chosen === q.k ? "correct" : chosen < 0 ? "time" : "not this time") + '</span>' +
        '<p style="margin:6px 0 0;font-weight:600">' + (chosen === q.k ? "+" + Q.lastXp + " XP" + (combo > 1 ? " · combo ×" + combo : "") : "Answer: " + "ABCD"[q.k]) + '</p>' +
        '<p style="margin:6px 0 0;font-size:13.5px">' + esc(q.why) + '</p>' +
      '</div>' +
      '<div class="btnrow"><button class="btn primary wide" data-act="next">' +
        (Q.i + 1 >= Q.picks.length ? "See the result" : "Next question") + '</button></div>'
    : '<div class="timer" id="tbar' + (Q.left <= 10 ? " low" : "") + '"><i id="tfill" style="width:' + (Q.left / 30 * 100) + '%"></i></div>' +
      '<div class="timer-txt"><span>combo ' + (combo || 0) + '</span><span id="tlabel">' + Q.left + 's</span></div>';

  return {
    html: '<div class="qhead" style="margin-top:6px">' +
        '<span>Quick battle</span><span class="sp"></span><span>' + (Q.i + 1) + ' / ' + Q.picks.length + '</span>' +
      '</div>' +
      '<div class="qcard">' +
        '<p class="qstem">' + esc(q.q) + '</p>' +
        optionsHTML(q, chosen, reveal) +
        fb +
      '</div>',
    mount: () => {
      if (reveal || Q.done) return;
      tick = setInterval(() => {
        Q.left--;
        const fill = document.getElementById("tfill");
        const label = document.getElementById("tlabel");
        const bar = document.getElementById("tbar");
        if (fill){ fill.style.width = Math.max(0, Q.left / 30 * 100) + "%"; if (Q.left <= 10) fill.parentElement.classList.add("low"); }
        if (label) label.textContent = Math.max(0, Q.left) + "s";
        if (bar && Q.left <= 10) bar.classList.add("low");
        if (Q.left <= 0){ answerQuick(-1); }
      }, 1000);
    },
    actions: {
      answer: d => answerQuick(Number(d.i)),
      next: () => {
        Q.i++;
        Q.chosen = -1; Q.reveal = false; Q.left = 30;
        if (Q.i >= Q.picks.length){
          Q.done = true;
          addXp(5 + Q.score);
          save(); checkBadges();
        }
        render();
      }
    }
  };
}

function answerQuick(i){
  if (Q.reveal || Q.done) return;
  if (tick){ clearInterval(tick); tick = null; }

  const q = QUESTIONS.find(x => x.id === Q.picks[Q.i]);
  const correct = i === q.k;

  Q.chosen = i;
  Q.reveal = true;
  Q.lastXp = 0;

  if (correct){
    Q.combo++;
    if (Q.combo > Q.best) Q.best = Q.combo;
    if (Q.combo > S.bestCombo){ S.bestCombo = Q.combo; }
    const speed = Math.min(5, Math.floor(Q.left / 6));
    const xp = 10 + 4 * Math.min(Q.combo - 1, 5) + speed;
    Q.lastXp = xp;
    Q.xp += xp;
    Q.score++;
    addXp(xp);
    sfx("good");
  } else {
    Q.combo = 0;
    if (Q.wrong.indexOf(q.id) < 0) Q.wrong.push(q.id);
    sfx("bad");
  }

  recordAnswer(q, correct);
  checkBadges();
  render();
}

function quickSummary(){
  const pct = Math.round(100 * Q.score / Q.picks.length);
  let wrong = "";
  Q.wrong.forEach(id => {
    const q = QUESTIONS.find(x => x.id === id);
    wrong += '<div class="card" style="margin-top:8px">' +
      '<span class="label">' + realmLabel(q.r) + '</span>' +
      '<p style="font-weight:600;margin:4px 0 0">' + esc(q.q) + '</p>' +
      '<p style="margin:6px 0 0;color:var(--green);font-size:13.5px">Answer: ' + "ABCD"[q.k] + ' · ' + esc(q.o[q.k]) + '</p>' +
      '<p class="dim" style="margin:4px 0 0;font-size:13px">' + esc(q.why) + '</p></div>';
  });

  return {
    html: '<div class="sect" style="margin-top:10px">' +
        '<div class="kicker">Quick battle · finished</div>' +
        '<h2 style="font-size:26px;margin:4px 0 10px">' + Q.score + ' of ' + Q.picks.length + '</h2>' +
        '<div class="stats" style="margin-top:0">' +
          '<div class="stat"><b>' + pct + '%</b><small>Score</small></div>' +
          '<div class="stat"><b>+' + Q.xp + '</b><small>XP earned</small></div>' +
          '<div class="stat"><b>' + Q.best + '</b><small>Best combo</small></div>' +
        '</div>' +
        '<p class="dim" style="margin:12px 0 0">' +
          (pct >= 90 ? "Steady. Keep the working on paper, not in your head."
           : pct >= 60 ? "Closer than it looks. Read the trap lines in the chapter notes."
           : "Start with the notes, then come back. Guessing teaches nothing.") + '</p>' +
        '<div class="btnrow">' +
          '<button class="btn primary" data-act="again" style="flex:1">Ten more</button>' +
          '<button class="btn ghost" data-act="tab" data-to="codex">Read the notes</button>' +
        '</div>' +
      '</div>' +
      (wrong ? '<div class="sect"><div class="sect-h"><h2>Worth another look</h2></div>' + wrong + '</div>' : ''),
    actions: {
      again: () => { startQuick(10, null); go("quick", null, "replace"); }
    }
  };
}

/* ---------------- the paper ---------------- */

let E = null;
const PAPER_MINUTES = 60;
const PAPER_SIZE = 40;

function startExam(){
  const idx = shuffle(QUESTIONS.map((_, i) => i)).slice(0, Math.min(PAPER_SIZE, QUESTIONS.length));
  E = { picks: idx, answers: new Array(idx.length).fill(-1), i: 0, sel: -1,
        left: PAPER_MINUTES * 60, done: false, score: 0, xp: 0 };
}

SCREENS.exam = () => {
  if (!E || E.done) startExam();
  return examQuestion();
};

function clockText(sec){
  sec = Math.max(0, sec);
  const m = Math.floor(sec / 60), s = sec % 60;
  return m + ":" + (s < 10 ? "0" : "") + s;
}

function examQuestion(){
  const q = QUESTIONS[E.picks[E.i]];
  const answered = E.answers.filter(a => a >= 0).length;

  return {
    html: '<div class="qhead" style="margin-top:6px">' +
        '<span>The paper</span><span class="sp"></span>' +
        '<span id="clock">' + clockText(E.left) + '</span></div>' +
      '<div class="timer' + (E.left < 300 ? " low" : "") + '" id="ebar" style="margin-top:8px"><i id="efill" style="width:' + (E.left / (PAPER_MINUTES * 60) * 100) + '%"></i></div>' +
      '<div class="qhead" style="margin-top:10px"><span>' + (E.i + 1) + ' / ' + E.picks.length + '</span>' +
        '<span class="sp"></span><span id="answered">' + answered + ' answered</span></div>' +
      '<div class="qcard">' +
        '<p class="qstem">' + esc(q.q) + '</p>' +
        q.o.map((o, i) => '<button class="opt" data-act="choose" data-i="' + i + '">' +
          '<span class="k">' + "ABCD"[i] + '</span><span>' + esc(o) + '</span></button>').join("") +
      '</div>' +
      '<div class="btnrow">' +
        '<button class="btn ghost" data-act="skip">Skip</button>' +
        '<button class="btn ghost" data-act="handin">Hand in</button>' +
      '</div>',
    mount: () => {
      tick = setInterval(() => {
        E.left--;
        const c = document.getElementById("clock");
        const f = document.getElementById("efill");
        if (c) c.textContent = clockText(E.left);
        if (f) f.style.width = Math.max(0, E.left / (PAPER_MINUTES * 60) * 100) + "%";
        if (E.left <= 0){ finishExam(); }
      }, 1000);
    },
    actions: {
      choose: d => {
        E.answers[E.i] = Number(d.i);
        sfx("tap");
        advanceExam();
      },
      skip: () => { E.answers[E.i] = -1; advanceExam(); },
      handin: () => {
        if (confirm("Hand the paper in now? Unanswered questions score nothing.")) finishExam();
      }
    }
  };
}

function advanceExam(){
  E.i++;
  if (E.i >= E.picks.length) finishExam();
  else render();
}

function finishExam(){
  if (E.done) return;
  if (tick){ clearInterval(tick); tick = null; }
  if (E.i < E.picks.length && !E.done){
    /* any unanswered questions in the part not reached count as skipped */
  }
  E.done = true;

  const n = E.picks.length;
  let score = 0;
  E.picks.forEach((qi, i) => { if (E.answers[i] === QUESTIONS[qi].k) score++; });

  const pct = n ? Math.round(100 * score / n) : 0;
  const xp = score * 7 + (pct >= 80 ? 30 : 0);
  E.score = score; E.pct = pct; E.xp = xp;

  S.exams++;
  if (n > 0 && (S.bestTotal === 0 || score / n > S.best / S.bestTotal)){
    S.best = score; S.bestTotal = n;
  }
  addXp(xp);
  save();
  checkBadges();
  sfx("level");
  go("examResult", null, "replace");
}

SCREENS.examResult = () => {
  const n = E.picks.length;
  const answered = E.answers.filter(a => a >= 0).length;
  const wrong = E.picks.filter((qi, i) => E.answers[i] !== QUESTIONS[qi].k).length;

  return {
    html: '<div class="sect" style="margin-top:10px">' +
        '<div class="kicker">The paper · marked</div>' +
        '<h2 style="font-size:26px;margin:4px 0 4px">' + E.score + ' / ' + n + '</h2>' +
        '<div class="stats" style="margin-top:8px">' +
          '<div class="stat"><b>' + E.pct + '%</b><small>Score</small></div>' +
          '<div class="stat"><b>+' + E.xp + '</b><small>XP earned</small></div>' +
          '<div class="stat"><b>' + answered + '</b><small>Answered</small></div>' +
        '</div>' +
        '<div class="card" style="margin-top:12px">' +
          '<span class="label">How it reads</span>' +
          '<p>' + (E.pct >= 80 ? "A strong paper. Walk the review anyway — the missed marks are the ones you will meet again."
              : E.pct >= 50 ? "Half of it is there. The review list is your next revision session."
              : "The notes first, then this paper again. There is no shame in starting over.") + '</p>' +
        '</div>' +
        '<div class="btnrow">' +
          (wrong ? '<button class="btn primary" data-act="review" style="flex:1">Review ' + wrong + ' missed</button>' : '') +
          '<button class="btn ghost" data-act="again">New paper</button>' +
          '<button class="btn ghost" data-act="home">Home</button>' +
        '</div>' +
      '</div>',
    actions: {
      review: () => go("examReview"),
      again: () => { startExam(); go("exam", null, "replace"); },
      home: () => go("home", null, "replace")
    }
  };
};

SCREENS.examReview = () => {
  let html = '<div class="sect" style="margin-top:10px"><div class="sect-h"><h2>Review</h2><span>your answers, marked</span></div>';
  let count = 0;

  E.picks.forEach((qi, i) => {
    const q = QUESTIONS[qi];
    const a = E.answers[i];
    if (a === q.k) return;
    count++;
    html += '<div class="card" style="margin-top:10px">' +
      '<span class="label">' + realmLabel(q.r) + '</span>' +
      '<p style="font-weight:600;margin:6px 0 8px">' + esc(q.q) + '</p>' +
      '<p style="margin:2px 0;font-size:13.5px;color:' + (a < 0 ? "var(--amber)" : "var(--red)") + '">' +
        (a < 0 ? "Skipped" : "You chose " + "ABCD"[a] + " · " + esc(q.o[a])) + '</p>' +
      '<p style="margin:2px 0;font-size:13.5px;color:var(--green)">Answer: ' + "ABCD"[q.k] + ' · ' + esc(q.o[q.k]) + '</p>' +
      '<p class="dim" style="margin:8px 0 0;font-size:13px">' + esc(q.why) + '</p>' +
    '</div>';
  });

  if (!count) html += '<div class="card"><p>A clean paper — nothing to review.</p></div>';
  html += '<div class="btnrow"><button class="btn primary wide" data-act="back">Back to the result</button></div></div>';

  return { html };
};

/* ---------------- rank ---------------- */

SCREENS.rank = () => {
  const li = levelInfo(S.xp);
  const pct = Math.min(100, 100 * li.into / li.need);
  const acc = accuracy();

  let chapters = "";
  REALMS.forEach((R, r) => {
    const st = chapterStats(r);
    const p = st.tried ? Math.round(100 * st.right / st.tried) : 0;
    chapters += '<div class="row" style="cursor:default">' +
      '<span><span class="t" style="font-size:13.5px">F' + R.form + ' ch' + R.ch + ' · ' + esc(R.title) + '</span>' +
      meter(p) +
      '<span class="s">' + (st.tried ? st.right + "/" + st.tried + " · " + p + "%" : "not started") + '</span></span>' +
      '<span class="s">' + (S.notes[r] ? "read" : "") + '</span></div>';
  });

  let badges = "";
  BADGES.forEach(b => {
    const on = !!S.badges[b.id];
    badges += '<div class="badge ' + (on ? "on" : "off") + '" title="' + esc(b.name) + '">' +
      '<span class="g">' + b.g + '</span><span>' + esc(b.name) + '</span></div>';
  });

  return {
    html: '<div class="sect" style="margin-top:10px">' +
        '<div class="kicker">Your record</div>' +
        '<h2 style="font-size:22px;margin:4px 0 12px">' + li.title + ' · level ' + li.lv + '</h2>' +
        '<div class="big-lv">' + ringHTML(pct) +
          '<div style="flex:1"><div class="mono" style="font-size:13px;color:var(--dim)">' + S.xp + ' XP total</div>' +
            '<div style="font-weight:600;margin:2px 0 4px">' + li.into + ' / ' + li.need + ' to level ' + (li.lv + 1) + '</div>' +
            meter(pct) +
            '<div class="mono" style="font-size:11.5px;color:var(--dim);margin-top:6px">' +
              S.totals.tried + ' answered · ' + acc + '% right · best combo ' + S.bestCombo + '</div>' +
          '</div>' +
        '</div>' +
      '</div>' +

      '<div class="sect"><div class="sect-h"><h2>Badges</h2><span>' +
        Object.keys(S.badges).length + " / " + BADGES.length + '</span></div>' +
        '<div class="badges">' + badges + '</div></div>' +

      '<div class="sect"><div class="sect-h"><h2>Chapter mastery</h2><span>right out of tried</span></div>' +
        '<div class="rows">' + chapters + '</div></div>' +

      '<div class="sect"><div class="sect-h"><h2>The record</h2></div>' +
        '<div class="card">' +
          '<p class="dim" style="margin:0">Papers sat: ' + S.exams +
            (S.bestTotal ? " · best " + S.best + "/" + S.bestTotal : "") + '</p>' +
          '<p class="dim" style="margin:4px 0 0">Solved relationships: ' + Object.keys(S.solved).length + " / " + FORMULAS.length + '</p>' +
          '<p class="dim" style="margin:4px 0 0">Notes read: ' + Object.keys(S.notes).length + " / 13</p>" +
          '<div class="btnrow"><button class="btn danger" data-act="reset">Clear progress</button></div>' +
        '</div>' +
      '</div>',
    actions: {
      reset: () => {
        if (!confirm("Clear every point of progress? This cannot be undone.")) return;
        S = clone(FRESH);
        save();
        toast("Progress cleared");
        go("home", null, "replace");
      }
    }
  };
};

/* ---------------- options ---------------- */

function optionsHTML(q, chosen, reveal){
  return q.o.map((o, i) => {
    let cls = "opt";
    if (reveal){
      if (i === q.k) cls += " right";
      else if (i === chosen) cls += " wrong";
    }
    return '<button class="' + cls + '" data-act="answer" data-i="' + i + '"' + (reveal ? " disabled" : "") + '>' +
      '<span class="k">' + "ABCD"[i] + '</span><span>' + esc(o) + '</span></button>';
  }).join("");
}

/* ---------------- global actions ---------------- */

const COMMON = {
  back: () => back(),
  rank: () => go("rank"),
  mute: () => { S.mute = !S.mute; save(); render(); if (!S.mute) beep(660, .06); },
  tab: d => {
    const to = d.to;
    if (to === "home"){ go("home"); return; }
    if (to === "quick" && Q && Q.done){ startQuick(10, null); go("quick"); return; }
    if (cur.name === to){ render(); return; }
    go(to);
  }
};

document.addEventListener("click", e => {
  const b = e.target.closest("[data-act]");
  if (!b) return;
  const act = b.dataset.act;
  const fn = actions[act] || COMMON[act];
  if (fn){ e.preventDefault(); fn(b.dataset, b); }
});

/* keyboard: Enter to solve, 1–4 or A–D to answer, Enter to move on */
document.addEventListener("keydown", e => {
  const typing = e.target && e.target.tagName === "INPUT";
  if (typing){
    if (e.key === "Enter" && actions.solve){ e.preventDefault(); actions.solve(); }
    return;
  }
  const k = e.key.toLowerCase();
  if (e.metaKey || e.ctrlKey || e.altKey) return;

  if (cur.name === "quick" && Q && !Q.done){
    if (!Q.reveal && "1234".indexOf(k) >= 0){ e.preventDefault(); answerQuick(Number(k) - 1); return; }
    if (!Q.reveal && "abcd".indexOf(k) >= 0){ e.preventDefault(); answerQuick("abcd".indexOf(k)); return; }
    if (Q.reveal && (e.key === "Enter" || e.key === " ")){ e.preventDefault(); actions.next(); }
    return;
  }
  if (cur.name === "exam" && E && !E.done){
    if ("1234".indexOf(k) >= 0){ e.preventDefault(); actions.choose({ i:String(Number(k) - 1) }); return; }
    if ("abcd".indexOf(k) >= 0){ e.preventDefault(); actions.choose({ i:String("abcd".indexOf(k)) }); }
  }
});

/* ---------------- start ---------------- */

load();
cur = { name:"home", arg:null };
render();
