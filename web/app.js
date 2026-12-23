// =====================================================================
// GACHA-OPT dashboard (Module 4 - UI & Integration)
// Every number shown here is computed by the C++ engine through /api/<cmd>.
// =====================================================================

const $ = id => document.getElementById(id);
const pct = v => {
  const p = v * 100;
  if (p > 99.9 && p < 100) return p.toFixed(2) + "%";
  if (p > 0 && p < 0.1) return "<0.1%";
  return p.toFixed(1) + "%";
};
const debounce = (fn, ms = 120) => { let t; return (...a) => { clearTimeout(t); t = setTimeout(() => fn(...a), ms); }; };

async function api(cmd, args = []) {
  const res = await fetch("/api/" + cmd, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ args })
  });
  const json = await res.json();
  if (!json.ok) throw new Error(json.error || "engine error");
  return json;
}

function toast(msg) {
  const t = $("toast");
  t.textContent = msg;
  t.classList.add("show");
  setTimeout(() => t.classList.remove("show"), 3500);
}

function setRing(ringId, textId, value) {
  $(ringId).style.setProperty("--p", (value * 100).toFixed(1));
  $(textId).textContent = pct(value);
}

// ---------------- tabs ----------------
document.querySelectorAll(".tab").forEach(btn => btn.addEventListener("click", () => {
  document.querySelectorAll(".tab").forEach(b => b.classList.toggle("active", b === btn));
  document.querySelectorAll(".page").forEach(p => p.classList.toggle("active", p.id === btn.dataset.tab));
  const tab = btn.dataset.tab;
  if (tab === "odds") updateOdds();
  if (tab === "multi") updateMulti();
  if (tab === "planner") updatePlan();
  if (tab === "wish" && W.lastLuck) drawLuck(W.lastLuck);
}));

// =====================================================================
// 1) WISH SIMULATOR  -> Module 3 (PRNG + randomizer + Luck Judge)
// =====================================================================
const FEATURED = { name: "Aurora", emoji: "🌅" };
const STD5 = [
  { name: "Kael", emoji: "⚔️" }, { name: "Seraphine", emoji: "🌙" }, { name: "Draven", emoji: "🔥" },
  { name: "Lyra", emoji: "🎵" }, { name: "Orion", emoji: "🏹" }
];
const FOUR = [
  { name: "Mira", emoji: "🌸" }, { name: "Juno", emoji: "⚡" }, { name: "Felix", emoji: "🦊" },
  { name: "Nyx", emoji: "🦇" }, { name: "Rowan", emoji: "🌿" }, { name: "Iris", emoji: "💧" }
];
const THREE = [
  { name: "Iron Sword", emoji: "🗡️" }, { name: "Oak Bow", emoji: "🏹" }, { name: "Old Tome", emoji: "📘" },
  { name: "Hunting Spear", emoji: "🔱" }, { name: "Wooden Shield", emoji: "🛡️" }
];
const VERDICT_EMOJI = { "Very Lucky": "🌟", "Lucky": "🍀", "Average": "😐", "Unlucky": "🌧️", "Very Unlucky": "💀" };

let W = {};

function newSession(seed) {
  W = {
    rng: seed >>> 0, pity: 0, guarantee: 0, pity4: 0, // engine state
    huntPulls: 0, huntG: 0, huntP: 0,                 // luck-judge tracking
    total: 0, featured: 0, lost: 0, four: 0, history: [], lastLuck: null
  };
  $("results").innerHTML = '<p class="placeholder">Make a wish to see your pulls ✨</p>';
  $("history").innerHTML = '<li class="placeholder">No 4★ or 5★ yet.</li>';
  $("luckBox").innerHTML = '<p class="placeholder">Get Aurora to see how lucky you were compared with the exact DP odds.</p>';
  const c = $("luckChart"); c._cfg = null; c.getContext("2d").clearRect(0, 0, c.width, c.height);
  renderWishState();
}

// display only - the real rule lives in engine/gacha_rules.hpp
function displayRate(pity) {
  const pull = pity + 1;
  if (pull >= 90) return 1;
  if (pull >= 74) return Math.min(1, 0.006 + 0.06 * (pull - 73));
  return 0.006;
}

