// =====================================================================
// GACHA-OPT Interactive Presentation Controller
// - Slide transitions, keyboard/fullscreen/overview controls
// - 3 Live Simulations (Pity Curve, Mulberry32 Wish Sim, DP vs Monte Carlo)
// - Real C++ Benchmark Chart
// - Built-in Edit Mode (contenteditable + drag-and-drop screenshots/code + Save HTML)
// =====================================================================

const $ = id => document.getElementById(id);
const slides = Array.from(document.querySelectorAll(".slide"));
const STORE_TEXT = "gacha_opt_pres_text_v1";
const STORE_MEDIA = "gacha_opt_pres_media_v1";

let current = 0;

function toast(msg) {
  const t = $("toast");
  t.textContent = msg;
  t.classList.add("show");
  clearTimeout(t._tm);
  t._tm = setTimeout(() => t.classList.remove("show"), 3200);
}

// =====================================================================
// 1) SLIDE NAVIGATION, OVERVIEW & FULLSCREEN
// =====================================================================
function go(idx) {
  current = Math.max(0, Math.min(slides.length - 1, idx));
  slides.forEach((s, i) => {
    s.classList.toggle("active", i === current);
    s.classList.toggle("prev", i < current);
  });
  const num = String(current + 1).padStart(2, "0");
  const tot = String(slides.length).padStart(2, "0");
  $("counter").textContent = `${num} / ${tot}`;
  $("progressFill").style.width = ((current + 1) / slides.length * 100) + "%";
  try { history.replaceState(null, "", `#slide-${current + 1}`); } catch (_) {}

  // Render slide-specific canvases when visible
  if (current === 2) drawPityCurve(+$("s3Slider").value);
  if (current === 8) drawMcChart();
  if (current === 11) drawBenchChart();
  updateOverviewActive();
}

$("prevBtn").onclick = () => go(current - 1);
$("nextBtn").onclick = () => go(current + 1);

function buildOverview() {
  $("ovGrid").innerHTML = slides.map((s, i) => `
    <div class="ov-item" data-go="${i}">
      <small>SLIDE ${String(i + 1).padStart(2, "0")}</small>
      <b>${s.dataset.title || "Slide " + (i + 1)}</b>
    </div>`).join("");
  $("ovGrid").addEventListener("click", e => {
    const item = e.target.closest("[data-go]");
    if (!item) return;
    $("overview").classList.remove("open");
    go(+item.dataset.go);
  });
}
function updateOverviewActive() {
  document.querySelectorAll(".ov-item").forEach((el, i) => el.classList.toggle("current", i === current));
}
$("gridBtn").onclick = () => $("overview").classList.toggle("open");
$("fsBtn").onclick = () => {
  if (!document.fullscreenElement) document.documentElement.requestFullscreen?.();
  else document.exitFullscreen?.();
};

document.addEventListener("keydown", e => {
  const editing = document.activeElement && document.activeElement.isContentEditable;
  const inInput = document.activeElement && ["INPUT", "TEXTAREA", "SELECT"].includes(document.activeElement.tagName);
  if (e.key === "Escape") {
    if ($("overview").classList.contains("open")) { $("overview").classList.remove("open"); return; }
    if (document.body.classList.contains("editing")) { toggleEdit(false); return; }
  }
  if (editing || inInput) return;
  if (e.key === "ArrowRight" || e.key === " " || e.key === "PageDown") { e.preventDefault(); go(current + 1); }
  else if (e.key === "ArrowLeft" || e.key === "PageUp") { e.preventDefault(); go(current - 1); }
  else if (e.key === "g" || e.key === "G") { $("overview").classList.toggle("open"); }
  else if (e.key === "f" || e.key === "F") { $("fsBtn").click(); }
  else if (e.key === "e" || e.key === "E") { toggleEdit(); }
});

// =====================================================================
// SHARED MATH: EXACT CHARACTER BANNER RULES & MULBERRY32 PRNG
// =====================================================================
function fiveStarRate(pity) {
  const pull = pity + 1;
  if (pull >= 90) return 1.0;
  if (pull >= 74) return Math.min(1.0, 0.006 + 0.06 * (pull - 73));
  return 0.006;
}

class Mulberry32 {
  constructor(seed) { this.state = seed >>> 0; }
  next() {
    this.state = (this.state + 0x6D2B79F5) >>> 0;
    let t = this.state;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  }
}

