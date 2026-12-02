// LineLoop Studio — SVG Character Animation Module
// Character: Angry Dog

const PARTS = {
  "part-ears": {
    "cx": 227.5,
    "cy": 195.9,
    "width": 158,
    "height": 106.5
  },
  "part-eyes": {
    "cx": 250.5,
    "cy": 208,
    "width": 84,
    "height": 73
  },
  "part-snout": {
    "cx": 283.9,
    "cy": 241.4,
    "width": 103,
    "height": 109
  },
  "part-jaw": {
    "cx": 235.4,
    "cy": 257.7,
    "width": 131.5,
    "height": 65
  },
  "part-head": {
    "cx": 245.5,
    "cy": 254,
    "width": 236,
    "height": 89.8
  },
  "part-neck": {
    "cx": 147.7,
    "cy": 386.3,
    "width": 158,
    "height": 132
  }
};
const ROOT_PIVOT = { cx: 270.0, cy: 266.0 };
const CANVAS_BG = "#090B0E";
const TOTAL_DURATION_MS = 2400;
const FRAME_CORRECTIONS = {
  "loop-bark::2": {
    "hiddenPathIds": [],
    "customStrokes": [],
    "pathOverrides": {
      "path-96": "M 305.81 279.6 Q 327.95 254.07 337.46 241.62 Q 339.11 240.54 341.78 239.35 Q 344.45 238.16 345.29 238.75 Q 346.13 239.34 345.28 250.85 Q 337.13 272.4 330 284.38 Q 329.6 286.29 329.26 294.12 Q 328.92 301.93 329.05 303.24 Q 329.17 304.56 329.66 305.5 L 330.17 306.43"
    }
  },
  "loop-bark::3": {
    "hiddenPathIds": [],
    "customStrokes": [],
    "pathOverrides": {
      "path-96": "M 320.84 259.09 Q 333.37 247.45 335.02 246.36 Q 338.87 241.76 343.74 237.06 Q 346.41 235.87 347.25 236.46 Q 345.67 240.92 342.84 255.59 Q 341.99 267.1 342.17 269.06 Q 341.44 268.53 342.52 273.62 Q 343.33 276.7 343.54 277.2 Q 343.75 277.69 344.05 278 L 344.36 278.3"
    }
  },
  "loop-bark::0": {
    "hiddenPathIds": [],
    "customStrokes": [],
    "pathOverrides": {
      "path-96": "M 321.13 253.48 Q 333.66 241.84 335.31 240.75 Q 339.02 236.15 343.76 231.43 Q 346.43 230.24 347.27 230.83 Q 346.27 231.08 343.99 241.53 Q 344.01 250.79 345.09 250.49 Q 345.26 250.49 346.23 256.34 Q 346.86 264.14 347.14 265.42 Q 347.42 266.71 348.03 267.58 L 348.63 268.45",
      "path-52": "M 356.85 223.67 L 348.85 229.67"
    }
  },
  "loop-bark::1": {
    "hiddenPathIds": [],
    "customStrokes": [],
    "pathOverrides": {
      "path-96": "M 309.28 273 Q 329.44 250.66 337.7 240.21 Q 339.35 239.13 342.02 237.94 Q 344.69 236.75 345.53 237.34 Q 344.16 241.54 341.5 256 Q 338.24 269.18 336.02 272.82 Q 335.17 274.57 332.94 282.11 Q 330.73 289.64 330.53 290.96 Q 330.32 292.27 330.56 293.34 L 330.81 294.4"
    }
  }
};

const h = {
  wave: (p, freq = 1, phase = 0) => Math.sin((p * freq + phase) * Math.PI * 2),
  cosWave: (p, freq = 1, phase = 0) => Math.cos((p * freq + phase) * Math.PI * 2),
  lerp: (a, b, t) => a + (b - a) * t,
  clamp: (v, min, max) => Math.max(min, Math.min(max, v)),
  smoothstep: (e0, e1, x) => {
    const t = Math.max(0, Math.min(1, (x - e0) / (e1 - e0 || 1)));
    return t * t * (3 - 2 * t);
  },
  easeInOut: (t) => {
    const c = Math.max(0, Math.min(1, t));
    return c < 0.5 ? 2 * c * c : 1 - Math.pow(-2 * c + 2, 2) / 2;
  },
  pingPong: (t) => 1 - Math.abs(((t % 1) + 1) % 1 * 2 - 1),
};