function renderWishState() {
  $("pityText").textContent = `${W.pity} / 90`;
  $("pityFill").style.width = (W.pity / 90 * 100) + "%";
  $("pityFill").classList.toggle("soft", W.pity >= 73);
  $("rateText").textContent = pct(displayRate(W.pity));
  const g = $("guaranteeText");
  g.textContent = W.guarantee ? "Guaranteed!" : "Coin flip";
  g.classList.toggle("on", !!W.guarantee);
  $("pity4Text").textContent = `${W.pity4} / 10`;
  $("stTotal").textContent = W.total;
  $("stGems").textContent = (W.total * 160).toLocaleString();
  $("stFeatured").textContent = W.featured;
  $("stLost").textContent = W.lost;
  $("stFour").textContent = W.four;
  $("stHunt").textContent = W.huntPulls;
}

function pickItem(r, index) {
  if (r.rarity === 5) return r.featured ? FEATURED : STD5[index % STD5.length];
  if (r.rarity === 4) return FOUR[(index * 7) % FOUR.length];
  return THREE[(index * 3) % THREE.length];
}

async function wish(count) {
  $("wish1").disabled = $("wish10").disabled = true;
  try {
    const r = await api("wish", [W.rng, W.pity, W.guarantee, W.pity4, W.huntPulls, W.huntG, W.huntP, count]);
    const startIndex = W.total;
    Object.assign(W, r.state);

    const has5 = r.results.some(x => x.rarity === 5);
    if (has5) { const f = $("flash"); f.classList.remove("go"); void f.offsetWidth; f.classList.add("go"); }

    const box = $("results");
    box.innerHTML = "";
    r.results.forEach((res, i) => {
      const n = startIndex + i + 1;
      const item = pickItem(res, n);
      W.total = n;
      if (res.rarity === 5) res.featured ? W.featured++ : W.lost++;
      if (res.rarity === 4) W.four++;

      const card = document.createElement("div");
      card.className = `wcard r${res.rarity}` + (res.lost5050 ? " lost" : "");
      card.style.animationDelay = (has5 ? 0.6 : 0) + i * 0.08 + "s";
      card.innerHTML =
        (res.rarity === 5 ? `<span class="note">${res.featured ? "Limited" : "Lost 50/50"}</span>` : "") +
        `<span class="emoji">${item.emoji}</span><span class="name">${item.name}</span>` +
        `<span class="stars-row">${"★".repeat(res.rarity)}</span>`;
      card.title = `Pull #${n} · pity pull ${res.pullNumber} · 5★ chance ${pct(res.rate)}`;
      box.appendChild(card);

      if (res.rarity >= 4) {
        let note = res.rarity === 5 ? (res.featured ? "featured" : "lost 50/50") : "";
        if (res.luck) note += ` · ${res.luck.pulls} pulls`;
        W.history.unshift({ n, rarity: res.rarity, name: item.name, note });
      }
      if (res.luck) W.lastLuck = res.luck;
    });
    W.history = W.history.slice(0, 100);
    renderHistory();
    renderWishState();
    if (r.results.some(x => x.luck)) drawLuck(W.lastLuck);
  } catch (e) {
    toast("⚠️ " + e.message);
  } finally {
    $("wish1").disabled = $("wish10").disabled = false;
  }
}

function renderHistory() {
  if (!W.history.length) return;
  $("history").innerHTML = W.history.map(h =>
    `<li><span class="h${h.rarity}">${"★".repeat(h.rarity)} ${h.name}</span><small>#${h.n} ${h.note}</small></li>`
  ).join("");
}

function drawLuck(L) {
  $("luckBox").innerHTML = `
    <div class="verdict">${VERDICT_EMOJI[L.verdict] || ""} ${L.verdict}</div>
    <div class="big">Got Aurora in <b>${L.pulls}</b> pulls, luckier than <b>${pct(L.luckierThan)}</b> of players
    (median ${L.median})</div>`;
  drawChart($("luckChart"), {
    series: [{ data: L.cdf, color: "#f5c451", label: "Chance", fill: true, tipFormat: pct }],
    yMax: 1, yFormat: v => Math.round(v * 100) + "%", tipTitle: "pulls",
    markers: [{ x: L.median, label: "median", color: "#4fe3d6" }],
    points: [{ x: L.pulls, y: L.cdfAtPulls, color: "#ff6fae", label: "you" }]
  });
}

$("wish1").onclick = () => wish(1);
$("wish10").onclick = () => wish(10);
$("resetBtn").onclick = () => newSession(Number($("seedInput").value) || 0);