// Compute exact DP CDF for C=1, g=0, p=0 once (for Slide 8 Luck Judge & Slide 9 MC comparison)
const EXACT_CDF_C1 = (() => {
  const maxPulls = 180;
  let probs = [new Float64Array(91), new Float64Array(91)];
  probs[0][0] = 1.0;
  const cdf = new Float64Array(maxPulls + 1);
  let running = 0;
  for (let pull = 1; pull <= maxPulls; pull++) {
    const next = [new Float64Array(91), new Float64Array(91)];
    let won = 0;
    for (let p = 0; p < 90; p++) {
      const r = fiveStarRate(p);
      const p0 = probs[0][p];
      if (p0) {
        next[0][p + 1] += p0 * (1 - r);
        next[1][0] += p0 * r * 0.5;
        won += p0 * r * 0.5;
      }
      const p1 = probs[1][p];
      if (p1) {
        next[1][p + 1] += p1 * (1 - r);
        won += p1 * r;
      }
    }
    probs = next;
    running += won;
    cdf[pull] = running;
  }
  return cdf;
})();

function prepCanvas(canvas) {
  const dpr = window.devicePixelRatio || 1;
  const W = canvas.clientWidth || 560, H = canvas.clientHeight || 200;
  canvas.width = W * dpr; canvas.height = H * dpr;
  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, W, H);
  return { ctx, W, H };
}

// =====================================================================
// 2) SIMULATION #1 (SLIDE 3): INTERACTIVE PITY DROP-RATE CURVE
// =====================================================================
function drawPityCurve(pity) {
  const canvas = $("pityCanvas");
  if (!canvas || !canvas.clientWidth) return;
  const { ctx, W, H } = prepCanvas(canvas);
  const pad = { l: 46, r: 16, t: 16, b: 28 };
  const pw = W - pad.l - pad.r, ph = H - pad.t - pad.b;
  const X = p => pad.l + (p / 89) * pw;
  const Y = r => pad.t + ph - r * ph;

  // soft pity shaded region
  ctx.fillStyle = "rgba(245,196,81,0.10)";
  ctx.fillRect(X(73), pad.t, X(89) - X(73), ph);

  // grid
  ctx.strokeStyle = "rgba(255,255,255,0.08)";
  ctx.fillStyle = "#a19ec2";
  ctx.font = "11px Poppins, sans-serif";
  for (let i = 0; i <= 4; i++) {
    const v = i * 0.25, y = Y(v);
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(W - pad.r, y); ctx.stroke();
    ctx.textAlign = "right"; ctx.fillText(Math.round(v * 100) + "%", pad.l - 6, y + 4);
  }
  ctx.textAlign = "center";
  [0, 20, 40, 60, 73, 89].forEach(p => ctx.fillText(String(p + 1), X(p), H - 8));

  // soft pity line
  ctx.strokeStyle = "rgba(245,196,81,0.55)"; ctx.setLineDash([4, 4]);
  ctx.beginPath(); ctx.moveTo(X(73), pad.t); ctx.lineTo(X(73), pad.t + ph); ctx.stroke();
  ctx.setLineDash([]);
  ctx.fillStyle = "#f5c451"; ctx.textAlign = "right"; ctx.fillText("Soft Pity (74)", X(73) - 6, pad.t + 12);

  // curve
  ctx.strokeStyle = "#f5c451"; ctx.lineWidth = 3;
  ctx.beginPath();
  for (let p = 0; p < 90; p++) {
    const x = X(p), y = Y(fiveStarRate(p));
    p ? ctx.lineTo(x, y) : ctx.moveTo(x, y);
  }
  ctx.stroke();

  // active marker
  const rate = fiveStarRate(pity);
  const cx = X(pity), cy = Y(rate);
  ctx.beginPath(); ctx.arc(cx, cy, 10, 0, Math.PI * 2);
  ctx.fillStyle = "rgba(79,227,214,0.28)"; ctx.fill();
  ctx.beginPath(); ctx.arc(cx, cy, 5.5, 0, Math.PI * 2);
  ctx.fillStyle = "#4fe3d6"; ctx.fill();
  ctx.strokeStyle = "#080a1a"; ctx.lineWidth = 2; ctx.stroke();

  // labels
  $("s3PityVal").textContent = pity;
  $("s3NextPull").textContent = pity + 1;
  $("s3RateVal").textContent = (rate * 100).toFixed(1) + "%";
  const z = $("s3Zone");
  if (pity === 89) { z.textContent = "Hard Pity (100%!)"; z.className = "bigo gold"; }
  else if (pity >= 73) { z.textContent = "Soft Pity Ramp"; z.className = "bigo pink"; }
  else { z.textContent = "Base Zone (0.6%)"; z.className = "bigo"; }
}

