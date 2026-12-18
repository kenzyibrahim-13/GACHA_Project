// Tiny from-scratch line/bar chart on <canvas> (no chart library needed).
//
// drawChart(canvas, {
//   series:  [{ data: [y0, y1, ...] or [[x, y], ...], color, label, width, fill, dashed, bars }],
//   yMax, xLabel, yLabel, yFormat(v), xFormat(v),
//   markers: [{ x, label, color }],        // vertical lines
//   points:  [{ x, y, label, color }]      // highlighted dots
// })

function drawChart(canvas, cfg) {
  canvas._cfg = cfg;
  if (!canvas._hooked) {
    canvas._hooked = true;
    canvas.addEventListener("mousemove", e => {
      const r = canvas.getBoundingClientRect();
      canvas._hover = e.clientX - r.left;
      render(canvas);
    });
    canvas.addEventListener("mouseleave", () => { canvas._hover = null; render(canvas); });
    window.addEventListener("resize", () => canvas._cfg && render(canvas));
  }
  render(canvas);
}

function render(canvas) {
  const cfg = canvas._cfg;
  const dpr = window.devicePixelRatio || 1;
  const W = canvas.clientWidth, H = canvas.clientHeight;
  if (!W || !H) return;
  canvas.width = W * dpr;
  canvas.height = H * dpr;
  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, W, H);

  // normalise every series to [[x, y], ...]
  const series = cfg.series.filter(s => s.data && s.data.length).map(s => ({
    ...s,
    pts: typeof s.data[0] === "number" ? s.data.map((y, x) => [x, y]) : s.data
  }));
  if (!series.length) return;

  const pad = { l: 52, r: 16, t: 14, b: cfg.xLabel ? 40 : 26 };
  const pw = W - pad.l - pad.r, ph = H - pad.t - pad.b;
  let xMax = 1, yMax = cfg.yMax || 0;
  series.forEach(s => s.pts.forEach(([x, y]) => { if (x > xMax) xMax = x; if (!cfg.yMax && y > yMax) yMax = y; }));
  if (!yMax) yMax = 1;
  if (!cfg.yMax) yMax *= 1.1;
  const X = x => pad.l + (x / xMax) * pw;
  const Y = y => pad.t + ph - (y / yMax) * ph;
  const yFmt = cfg.yFormat || (v => v.toFixed(2));
  const xFmt = cfg.xFormat || (v => Math.round(v));

  // grid + axis labels
  ctx.font = "11px Poppins, sans-serif";
  ctx.fillStyle = "#9a98b8";
  ctx.strokeStyle = "rgba(255,255,255,0.07)";
  ctx.lineWidth = 1;
  for (let i = 0; i <= 4; i++) {
    const v = (yMax * i) / 4, y = Y(v);
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(W - pad.r, y); ctx.stroke();
    ctx.textAlign = "right"; ctx.fillText(yFmt(v), pad.l - 6, y + 4);
  }
  ctx.textAlign = "center";
  for (let i = 0; i <= 5; i++) {
    const v = (xMax * i) / 5;
    ctx.fillText(xFmt(v), X(v), H - pad.b + 16);
  }
  if (cfg.xLabel) ctx.fillText(cfg.xLabel, pad.l + pw / 2, H - 6);

  // vertical markers
  (cfg.markers || []).forEach(m => {
    if (m.x == null || m.x < 0 || m.x > xMax) return;
    ctx.strokeStyle = m.color || "#fff";
    ctx.setLineDash([4, 4]);
    ctx.beginPath(); ctx.moveTo(X(m.x), pad.t); ctx.lineTo(X(m.x), pad.t + ph); ctx.stroke();
    ctx.setLineDash([]);
    ctx.fillStyle = m.color || "#fff";
    ctx.textAlign = X(m.x) > W - 80 ? "right" : "left";
    ctx.fillText(m.label || "", X(m.x) + (ctx.textAlign === "left" ? 4 : -4), pad.t + 10);
  });

  // series
  series.forEach(s => {
    ctx.strokeStyle = s.color;
    ctx.fillStyle = s.color;
    if (s.bars) {
      const bw = Math.max(1, pw / (xMax + 1) - 0.5);
      ctx.globalAlpha = 0.45;
      s.pts.forEach(([x, y]) => ctx.fillRect(X(x) - bw / 2, Y(y), bw, pad.t + ph - Y(y)));
      ctx.globalAlpha = 1;
      return;
    }
    ctx.lineWidth = s.width || 2;
    ctx.setLineDash(s.dashed ? [6, 4] : []);
    ctx.beginPath();
    s.pts.forEach(([x, y], i) => (i ? ctx.lineTo(X(x), Y(y)) : ctx.moveTo(X(x), Y(y))));
    ctx.stroke();
    ctx.setLineDash([]);
    if (s.fill) {
      const g = ctx.createLinearGradient(0, pad.t, 0, pad.t + ph);
      g.addColorStop(0, s.color + "55");
      g.addColorStop(1, s.color + "00");
      ctx.lineTo(X(s.pts[s.pts.length - 1][0]), pad.t + ph);
      ctx.lineTo(X(s.pts[0][0]), pad.t + ph);
      ctx.closePath();
      ctx.fillStyle = g;
      ctx.fill();
    }
    if (s.dots) s.pts.forEach(([x, y]) => { ctx.beginPath(); ctx.arc(X(x), Y(y), 3.5, 0, 7); ctx.fillStyle = s.color; ctx.fill(); });
  });

  // highlighted points
  (cfg.points || []).forEach(p => {
    ctx.beginPath(); ctx.arc(X(p.x), Y(p.y), 6, 0, 7);
    ctx.fillStyle = p.color || "#fff"; ctx.fill();
    ctx.strokeStyle = "#15132e"; ctx.lineWidth = 2; ctx.stroke();
    if (p.label) { ctx.fillStyle = "#fff"; ctx.textAlign = "left"; ctx.fillText(p.label, X(p.x) + 9, Y(p.y) + 4); }
  });

  // hover tooltip
  if (canvas._hover != null && canvas._hover >= pad.l && canvas._hover <= W - pad.r) {
    const hx = ((canvas._hover - pad.l) / pw) * xMax;
    const lines = [];
    series.forEach(s => {
      if (s.noTip) return;
      let best = s.pts[0];
      s.pts.forEach(p => { if (Math.abs(p[0] - hx) < Math.abs(best[0] - hx)) best = p; });
      lines.push({ color: s.color, text: `${s.label || ""}: ${(s.tipFormat || yFmt)(best[1])}`, x: best[0] });
    });
    const px = X(lines[0].x);
    ctx.strokeStyle = "rgba(255,255,255,0.3)";
    ctx.beginPath(); ctx.moveTo(px, pad.t); ctx.lineTo(px, pad.t + ph); ctx.stroke();
    const title = `${cfg.tipTitle || "x"} = ${xFmt(lines[0].x)}`;
    ctx.font = "12px Poppins, sans-serif";
    const bw = Math.max(ctx.measureText(title).width, ...lines.map(l => ctx.measureText(l.text).width)) + 20;
    const bh = 22 + lines.length * 17;
    let bx = px + 12; if (bx + bw > W) bx = px - bw - 12;
    ctx.fillStyle = "rgba(20,18,45,0.95)"; ctx.strokeStyle = "rgba(255,255,255,0.15)";
    ctx.beginPath(); ctx.rect(bx, pad.t + 6, bw, bh); ctx.fill(); ctx.stroke();
    ctx.textAlign = "left"; ctx.fillStyle = "#fff"; ctx.fillText(title, bx + 10, pad.t + 22);
    lines.forEach((l, i) => { ctx.fillStyle = l.color; ctx.fillText(l.text, bx + 10, pad.t + 40 + i * 17); });
  }
}