// presets: start a new session from a chosen pity / guarantee (great for demos)
document.querySelectorAll("[data-wish]").forEach(btn => btn.addEventListener("click", () => {
  const [pity, g] = btn.dataset.wish.split(",").map(Number);
  newSession(Number($("seedInput").value) || 0);
  W.pity = W.huntP = pity;
  W.guarantee = W.huntG = g;
  renderWishState();
  toast(`Starting at pity ${pity}${g ? " with guarantee" : ""}. Try a 10-pull!`);
}));
const startSeed = Math.floor(Math.random() * 1e9);
$("seedInput").value = startSeed;
newSession(startSeed);

// =====================================================================
// 2) ODDS CALCULATOR  -> Module 1 (exact DP) + Monte-Carlo check
// =====================================================================
let oddsData = null, mcData = null, oddsReq = 0;

function oddsParams() {
  return {
    pity: +$("oPity").value, copies: +$("oCopies").value,
    budget: +$("oBudget").value, g: $("oGuarantee").checked ? 1 : 0
  };
}

async function updateOdds() {
  const p = oddsParams();
  $("oPityVal").textContent = p.pity;
  $("oCopiesVal").textContent = `${p.copies} (C${p.copies - 1})`;
  $("oBudgetVal").textContent = p.budget;
  const key = `${p.copies},${p.g},${p.pity}`;
  if (mcData && mcData.key !== key) {
    mcData = null;
    $("mcText").textContent = "Runs the wish randomizer (Module 3) to show how low trials look noisy while Exact DP is instant and exact.";
    $("oddsChartTitle").textContent = "Exact DP Probability Graph (CDF & PMF)";
    $("oddsChartDesc").textContent = "Exact cumulative success curve (gold) and per-pull probability bars (purple) from Module 1's DP.";
  }

  const id = ++oddsReq;
  try {
    const r = await api("dp", [p.copies, p.g, p.pity, p.budget]);
    if (id !== oddsReq) return; // a newer request already started
    oddsData = r;
    setRing("oRing", "oChance", r.chance);
    $("oP50").textContent = r.p50;
    $("oP90").textContent = r.p90;
    $("oP99").textContent = r.p99;
    $("oExp").textContent = r.expected.toFixed(1);
    $("oMeta").textContent = `Worst case ${r.maxPulls} pulls · total probability ${r.total.toFixed(6)} · DP solved in ${r.timeMs.toFixed(2)} ms`;
    drawOdds();
  } catch (e) { toast("⚠️ " + e.message); }
}

function drawOdds() {
  if (!oddsData) return;
  const r = oddsData, p = oddsParams();
  const maxPmf = Math.max(...r.pmf) || 1;
  const scale = 0.9 / maxPmf; // draw the PMF bars on the same 0-100% axis
  const series = [
    { data: r.pmf.map(v => v * scale), color: "#b07cff", bars: true, label: "On this pull", tipFormat: v => pct(v / scale) },
    { data: r.cdf, color: "#f5c451", width: 3, fill: true, label: "Within N pulls", tipFormat: pct }
  ];
  if (mcData) series.push({ data: mcData.cdf, color: "#4fe3d6", dashed: true, label: "Simulated", tipFormat: pct });
  drawChart($("oddsChart"), {
    series, yMax: 1, yFormat: v => Math.round(v * 100) + "%", xLabel: "number of pulls", tipTitle: "pulls",
    markers: [
      { x: p.budget, label: "budget", color: "#ff6fae" },
      { x: r.p50, label: "50%", color: "#4fe3d6" },
      { x: r.p90, label: "90%", color: "#5be38b" }
    ]
  });
}

const updateOddsSoon = debounce(updateOdds);
["oPity", "oCopies", "oBudget", "oGuarantee"].forEach(id => $(id).addEventListener("input", updateOddsSoon));

// presets: data-odds = "pity,copies,budget,guarantee"
document.querySelectorAll("[data-odds]").forEach(btn => btn.addEventListener("click", () => {
  const [pity, copies, budget, g] = btn.dataset.odds.split(",").map(Number);
  $("oPity").value = pity;
  $("oCopies").value = copies;
  $("oBudget").value = budget;
  $("oGuarantee").checked = !!g;
  document.querySelectorAll("[data-odds]").forEach(b => b.classList.toggle("active", b === btn));
  updateOdds();
}));