$("s3Slider").addEventListener("input", e => drawPityCurve(+e.target.value));
document.querySelectorAll("[data-pityjump]").forEach(btn => btn.addEventListener("click", () => {
  $("s3Slider").value = btn.dataset.pityjump;
  drawPityCurve(+btn.dataset.pityjump);
}));

// =====================================================================
// 3) SIMULATION #2 (SLIDE 8): LIVE IN-SLIDE MULBERRY32 WISH SIMULATOR
// =====================================================================
const S8_STD = [{ n: "Kael", e: "⚔️" }, { n: "Seraphine", e: "🌙" }, { n: "Draven", e: "🔥" }];
const S8_4 = [{ n: "Mira", e: "🌸" }, { n: "Juno", e: "⚡" }, { n: "Felix", e: "🦊" }, { n: "Nyx", e: "🦇" }];
const S8_3 = [{ n: "Iron Sword", e: "🗡️" }, { n: "Oak Bow", e: "🏹" }, { n: "Old Tome", e: "📘" }, { n: "Shield", e: "🛡️" }];

let s8 = {};
function resetS8(seed) {
  s8 = { rng: new Mulberry32(seed >>> 0), pity: 0, guar: false, pity4: 0, won: 0, hunt: 0, total: 0 };
  $("s8Cards").innerHTML = "<small>Click <b>Wish ×10</b> to roll live with Mulberry32!</small>";
  $("s8Luck").textContent = `Seed ${seed >>> 0} ready — same seed always gives the exact same pulls.`;
  renderS8();
}
function renderS8() {
  $("s8Pity").textContent = `${s8.pity} / 90`;
  $("s8Guar").textContent = s8.guar ? "Guaranteed!" : "Coin Flip";
  $("s8Guar").style.color = s8.guar ? "var(--gold)" : "var(--cyan)";
  $("s8Rate").textContent = (fiveStarRate(s8.pity) * 100).toFixed(1) + "%";
  $("s8Won").textContent = s8.won;
  $("s8Bar").style.width = (s8.pity / 90 * 100) + "%";
  $("s8Bar").classList.toggle("soft", s8.pity >= 73);
}
function rollS8(count) {
  const box = $("s8Cards");
  box.innerHTML = "";
  let got5 = false;
  for (let i = 0; i < count; i++) {
    s8.total++; s8.hunt++;
    const r = fiveStarRate(s8.pity);
    let rarity = 3, featured = false, lost = false;
    if (s8.rng.next() < r) {
      rarity = 5; got5 = true;
      if (s8.guar || s8.rng.next() < 0.5) { featured = true; s8.guar = false; s8.won++; }
      else { lost = true; s8.guar = true; }
      s8.pity = 0; s8.pity4 = 0;
    } else {
      s8.pity++;
      const r4 = (s8.pity4 + 1 >= 10) ? 1.0 : 0.051;
      if (s8.rng.next() < r4) { rarity = 4; s8.pity4 = 0; }
      else { rarity = 3; s8.pity4++; }
    }
    const item = rarity === 5 ? (featured ? { n: "Aurora", e: "🌅" } : S8_STD[s8.total % S8_STD.length])
      : rarity === 4 ? S8_4[(s8.total * 7) % S8_4.length] : S8_3[(s8.total * 3) % S8_3.length];
    const div = document.createElement("div");
    div.className = `mcard r${rarity}`;
    div.style.animationDelay = (i * 0.06) + "s";
    div.innerHTML = `<span class="em">${item.e}</span><span class="nm">${lost ? "50/50 " : ""}${item.n}</span><span class="st">${"★".repeat(rarity)}</span>`;
    box.appendChild(div);

    if (featured) {
      const idx = Math.min(s8.hunt, 180);
      const prob = EXACT_CDF_C1[idx];
      const luckier = Math.max(0, 1 - prob) * 100;
      const cat = prob < 0.1 ? "🌟 Very Lucky" : prob < 0.3 ? "🍀 Lucky" : prob < 0.7 ? "😐 Average" : prob < 0.9 ? "🌧️ Unlucky" : "💀 Very Unlucky";
      $("s8Luck").innerHTML = `<b>Luck Judge: ${cat}</b> — Aurora in <b>${s8.hunt}</b> pulls (luckier than <b>${luckier.toFixed(1)}%</b> of players, median 80)`;
      s8.hunt = 0;
    }
  }
  if (got5) { const f = $("flash"); f.classList.remove("go"); void f.offsetWidth; f.classList.add("go"); }
  renderS8();
}

