// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// Copyright (C) 2026 Cyber Café
// Adapted from Skiff on 2026-12-20. Live overlays for the Phosphor Garden II
// render. See CREDITS.txt for separate art credits and terms.
(function () {
  "use strict";
  const NS = "http://www.w3.org/2000/svg";
  // panel.c's labels (bit = label) and encoder roles
  const B = { FX: 0, SEL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, "OCT-": 12, "OCT+": 13 };
  const EN = { SELECT: 0, ALGORITHM: 1, PRESETS: 2, "KNOB 1": 3, "KNOB 2": 4, "KNOB 3": 5, "KNOB 4": 6 };
  // the 27 keys F3..G5: key k = k semitones above F3
  const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
  const BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];
  const BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];      // the white key each black one follows
  const ROW1 = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"], ROW2 = ["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];
  const KNOBS = ["MASTER", "SELECT", "PRESETS", "ALGORITHM", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4"];
  const KEYNAMES = ["F", "F♯", "G", "G♯", "A", "A♯", "B", "C", "C♯", "D", "D♯", "E"];
  const keyName = (k) => KEYNAMES[k % 12] + (3 + Math.floor((k + 5) / 12));

  function el(tag, attrs, parent) {
    const e = document.createElementNS(NS, tag);
    for (const [k, v] of Object.entries(attrs)) e.setAttribute(k, v);
    parent.appendChild(e);
    return e;
  }

  // Measured on the 1000 × 624 orthographic plate. The 2× WebP contains
  // no LCD content, pointers or live LEDs. Use the same source coordinates
  // for the picture, overlays and HTML buttons (including the larger targets).
  const LCD = [308, 84, 160];
  const CENTRES = [
    [123.72, 103.09], [219.16, 103.09], [123.72, 198.53], [219.16, 198.53],
    [556, 103.09], [657.05, 103.09], [758.11, 103.09], [859.16, 103.09],
  ];

  function draw(svg, name, opts = {}) {
    const knobs = [], buttons = [], keys = [];
    svg.replaceChildren();
    const defs = el("defs", {}, svg);
    el("image", {id: "instrument", href: "faceplate.webp", width: 1000, height: 624}, defs);
    let region = 0;
    function crop(sx, sy, sw, sh, x, y, width, radius = 0) {
      const z = width / sw, dx = x - sx * z, dy = y - sy * z;
      const id = "region-" + region++;
      const clip = el("clipPath", {id}, defs);
      el("rect", {x, y, width, height: sh * z, rx: radius}, clip);
      const layer = el("g", {"clip-path": "url(#" + id + ")"}, svg);
      el("use", {href: "#instrument", transform: "matrix(" + [z, 0, 0, z, dx, dy].join(" ") + ")"}, layer);
      return {z, point: (u, v) => [u * z + dx, v * z + dy]};
    }

    let L, screen, master, preset, params, modes, octave, bed;
    if (name === "wide") {
      L = {w: 1000, h: 624};
      screen = LCD;
      master = preset = params = modes = octave = bed = crop(0, 0, 1000, 624, 0, 0, 1000);
    } else {
      // Reframe the *same* controls in two rows on small screens and
      // beside the enlarged display. Keep the keybed intact in both.
      const tall = name === "tall", w = tall ? 600 : 1000;
      const side = tall ? opts.side : 480, scale = side / LCD[2];
      const frame = tall ? Math.min(600, side + 56 * scale) : 564;
      const span = frame / scale, inset = (span - LCD[2]) / 2;
      // Keep the entire GENO / 1 inscription below the screen, even
      // when a narrow viewport trims the sides of the bezel.
      const height = 11 + LCD[2] + 24;
      const bezel = crop(LCD[0] - inset, LCD[1] - 11, span, height,
        tall ? (w - frame) / 2 : 0, 0, frame, 24);
      screen = [...bezel.point(LCD[0], LCD[1]), side];
      const s = tall ? 1 : 0.71, left = w - 600 * s, top = tall ? height * scale + 8 : 0;
      const strip = (sx, sy, sw, sh, x, y, width) =>
        crop(sx, sy, sw, sh, left + x * s, top + y * s, width * s, 16 * s);
      master = strip(76, 65, 191, 84, 0, 0, 297);
      preset = strip(76, 160, 191, 84, 303, 0, 297);
      params = strip(505, 65, 405, 84, 0, 137, 600);
      modes = strip(512, 153, 392, 154, 0, 268, 600);
      octave = strip(94, 245, 156, 50, 162, 510, 276);
      bed = strip(48, 308, 904, 316, 0, 605, 600);
      L = {w, h: Math.ceil(Math.max(height * scale, top + 815 * s))};
    }
    svg.setAttribute("viewBox", "0 0 " + L.w + " " + L.h);

    function control(part, n, cx, cy, w, h) {
      const [x, y] = part.point(cx, cy), z = part.z;
      const g = el("g", {"data-ctrl": n.replace(" ", "")}, svg);
      const box = (width, height) => [x - width*z/2, y - height*z/2, width*z, height*z];
      return {g, x, y, z, name: n, target: box(w, h)};
    }

    KNOBS.forEach((n, i) => {
      const part = i < 2 ? master : i < 4 ? preset : params;
      const k = control(part, n, ...CENTRES[i], 86, 80), {g, x, y, z} = k;
      el("circle", {cx: x, cy: y, r: 21 * z, class: "ring"}, g);
      k.ind = el("line", {x1: x, y1: y - 13.5*z, x2: x, y2: y - 7*z,
        "stroke-width": 2.35*z, "stroke-linecap": "round", class: "pointer"}, g);
      k.role = n === "MASTER" ? "master" : EN[n];
      knobs.push(k);
    });

    function light(c, width, height, radius, sw, sh, offset) {
      const {g, x, y, z} = c;
      const mark = (w, h, r, dy, cls) => el("rect", {
        x: x - w*z/2, y: y + (dy - h/2)*z, width: w*z, height: h*z, rx: r*z, class: cls
      }, g);
      mark(width, height, radius, 0, "ring");
      mark(sw, sh, sw/2, offset, "slit");
    }

    function button(n, x, y, oct = false) {
      const b = control(oct ? octave : modes, n, x, y, oct ? 68 : 56, oct ? 48 : 56);
      b.bit = B[n];
      if (n === "PLAY") b.name = "PLAY / STOP";
      light(b, oct ? 54 : 45, oct ? 29 : 45, 6, 9.43, 1.91, 6.80);
      buttons.push(b);
    }
    button("OCT-", 137.19, 269.82, true);
    button("OCT+", 206.81, 269.82, true);
    for (let i = 0; i < 6; i++) {
      const x = 568.04 + 56.14 * i;
      button(ROW1[i], x, 200.51);
      button(ROW2[i], x, 256.65);
    }

    const key = (n, offset, y) => {
      const k = control(bed, "KEY" + n, 120.35 + 50.5263 * offset, y, 50.52, 84);
      k.name = keyName(n);
      light(k, 40, 80, 20, 6.74, 46.03, 0);
      keys[n] = k;
    };
    WHITE.forEach((n, i) => key(n, i, 465.19));
    BLACK_AFTER.forEach((a, j) => key(BLACK[j], a + 0.5, 380.98));
    return {L, screen, knobs, buttons, keys};
  }

  window.PANEL = {B, EN, PLAY_GREEN: 14, WHITE, BLACK, BLACK_AFTER, ROW1, ROW2, KNOBS, keyName, draw};
})();