$("mcBtn").onclick = async () => {
  const p = oddsParams();
  const trials = +$("mcTrials").value || 20000;
  $("mcBtn").disabled = true;
  try {
    const r = await api("simulate", [p.copies, p.g, p.pity, trials, Math.floor(Math.random() * 1e9)]);
    mcData = { key: `${p.copies},${p.g},${p.pity}`, cdf: r.cdf };
    const dpTime = oddsData ? oddsData.timeMs.toFixed(2) : "—";
    $("mcText").innerHTML = `Simulated avg <b>${r.meanSim.toFixed(1)}</b> vs exact <b>${r.meanExact.toFixed(1)}</b> · ` +
      `max curve gap <b>${(r.maxGap * 100).toFixed(2)}%</b> · MC <b>${r.timeMs.toFixed(1)} ms</b> vs DP <b>${dpTime} ms</b>`;
    $("oddsChartTitle").textContent = `Exact DP vs Monte Carlo Simulation Graph (${trials.toLocaleString()} Trials)`;
    $("oddsChartDesc").textContent = "Overlays Module 3's Monte Carlo empirical CDF (dashed cyan) on Module 1's exact DP curve (gold) to verify both match.";
    drawOdds();
  } catch (e) { toast("⚠️ " + e.message); }
  $("mcBtn").disabled = false;
};

// =====================================================================
// 3) MULTI-BANNER  -> Module 1 per banner, merged by Module 2 (D&C)
// =====================================================================
const COLORS = ["#ff6fae", "#5aa9f7", "#5be38b", "#b07cff", "#ff9d3c"];
let banners = [
  { name: "Aurora (character)", type: "char", copies: 1, g: 0, pity: 0 },
  { name: "Starfall Bow (weapon)", type: "weapon", copies: 1, g: 0, pity: 20 }
];
let multiReq = 0;

function renderBannerList() {
  $("bannerList").innerHTML = banners.map((b, i) => `
    <div class="brow" style="--c:${COLORS[i]}">
      <div><small>Banner</small><input type="text" data-i="${i}" data-k="name" value="${b.name.replace(/"/g, "&quot;")}"></div>
      <div><small>Rules</small><select data-i="${i}" data-k="type"><option value="char" ${b.type === "char" ? "selected" : ""}>Char (90)</option><option value="weapon" ${b.type === "weapon" ? "selected" : ""}>Weapon (80)</option></select></div>
      <div><small>Copies</small><select data-i="${i}" data-k="copies">${[1, 2, 3, 4, 5, 6, 7].map(c => `<option ${c === b.copies ? "selected" : ""}>${c}</option>`).join("")}</select></div>
      <div><small>Pity</small><input type="number" min="0" max="${b.type === "weapon" ? 79 : 89}" data-i="${i}" data-k="pity" value="${b.pity}"></div>
      <button class="del" data-del="${i}" title="Remove">✕</button>
      <label class="gcheck"><input type="checkbox" data-i="${i}" data-k="g" ${b.g ? "checked" : ""}> guaranteed next 5★</label>
    </div>`).join("");
}

$("bannerList").addEventListener("input", e => {
  const i = e.target.dataset.i, k = e.target.dataset.k;
  if (i === undefined) return;
  if (k === "name") banners[i].name = e.target.value;
  else if (k === "type") {
    banners[i].type = e.target.value;
    const maxP = banners[i].type === "weapon" ? 79 : 89;
    if (banners[i].pity > maxP) banners[i].pity = maxP;
    renderBannerList();
  }
  else if (k === "g") banners[i].g = e.target.checked ? 1 : 0;
  else {
    const maxP = banners[i].type === "weapon" ? 79 : 89;
    banners[i][k] = Math.max(0, Math.min(k === "pity" ? maxP : 7, parseInt(e.target.value) || 0));
  }
  if (k === "name") drawMulti(); else updateMultiSoon();
});
$("bannerList").addEventListener("click", e => {
  if (e.target.dataset.del === undefined) return;
  if (banners.length === 1) return toast("Keep at least one banner");
  banners.splice(+e.target.dataset.del, 1);
  renderBannerList(); updateMulti();
});
$("addBanner").onclick = () => {
  if (banners.length >= 5) return toast("Up to 5 banners");
  banners.push({ name: `Banner ${banners.length + 1}`, type: "char", copies: 1, g: 0, pity: 0 });
  renderBannerList(); updateMulti();
};