$("s8Wish1").onclick = () => rollS8(1);
$("s8Wish10").onclick = () => rollS8(10);
$("s8Soft").onclick = () => { s8.pity = 73; renderS8(); toast("Pity jumped to 73 — next pull is Soft Pity!"); };
$("s8Reset").onclick = () => resetS8(Number($("s8Seed").value) || 0);
resetS8(2026);

// =====================================================================
// 4) SIMULATION #3 (SLIDE 9): LIVE DP VS MONTE CARLO CONVERGENCE
// =====================================================================
let mcEmp = null, mcTrials = 500, mcInfo = "";

function runMcSim(trials) {
  mcTrials = trials;
  const t0 = performance.now();
  const rng = new Mulberry32((Math.random() * 1e9) >>> 0);
  const counts = new Float64Array(181);
  let total = 0;
  for (let t = 0; t < trials; t++) {
    let pity = 0, guar = false, pulls = 0;
    while (pulls < 180) {
      pulls++;
      if (rng.next() < fiveStarRate(pity)) {
        if (guar || rng.next() < 0.5) break;
        guar = true; pity = 0;
      } else { pity++; }
    }
    counts[pulls]++; total += pulls;
  }
  const cdf = new Float64Array(181);
  let run = 0, maxGap = 0;
  for (let i = 0; i <= 180; i++) {
    run += counts[i];
    cdf[i] = run / trials;
    const gap = Math.abs(cdf[i] - EXACT_CDF_C1[i]);
    if (gap > maxGap) maxGap = gap;
  }
  const ms = performance.now() - t0;
  mcEmp = cdf;
  mcInfo = `${trials.toLocaleString()} trials · avg ${(total / trials).toFixed(1)} vs exact 93.4 · max gap ${(maxGap * 100).toFixed(2)}% · ${ms.toFixed(1)} ms`;
  $("s9Stats").textContent = mcInfo;
  $("s9Run500").classList.toggle("active", trials === 500);
  $("s9Run20k").classList.toggle("active", trials === 20000);
  drawMcChart();
}

function drawMcChart() {
  if (!mcEmp) { runMcSim(500); return; }
  const canvas = $("mcCanvas");
  if (!canvas || !canvas.clientWidth) return;
  const { ctx, W, H } = prepCanvas(canvas);
  const pad = { l: 46, r: 16, t: 16, b: 28 };
  const pw = W - pad.l - pad.r, ph = H - pad.t - pad.b;
  const X = n => pad.l + (n / 180) * pw;
  const Y = v => pad.t + ph - v * ph;

  ctx.strokeStyle = "rgba(255,255,255,0.08)";
  ctx.fillStyle = "#a19ec2"; ctx.font = "11px Poppins, sans-serif";
  for (let i = 0; i <= 4; i++) {
    const v = i * 0.25, y = Y(v);
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(W - pad.r, y); ctx.stroke();
    ctx.textAlign = "right"; ctx.fillText(Math.round(v * 100) + "%", pad.l - 6, y + 4);
  }
  ctx.textAlign = "center";
  [0, 36, 72, 108, 144, 180].forEach(n => ctx.fillText(String(n), X(n), H - 8));

  // Exact DP curve (gold)
  ctx.strokeStyle = "#f5c451"; ctx.lineWidth = 3;
  ctx.beginPath();
  for (let n = 0; n <= 180; n++) n ? ctx.lineTo(X(n), Y(EXACT_CDF_C1[n])) : ctx.moveTo(X(n), Y(EXACT_CDF_C1[n]));
  ctx.stroke();

  // Monte Carlo curve (dashed cyan)
  ctx.strokeStyle = "#4fe3d6"; ctx.lineWidth = 2.2; ctx.setLineDash([6, 4]);
  ctx.beginPath();
  for (let n = 0; n <= 180; n++) n ? ctx.lineTo(X(n), Y(mcEmp[n])) : ctx.moveTo(X(n), Y(mcEmp[n]));
  ctx.stroke();
  ctx.setLineDash([]);
}