const LOOP_EVALUATORS = {
  "loop-bark": function(p, parts, h) {
    // 4-frame limited animation bark loop (800ms @ 5fps = 200ms/frame)
    const f = Math.floor(p * 4) % 4;
    const poses = [
      // Frame 0: Coiled growl
      {
        'root': { tx: -4, ty: 3, rotate: -3 },
        'part-ears': { rotate: -5, ty: 2 },
        'part-eyes': { scaleY: 0.92 },
        'part-snout': { rotate: -2 },
        'part-jaw': { rotate: -10, scaleY: 0.94 },
        'part-neck': { tx: -2 }
      },
      // Frame 1: Explosive bark snap
      {
        'root': { tx: 10, ty: -6, rotate: 4, scaleX: 1.03, scaleY: 0.97 },
        'part-ears': { rotate: 7, ty: -3 },
        'part-eyes': { scaleX: 1.08, scaleY: 1.12 },
        'part-snout': { rotate: -4, ty: -1 },
        'part-jaw': { rotate: 11, scaleY: 1.05 },
        'part-neck': { tx: 4, rotate: 2 }
      },
      // Frame 2: Peak bark hold
      {
        'root': { tx: 13, ty: -9, rotate: 6 },
        'part-ears': { rotate: -4, ty: -2 },
        'part-eyes': { scaleX: 1.1, scaleY: 1.14 },
        'part-snout': { rotate: -5, ty: -2 },
        'part-jaw': { rotate: 15, scaleY: 1.08 },
        'part-neck': { tx: 6, rotate: 3 }
      },
      // Frame 3: Recoil snap-back
      {
        'root': { tx: 2, ty: 1, rotate: -1 },
        'part-ears': { rotate: 2 },
        'part-eyes': { scaleY: 0.96 },
        'part-snout': { rotate: 0 },
        'part-jaw': { rotate: -4, scaleY: 0.98 },
        'part-neck': { tx: 1 }
      }
    ];
    return poses[f];
  }
};

const SEQUENCE = [
  {
    "loopId": "loop-bark",
    "name": "Angry Bark (4f)",
    "startMs": 0,
    "endMs": 2400,
    "singleCycleMs": 800,
    "stepFrames": 4,
    "blendMs": 0
  }
];

function interpolatePose(a, b, t) {
  const out = {};
  const keys = new Set([...Object.keys(a), ...Object.keys(b)]);
  for (const key of keys) {
    const pa = a[key] || {};
    const pb = b[key] || {};
    out[key] = {
      tx: h.lerp(pa.tx || 0, pb.tx || 0, t),
      ty: h.lerp(pa.ty || 0, pb.ty || 0, t),
      rotate: h.lerp(pa.rotate || 0, pb.rotate || 0, t),
      scaleX: h.lerp(pa.scaleX ?? 1, pb.scaleX ?? 1, t),
      scaleY: h.lerp(pa.scaleY ?? 1, pb.scaleY ?? 1, t),
      skewX: h.lerp(pa.skewX || 0, pb.skewX || 0, t),
      opacity: h.lerp(pa.opacity ?? 1, pb.opacity ?? 1, t),
    };
  }
  return out;
}

function buildTransform(t, cx, cy) {
  if (!t) return '';
  const ops = [];
  if (t.tx || t.ty) ops.push(`translate(${(t.tx || 0).toFixed(2)} ${(t.ty || 0).toFixed(2)})`);
  const rot = t.rotate || 0;
  const sx = t.scaleX ?? 1;
  const sy = t.scaleY ?? 1;
  const skewX = t.skewX || 0;
  if (rot || sx !== 1 || sy !== 1 || skewX) {
    ops.push(`translate(${cx} ${cy})`);
    if (rot) ops.push(`rotate(${rot.toFixed(2)})`);
    if (skewX) ops.push(`skewX(${skewX.toFixed(2)})`);
    if (sx !== 1 || sy !== 1) ops.push(`scale(${sx.toFixed(3)} ${sy.toFixed(3)})`);
    ops.push(`translate(${-cx} ${-cy})`);
  }
  return ops.join(' ');
}