let multiData = null;
async function updateMulti() {
  const budget = +$("mBudget").value;
  const cap = $("mCap").checked ? 1 : 0;
  $("mBudgetVal").textContent = budget;
  const args = [budget, cap, banners.length];
  banners.forEach(b => args.push(b.type || "char", Math.max(1, b.copies), b.g, b.pity));
  const id = ++multiReq;
  try {
    const r = await api("multi", args);
    if (id !== multiReq) return;
    multiData = r;
    setRing("mRing", "mChance", r.chance);
    $("mP50").textContent = r.p50 < 0 ? "—" : r.p50;
    $("mP90").textContent = r.p90 < 0 ? "—" : r.p90;
    $("mP99").textContent = r.p99 < 0 ? "—" : r.p99;
    $("mMeta").textContent = `${banners.length} banner(s) · ${r.capped ? `truncated at ${r.maxPulls}` : `worst case ${r.maxPulls}`} pulls · D&C+FFT in ${r.timeMs.toFixed(2)} ms`;
    drawMulti();
  } catch (e) { toast("⚠️ " + e.message); }
}

function drawMulti() {
  if (!multiData) return;
  const series = multiData.banners.map((b, i) => ({
    data: b.cdf, color: COLORS[i], width: 1.5, label: banners[i] ? banners[i].name : "", tipFormat: pct
  }));
  series.push({ data: multiData.cdf, color: "#f5c451", width: 3.5, fill: true, label: "ALL banners", tipFormat: pct });
  drawChart($("multiChart"), {
    series, yMax: 1, yFormat: v => Math.round(v * 100) + "%", xLabel: "total pulls", tipTitle: "pulls",
    markers: [{ x: +$("mBudget").value, label: "budget", color: "#fff" }]
  });
  $("multiLegend").innerHTML = `<span class="lg gold"></span>All banners combined ` +
    banners.map((b, i) => `<span class="lg" style="background:${COLORS[i]}"></span>${b.name}`).join(" ");
}

const updateMultiSoon = debounce(updateMulti);
$("mBudget").addEventListener("input", updateMultiSoon);
$("mCap").addEventListener("input", updateMulti);
renderBannerList();

const MULTI_PRESETS = {
  charWeapon: { budget: 250, list: [
    { name: "Aurora (character)", type: "char", copies: 1, g: 0, pity: 0 },
    { name: "Starfall Bow (weapon)", type: "weapon", copies: 1, g: 0, pity: 20 }] },
  twoChars: { budget: 400, list: [
    { name: "Aurora (character)", type: "char", copies: 1, g: 0, pity: 0 },
    { name: "Kael (character)", type: "char", copies: 1, g: 1, pity: 10 },
    { name: "Starfall Bow (weapon)", type: "weapon", copies: 1, g: 0, pity: 0 }] },
  whale: { budget: 700, list: [
    { name: "Aurora C2 (3 copies)", type: "char", copies: 3, g: 0, pity: 0 },
    { name: "Starfall Bow (weapon)", type: "weapon", copies: 1, g: 0, pity: 0 }] }
};
document.querySelectorAll("[data-multi]").forEach(btn => btn.addEventListener("click", () => {
  const p = MULTI_PRESETS[btn.dataset.multi];
  banners = p.list.map(b => ({ ...b }));
  $("mBudget").value = p.budget;
  document.querySelectorAll("[data-multi]").forEach(b => b.classList.toggle("active", b === btn));
  renderBannerList();
  updateMulti();
}));

// =====================================================================
// 4) BUDGET PLANNER  -> 0/1 knapsack (costs from Module 1)
// =====================================================================
let plans = [
  { name: "Aurora", copies: 1, value: 10 },
  { name: "Kael", copies: 2, value: 7 },
  { name: "Seraphine", copies: 1, value: 6 },
  { name: "Lyra", copies: 1, value: 4 }
];
let planReq = 0;

function renderPlanList() {
  $("planList").innerHTML = plans.map((p, i) => `
    <div class="prow">
      <input type="text" data-i="${i}" data-k="name" value="${p.name.replace(/"/g, "&quot;")}">
      <select data-i="${i}" data-k="copies">${[1, 2, 3, 4, 5, 6, 7].map(c => `<option ${c === p.copies ? "selected" : ""}>${c}</option>`).join("")}</select>
      <input type="number" min="0" max="10" data-i="${i}" data-k="value" value="${p.value}">
      <button class="del" data-del="${i}" title="Remove">✕</button>
    </div>`).join("");
}