$("s9Run500").onclick = () => runMcSim(500);
$("s9Run20k").onclick = () => runMcSim(20000);

// =====================================================================
// 5) REAL C++ BENCHMARK CHART (SLIDE 12)
// =====================================================================
function drawBenchChart() {
  const canvas = $("benchCanvas");
  if (!canvas || !canvas.clientWidth) return;
  const { ctx, W, H } = prepCanvas(canvas);
  const pad = { l: 52, r: 18, t: 18, b: 30 };
  const pw = W - pad.l - pad.r, ph = H - pad.t - pad.b;
  const ks = [1, 2, 4, 8, 16, 32];
  const dc = [0.001, 0.042, 0.739, 1.730, 1.787, 4.337];
  const seq = [0.000, 0.027, 0.523, 1.241, 2.981, 13.497];
  const yMax = 15;
  const X = k => pad.l + (k / 32) * pw;
  const Y = v => pad.t + ph - (v / yMax) * ph;

  ctx.strokeStyle = "rgba(255,255,255,0.08)";
  ctx.fillStyle = "#a19ec2"; ctx.font = "11px Poppins, sans-serif";
  for (let i = 0; i <= 5; i++) {
    const v = i * 3, y = Y(v);
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(W - pad.r, y); ctx.stroke();
    ctx.textAlign = "right"; ctx.fillText(v + " ms", pad.l - 6, y + 4);
  }
  ctx.textAlign = "center";
  ks.forEach(k => ctx.fillText("K=" + k, X(k), H - 8));

  const plot = (vals, color) => {
    ctx.strokeStyle = color; ctx.lineWidth = 3;
    ctx.beginPath();
    ks.forEach((k, i) => i ? ctx.lineTo(X(k), Y(vals[i])) : ctx.moveTo(X(k), Y(vals[i])));
    ctx.stroke();
    vals.forEach((v, i) => {
      ctx.beginPath(); ctx.arc(X(ks[i]), Y(v), 4.5, 0, Math.PI * 2);
      ctx.fillStyle = color; ctx.fill();
    });
  };
  plot(seq, "#4fe3d6");
  plot(dc, "#f5c451");

  // endpoint callouts
  ctx.fillStyle = "#4fe3d6"; ctx.textAlign = "right"; ctx.fillText("Naive: 13.50 ms", X(32) - 8, Y(13.5) + 4);
  ctx.fillStyle = "#f5c451"; ctx.fillText("D&C+FFT: 4.34 ms (3.1× faster!)", X(32) - 8, Y(4.34) - 10);
}

// =====================================================================
// 6) EDIT MODE, SCREENSHOT / CODE DROPZONES & SAVE HTML EXPORT
// =====================================================================
let editOn = false;
let activeSlot = null;

function toggleEdit(force) {
  editOn = (typeof force === "boolean") ? force : !editOn;
  document.body.classList.toggle("editing", editOn);
  $("editBtn").classList.toggle("on", editOn);
  document.querySelectorAll("[data-editable]").forEach(el => {
    el.contentEditable = editOn ? "true" : "false";
  });
  toast(editOn ? "✏️ Edit Mode ON — click any outlined text to edit" : "Edit Mode OFF — edits saved automatically");
}
$("editBtn").onclick = () => toggleEdit();

function saveTextEdits() {
  const data = {};
  document.querySelectorAll("[data-editable]").forEach(el => { data[el.dataset.editable] = el.innerHTML; });
  try { localStorage.setItem(STORE_TEXT, JSON.stringify(data)); } catch (_) {}
}
document.addEventListener("input", e => {
  if (e.target && e.target.hasAttribute && e.target.hasAttribute("data-editable")) saveTextEdits();
});

function loadSavedEdits() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORE_TEXT) || "{}");
    Object.entries(saved).forEach(([k, html]) => {
      const el = document.querySelector(`[data-editable="${k}"]`);
      if (el) el.innerHTML = html;
    });
  } catch (_) {}
  try {
    const media = JSON.parse(localStorage.getItem(STORE_MEDIA) || "{}");
    Object.entries(media).forEach(([slot, entry]) => {
      const dz = document.querySelector(`.dropzone[data-slot="${slot}"]`);
      if (dz && entry) renderDropzone(dz, entry);
    });
  } catch (_) {}
}