export function applyCharacterFrame(svgElement, timeMs) {
  if (!SEQUENCE.length) return;
  const wrapped = ((timeMs % TOTAL_DURATION_MS) + TOTAL_DURATION_MS) % TOTAL_DURATION_MS;
  let segIdx = SEQUENCE.findIndex((s) => wrapped >= s.startMs && wrapped < s.endMs);
  if (segIdx < 0) segIdx = SEQUENCE.length - 1;
  const seg = SEQUENCE[segIdx];
  let rawP = ((wrapped - seg.startMs) % seg.singleCycleMs) / seg.singleCycleMs;
  let p = rawP;
  if (seg.stepFrames > 0) {
    p = Math.floor(rawP * seg.stepFrames) / seg.stepFrames;
  }
  const frameIdx = seg.stepFrames > 0 ? Math.floor(rawP * seg.stepFrames) % seg.stepFrames : Math.floor(rawP * 12) % 12;
  const corr = FRAME_CORRECTIONS[seg.loopId + '::' + frameIdx];
  let pose = LOOP_EVALUATORS[seg.loopId](p, PARTS, h) || {};
  if (corr && corr.poseOverride) {
    for (const [k, v] of Object.entries(corr.poseOverride)) {
      pose[k] = Object.assign({}, pose[k] || {}, v);
    }
  }

  if (seg.blendMs > 0 && SEQUENCE.length > 1) {
    const remaining = seg.endMs - wrapped;
    if (remaining <= seg.blendMs) {
      const nextSeg = SEQUENCE[(segIdx + 1) % SEQUENCE.length];
      const nextPose = LOOP_EVALUATORS[nextSeg.loopId](0, PARTS, h) || {};
      pose = interpolatePose(pose, nextPose, h.easeInOut(1 - remaining / seg.blendMs));
    }
  }

  const rootEl = svgElement.querySelector('#root');
  if (rootEl) {
    rootEl.setAttribute('transform', buildTransform(pose.root, ROOT_PIVOT.cx, ROOT_PIVOT.cy));
  }
  const hiddenSet = new Set((corr && corr.hiddenPathIds) || []);
  const pathOverrides = (corr && corr.pathOverrides) || {};
  svgElement.querySelectorAll('[id^="path-"]').forEach((pathEl) => {
    if (!pathEl.getAttribute('data-orig-d')) {
      pathEl.setAttribute('data-orig-d', pathEl.getAttribute('d') || '');
    }
    const nextD = pathOverrides[pathEl.id] || pathEl.getAttribute('data-orig-d') || '';
    if (nextD && pathEl.getAttribute('d') !== nextD) {
      pathEl.setAttribute('d', nextD);
    }
    pathEl.style.display = hiddenSet.has(pathEl.id) ? 'none' : '';
  });
  for (const [partId, pivot] of Object.entries(PARTS)) {
    const el = svgElement.querySelector('#' + CSS.escape(partId));
    if (!el) continue;
    const tr = pose[partId];
    el.setAttribute('transform', buildTransform(tr, pivot.cx, pivot.cy));
    el.style.opacity = tr && tr.opacity !== undefined ? String(tr.opacity) : '1';
  }
  const corrGroup = svgElement.querySelector('#frame-corrections');
  if (corrGroup) {
    corrGroup.innerHTML = ((corr && corr.customStrokes) || []).map((st) => {
      const col = st.kind === 'erase' ? CANVAS_BG : st.color;
      return '<path d="' + st.d + '" fill="none" stroke="' + col + '" stroke-width="' + st.strokeWidth + '" stroke-linecap="round" stroke-linejoin="round" />';
    }).join('');
  }
}

export function startCharacterLoop(svgElement) {
  let rafId = 0;
  let start = null;
  function tick(now) {
    if (start === null) start = now;
    applyCharacterFrame(svgElement, now - start);
    rafId = requestAnimationFrame(tick);
  }
  rafId = requestAnimationFrame(tick);
  return () => cancelAnimationFrame(rafId);
}