$("planList").addEventListener("input", e => {
  const i = e.target.dataset.i, k = e.target.dataset.k;
  if (i === undefined) return;
  plans[i][k] = k === "name" ? e.target.value : Math.max(0, parseInt(e.target.value) || 0);
  updatePlanSoon();
});
$("planList").addEventListener("click", e => {
  if (e.target.dataset.del === undefined) return;
  plans.splice(+e.target.dataset.del, 1);
  renderPlanList(); updatePlan();
});
$("addPlan").onclick = () => {
  if (plans.length >= 10) return toast("Up to 10 characters");
  plans.push({ name: `Character ${plans.length + 1}`, copies: 1, value: 5 });
  renderPlanList(); updatePlan();
};

async function updatePlan() {
  const budget = +$("pBudget").value;
  $("pBudgetVal").textContent = budget;
  const args = [budget, plans.length];
  plans.forEach(p => args.push(p.name.trim() || "Unnamed", Math.min(7, Math.max(1, p.copies)), Math.min(10, p.value)));
  const id = ++planReq;
  try {
    const r = await api("knapsack", args);
    if (id !== planReq) return;
    $("pValue").textContent = r.maxValue;
    $("pUsed").textContent = r.totalWeight;
    $("pLeft").textContent = budget - r.totalWeight;
    const planNote = r.characters.some(c => c.selected)
      ? `<p class="hint">Chance of getting <b>everything selected</b> within ${budget} wishes: <b>${(r.chance * 100).toFixed(1)}%</b>` +
        (r.naiveWeight > r.totalWeight ? ` · combined odds need only ~${r.totalWeight} wishes, not the ${r.naiveWeight} you get by adding separate costs` : "") + `</p>`
      : "";
    $("planResult").innerHTML = planNote + r.characters.map(c => `
      <div class="pcard ${c.selected ? "sel" : ""}">
        <div><b>${c.name.replace(/</g, "&lt;")}</b> <small>· ${c.copies} cop${c.copies > 1 ? "ies" : "y"} · value ${c.value}</small><br>
        <small>needs ~${c.cost} wishes to be 90% sure</small></div>
        <span class="pick">${c.selected ? (c.upgraded ? "✔ Fits (combined odds)" : "✔ Go for it") : "Skip"}</span>
      </div>`).join("") || '<p class="placeholder">Add characters to plan.</p>';
  } catch (e) { toast("⚠️ " + e.message); }
}
const updatePlanSoon = debounce(updatePlan, 200);
$("pBudget").addEventListener("input", updatePlanSoon);
renderPlanList();

// =====================================================================
// 5) BENCHMARKS
// =====================================================================
$("benchBtn").onclick = async () => {
  const btn = $("benchBtn");
  btn.disabled = true; btn.textContent = "Running…";
  try {
    const r = await api("bench");
    drawChart($("benchDp"), {
      series: [{ data: r.dp.map(d => [d.n, d.ms]), color: "#f5c451", width: 3, dots: true, label: "time", tipFormat: v => v.toFixed(3) + " ms" }],
      xLabel: "N = worst-case pulls (copies 1 → 7)", yFormat: v => v.toFixed(1) + " ms", tipTitle: "N"
    });
    $("benchDpTable").innerHTML = `<div class="tr th"><span>Copies</span><span>N</span><span>Time</span><span>Σ prob</span></div>` +
      r.dp.map(d => `<div class="tr"><span>${d.copies}</span><span>${d.n}</span><span>${d.ms.toFixed(3)} ms</span><span>${d.total.toFixed(6)}</span></div>`).join("");

    drawChart($("benchDc"), {
      series: [
        { data: r.dc.map(d => [d.k, d.msDc]), color: "#f5c451", width: 3, dots: true, label: "D&C", tipFormat: v => v.toFixed(3) + " ms" },
        { data: r.dc.map(d => [d.k, d.msSeq]), color: "#4fe3d6", width: 2, dots: true, label: "One-by-one", tipFormat: v => v.toFixed(3) + " ms" }
      ],
      xLabel: "K = number of banners (180 pulls each)", yFormat: v => v.toFixed(1) + " ms", tipTitle: "K"
    });
    $("benchDcTable").innerHTML = `<div class="tr th"><span>K</span><span>Total N</span><span>D&amp;C</span><span>One-by-one</span></div>` +
      r.dc.map(d => `<div class="tr"><span>${d.k}</span><span>${d.n}</span><span>${d.msDc.toFixed(3)} ms</span><span>${d.msSeq.toFixed(3)} ms</span></div>`).join("");
  } catch (e) { toast("⚠️ " + e.message); }
  btn.disabled = false; btn.textContent = "▶ Run benchmarks";
};