function saveMediaSlot(slot, entry) {
  try {
    const media = JSON.parse(localStorage.getItem(STORE_MEDIA) || "{}");
    if (entry) media[slot] = entry; else delete media[slot];
    localStorage.setItem(STORE_MEDIA, JSON.stringify(media));
  } catch (_) {
    toast("⚠️ Image is large for localStorage — click Save HTML to keep it permanently!");
  }
}

function renderDropzone(dz, entry) {
  dz.querySelectorAll(".dz-img, .dz-code").forEach(n => n.remove());
  if (!entry) { dz.classList.remove("filled"); return; }
  if (entry.type === "img") {
    const img = document.createElement("img");
    img.className = "dz-img"; img.src = entry.data; img.alt = dz.dataset.slot;
    dz.appendChild(img);
  } else if (entry.type === "code") {
    const pre = document.createElement("pre");
    pre.className = "dz-code"; pre.textContent = entry.data;
    dz.appendChild(pre);
  }
  dz.classList.add("filled");
}

function loadImageFile(dz, file) {
  if (!file || !file.type.startsWith("image/")) return;
  const reader = new FileReader();
  reader.onload = () => {
    const entry = { type: "img", data: reader.result };
    renderDropzone(dz, entry);
    saveMediaSlot(dz.dataset.slot, entry);
    toast("📸 Screenshot added to slot!");
  };
  reader.readAsDataURL(file);
}

document.querySelectorAll(".dropzone").forEach(dz => {
  dz.addEventListener("dragover", e => { e.preventDefault(); dz.classList.add("dragover"); });
  dz.addEventListener("dragleave", () => dz.classList.remove("dragover"));
  dz.addEventListener("drop", e => {
    e.preventDefault(); dz.classList.remove("dragover");
    const file = e.dataTransfer.files && e.dataTransfer.files[0];
    if (file) loadImageFile(dz, file);
  });
  dz.addEventListener("click", e => {
    if (e.target.closest(".dz-clear")) {
      renderDropzone(dz, null);
      saveMediaSlot(dz.dataset.slot, null);
      return;
    }
    if (e.target.closest(".dz-pick-code")) {
      const code = prompt("Paste C++ / JS / Python code snippet to display in this slot:");
      if (code && code.trim()) {
        const entry = { type: "code", data: code };
        renderDropzone(dz, entry);
        saveMediaSlot(dz.dataset.slot, entry);
        toast("💻 Code snippet added!");
      }
      return;
    }
    if (dz.classList.contains("filled")) return;
    activeSlot = dz;
    $("filePicker").value = "";
    $("filePicker").click();
  });
});

$("filePicker").addEventListener("change", e => {
  if (activeSlot && e.target.files && e.target.files[0]) loadImageFile(activeSlot, e.target.files[0]);
});

// Export self-contained edited HTML file
$("saveBtn").onclick = () => {
  const wasEditing = editOn;
  if (wasEditing) toggleEdit(false);
  const clone = document.documentElement.cloneNode(true);
  // Keep clean initial slide state in exported file
  clone.querySelectorAll(".slide").forEach((s, i) => {
    s.classList.toggle("active", i === 0);
    s.classList.remove("prev");
  });
  const html = "<!DOCTYPE html>\n" + clone.outerHTML;
  const blob = new Blob([html], { type: "text/html;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "index.html";
  a.click();
  URL.revokeObjectURL(a.href);
  toast("💾 Downloaded edited index.html — replace presentation/index.html to keep!");
  if (wasEditing) toggleEdit(true);
};

$("resetEditsBtn").onclick = () => {
  if (!confirm("Reset all saved text edits and uploaded screenshots?")) return;
  localStorage.removeItem(STORE_TEXT);
  localStorage.removeItem(STORE_MEDIA);
  location.reload();
};

// =====================================================================
// INIT
// =====================================================================
buildOverview();
loadSavedEdits();
const hashMatch = location.hash.match(/^#slide-(\d+)$/);
go(hashMatch ? Math.max(0, Math.min(slides.length - 1, +hashMatch[1] - 1)) : 0);
window.addEventListener("resize", () => {
  if (current === 2) drawPityCurve(+$("s3Slider").value);
  if (current === 8) drawMcChart();
  if (current === 11) drawBenchChart();
});
