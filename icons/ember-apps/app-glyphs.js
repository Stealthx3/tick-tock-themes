// Tick-Tock app glyphs: one original line glyph per installed app, in the slice-icon style of icons.js
// (24-unit grid, 2-unit stroke, round caps and joins, currentColor fills for small solid parts).
// None copies an app's own logo: each draws what the app does. Individual games have no glyph
// (game launchers, stores, emulators and compatibility tools do); a game's launcher falls back to its own icon.
// A glyph may carry a badge in the lower right (gear for settings, an arrow for an installer, and so on),
// drawn over a knockout disc in the background color so it reads at slice size.
// appGlyph(key, x, y, size, color, o) draws one centered at x, y; o.bg is the knockout color.
// GLYPH_FOR_ID maps a desktop file id to a key; glyphKeyFor(id, name) also tries the Name.
const P = d => `<path d="${d}"/>`;
const C = (x, y, r) => `<circle cx="${x}" cy="${y}" r="${r}"/>`;
const R = (x, y, w, h, rx = 1.5) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${rx}"/>`;
const F = s => `<g fill="currentColor" stroke="none">${s}</g>`;
const L = (x1, y1, x2, y2) => `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}"/>`;
const T = (x, y, s, size = 7) => `<text x="${x}" y="${y}" font-family="Inter, sans-serif" font-size="${size}" font-weight="700" text-anchor="middle" fill="currentColor" stroke="none">${s}</text>`;

// shared shapes
const win = R(2.5, 4, 19, 16, 2) + L(2.5, 8, 21.5, 8);
const page = P('M5.5 2.5h9l4 4v15h-13Z') + P('M14.5 2.5v4h4');
const box = P('M3.5 7.5 12 3.5l8.5 4v9L12 20.5l-8.5-4Z') + P('M3.5 7.5 12 11.5l8.5-4M12 11.5v9');
const disc = C(12, 12, 9) + C(12, 12, 2.5);
const pad = P('M7 8h10a4.5 4.5 0 0 1 4.4 3.5l.9 4.6a2.6 2.6 0 0 1-4.6 2.1L15.6 16H8.4l-2.1 2.2a2.6 2.6 0 0 1-4.6-2.1l.9-4.6A4.5 4.5 0 0 1 7 8Z') + L(7.5, 11, 7.5, 14) + L(6, 12.5, 9, 12.5) + F(C(15.5, 11.5, 1) + C(17.5, 13.5, 1));
const globe = C(12, 12, 9) + P('M12 3c-3 3-3 15 0 18M12 3c3 3 3 15 0 18') + L(3, 12, 21, 12);
const monitor = R(2.5, 3.5, 19, 13, 2) + L(8, 20.5, 16, 20.5) + L(12, 16.5, 12, 20.5);
const phone = R(7, 2.5, 10, 19, 2.5) + L(10.5, 18.5, 13.5, 18.5);
const chip = R(6, 6, 12, 12, 2) + L(9, 3, 9, 6) + L(15, 3, 15, 6) + L(9, 18, 9, 21) + L(15, 18, 15, 21) + L(3, 9, 6, 9) + L(3, 15, 6, 15) + L(18, 9, 21, 9) + L(18, 15, 21, 15);
const shield = P('M12 2.5 19.5 5.5v6c0 4.5-3.2 8.3-7.5 10-4.3-1.7-7.5-5.5-7.5-10v-6Z');
const cartridge = P('M5 3.5h14v13l-2 2v2H7v-2l-2-2Z') + R(8, 6.5, 8, 6, 1) + L(9, 18.5, 9, 20.5) + L(12, 18.5, 12, 20.5) + L(15, 18.5, 15, 20.5);
const helmet = P('M4 15a8 8 0 0 1 16 0v3H4Z') + P('M4 15h16M9 15v-3.5a3 3 0 0 1 6 0V15');
const wineglass = P('M8 3.5h8c0 4.5-1.5 7.5-4 7.5S8 8 8 3.5ZM12 11v7.5M8.5 20.5h7');
const car = P('M3 15.5v-3l2-4.5h10l3.5 4.5 2.5.8v2.2Z') + C(7, 16, 2) + C(17, 16, 2) + L(6, 12.5, 18, 12.5);
const ship = P('M3 15h18l-2.5 4.5h-13Z') + L(12, 3.5, 12, 15) + P('M12 4.5 18.5 12.5H12M12 6 7 12.5h5');
const bolt = P('M13.5 2.5 5.5 13.5h6l-1 8 8-11h-6Z');

function gear(cx = 12, cy = 12, ro = 9, rt = 6.8, hole = 2.8) {
  let d = '';
  const n = 8;
  for (let i = 0; i < n * 4; i++) {
    const a = (i / (n * 4)) * Math.PI * 2 - Math.PI / 2, r = (i % 4 < 2) ? ro : rt;
    d += (i ? 'L' : 'M') + (cx + r * Math.cos(a)).toFixed(2) + ' ' + (cy + r * Math.sin(a)).toFixed(2) + ' ';
  }
  return P(d + 'Z') + (hole ? C(cx, cy, hole) : '');
}
function star(cx, cy, ro, ri, n = 5) {
  let d = '';
  for (let i = 0; i < n * 2; i++) {
    const a = (i / (n * 2)) * Math.PI * 2 - Math.PI / 2, r = i % 2 ? ri : ro;
    d += (i ? 'L' : 'M') + (cx + r * Math.cos(a)).toFixed(2) + ' ' + (cy + r * Math.sin(a)).toFixed(2) + ' ';
  }
  return P(d + 'Z');
}

// badges, drawn on their own 24 grid and scaled into the lower-right corner
const BADGE = {
  note: P('M10 17V6l8-2v11') + F(C(7.5, 17, 3) + C(15.5, 15, 3)),
  gear: gear(12, 12, 9, 6.5, 3),
  plus: L(12, 5, 12, 19) + L(5, 12, 19, 12),
  down: P('M12 4v12M6.5 11l5.5 5.5 5.5-5.5') + L(5, 20, 19, 20),
  up: P('M12 20V8M6.5 13 12 7.5l5.5 5.5') + L(5, 4, 19, 4),
  play: F(P('M7.5 4.5v15l12-7.5Z')),
  net: C(12, 5, 2.5) + C(5, 18, 2.5) + C(19, 18, 2.5) + L(10.8, 7, 6.3, 15.8) + L(13.2, 7, 17.7, 15.8) + L(7.5, 18, 16.5, 18),
  check: P('M4.5 12.5l5 5 10-11'),
  bubble: P('M4 5h16v10H11l-5 4v-4H4Z'),
  arrow: P('M4 12h15M13 6l6 6-6 6'),
  pi: L(4, 7, 20, 7) + P('M9 7v12M15 7v9c0 2 1 3 3 3'),
  bang: L(12, 4, 12, 14) + F(C(12, 19.5, 1.8)),
  star: star(12, 12.5, 9, 4),
};

const G = {
  // ——— system and desktop ———
  bluetoothadd: { b: P('M6 7.5l10 9-5 4.5V3l5 4.5-10 9'), badge: 'plus' },
  drivers: { b: chip + R(9.5, 9.5, 5, 5, 1) },
  drivermanager: { b: chip, badge: 'gear' },
  ark: { b: P('M3.5 8 6 4h12l2.5 4v12h-17Z') + L(3.5, 8, 20.5, 8) + P('M12 4v4M12 10v1.5M12 13v1.5M12 16v1.5') + R(10.5, 17.5, 3, 2.5, .8) },
  btrfs: { b: P('M3 8 12 4l9 4-9 4Z') + P('M3 12l9 4 9-4M3 16l9 4 9-4') },
  bluesend: { b: P('M5 7.5l10 9-5 4.5V3l5 4.5-10 9'), badge: 'arrow' },
  clamtk: { b: shield + P('M9.5 10.5a2.5 2.5 0 0 1 5 0v3a2.5 2.5 0 0 1-5 0Z') + L(12, 10.5, 12, 16) + P('M9.5 12H7.5M14.5 12h2M9.5 14.5l-2 1M14.5 14.5l2 1M10 9l-1.5-1.5M14 9l1.5-1.5') },
  coolercontrol: { b: C(12, 12, 9.5) + C(12, 12, 1.8) + P('M12 10.2C11 7 12 4.5 14.5 4.8 15.5 7 14 9.5 12 10.2ZM13.8 12c3.2-1 5.7 0 5.4 2.5-2.2 1-4.7-.5-5.4-2.5ZM12 13.8c1 3.2 0 5.7-2.5 5.4-1-2.2.5-4.7 2.5-5.4ZM10.2 12c-3.2 1-5.7 0-5.4-2.5 2.2-1 4.7.5 5.4 2.5Z') },
  crashviewer: { b: win + P('M11 8l-1.5 4 3 1.5-2 6.5') },
  discover: { b: P('M5 8h14l-1 12.5H6Z') + P('M9 10V6.5a3 3 0 0 1 6 0V10') + star(12, 15, 2.6, 1.1) },
  disks: { b: P('M4 6.5c0-1.7 3.6-3 8-3s8 1.3 8 3v11c0 1.7-3.6 3-8 3s-8-1.3-8-3Z') + P('M4 6.5c0 1.7 3.6 3 8 3s8-1.3 8-3M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3') },
  dolphinfm: { b: P('M3 7.5a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2Z') + L(9, 10.5, 9, 19.5) + L(11.5, 12.5, 18, 12.5) + L(11.5, 15.5, 16, 15.5) },
  emojier: { b: C(11, 12.5, 8) + P('M7.5 14.5a4.5 4.5 0 0 0 7 0') + F(C(8.5, 10.5, 1.1) + C(13.5, 10.5, 1.1)) + P('M19.5 2.5v4M17.5 4.5h4') },
  filelight: { b: C(12, 12, 3) + P('M12 6a6 6 0 0 1 6 6M18 12a6 6 0 0 1-9 5.2M6.8 15A6 6 0 0 1 9 7') + P('M12 2.5a9.5 9.5 0 0 1 9.5 9.5M20.2 16.8A9.5 9.5 0 0 1 4 17.5M3 9.5A9.5 9.5 0 0 1 8 3.4') },
  flatseal: { b: shield + R(8, 9, 8, 4.5, 2.25) + F(C(13.8, 11.25, 1.5)) + L(9, 16.5, 15, 16.5) },
  gparted: { b: R(2.5, 7, 19, 10, 2) + L(9, 7, 9, 17) + L(15.5, 7, 15.5, 17) + F(R(3.5, 8, 4.5, 8, 1)) + P('M9 4.5v-2M15.5 4.5v-2') },
  help: { b: C(12, 12, 9) + C(12, 12, 4) + L(5.6, 5.6, 9.2, 9.2) + L(18.4, 5.6, 14.8, 9.2) + L(5.6, 18.4, 9.2, 14.8) + L(18.4, 18.4, 14.8, 14.8) },
  helpcenter: { b: P('M4 4.5A1.5 1.5 0 0 1 5.5 3H12v18H5.5A1.5 1.5 0 0 1 4 19.5ZM20 4.5A1.5 1.5 0 0 0 18.5 3H12v18h6.5a1.5 1.5 0 0 0 1.5-1.5Z') + P('M14.5 8.5a1.8 1.8 0 1 1 2.5 1.6c-.5.3-.8.7-.8 1.2') + F(C(16.2, 14, 1)) },
  howtos: { b: page + F(C(8.5, 10.5, 1) + C(8.5, 14, 1) + C(8.5, 17.5, 1)) + L(11, 10.5, 15.5, 10.5) + L(11, 14, 15.5, 14) + L(11, 17.5, 14, 17.5) },
  htop: { b: R(2.5, 4, 19, 16, 2) + L(6, 8, 6, 17) + L(10, 11, 10, 17) + L(14, 7, 14, 17) + L(18, 13, 18, 17) },
  infocenter: { b: chip, badge: 'bang' },
  inputmethod: { b: R(2.5, 6, 9, 9, 2) + R(12.5, 9, 9, 9, 2) + P('M5 12.5l2-4.5 2 4.5M5.6 11.2h2.8') + P('M15 12h4M17 11v1M18.5 12c-.3 2-1.3 3.3-3 4.2M16 13.3c.6 1.3 1.6 2.3 3 2.8') },
  installsystem: { b: R(3, 14, 18, 6.5, 2) + F(C(17.5, 17.2, 1.1)) + P('M12 3v8M8.5 7.5 12 11l3.5-3.5') },
  kcalc: { b: R(4.5, 2.5, 15, 19, 2.5) + R(7.5, 5.5, 9, 4, 1) + F(C(8.5, 13, 1.1) + C(12, 13, 1.1) + C(15.5, 13, 1.1) + C(8.5, 16.5, 1.1) + C(12, 16.5, 1.1) + C(15.5, 16.5, 1.1)) },
  kcharselect: { b: R(2.5, 2.5, 19, 19, 2) + L(12, 2.5, 12, 21.5) + L(2.5, 12, 21.5, 12) + P('M14.5 19.5h2v-1a3.2 3.2 0 1 1 2 0v1h2') + P('M5 9.5l2-5 2 5M5.7 7.8h2.6') },
  kdeconnect: { b: R(2.5, 6, 6.5, 12, 1.8) + R(12, 5, 9.5, 8, 1.5) + L(10.5, 18, 21.5, 18) + P('M9 12h3') },
  kdeconnectind: { b: phone + P('M3.5 9a8 8 0 0 0 0 6M20.5 9a8 8 0 0 1 0 6') },
  kdeconnectsms: { b: phone, badge: 'bubble' },
  kdesystemsettings: { b: monitor, badge: 'gear' },
  kfind: { b: page + C(11, 13, 3.5) + L(13.6, 15.6, 16.5, 18.5) },
  konsole: { b: win + P('M6 11.5l3 2.5-3 2.5') + L(11, 17, 16, 17) },
  ksystemlog: { b: P('M6 3.5h11.5a2 2 0 0 1 2 2V18a2.5 2.5 0 0 1-2.5 2.5H6.5A2.5 2.5 0 0 1 4 18V5.5a2 2 0 0 1 2-2Z') + F(C(7.5, 8, 1) + C(7.5, 12, 1) + C(7.5, 16, 1)) + L(10, 8, 16.5, 8) + L(10, 12, 16.5, 12) + L(10, 16, 14, 16) },
  kubuntuweb: { b: globe, badge: 'arrow' },
  kvantum: { b: P('M12 2.5 20.5 7.5v9L12 21.5l-8.5-5v-9Z') + P('M3.5 7.5 12 12.5l8.5-5M12 12.5v9') + F(C(16.3, 14.2, 1.5)) },
  kwallet: { b: P('M4 6.5A2 2 0 0 1 6 4.5h11v3') + R(3.5, 7.5, 17, 12.5, 2) + C(10, 13.8, 2.2) + P('M12.2 13.8h6M16 13.8v2.2') },
  kwrite: { b: page + P('M17.5 11.5l2.5 2.5-7 7h-2.5v-2.5Z') + L(8.5, 9.5, 12, 9.5) + L(8.5, 13, 11, 13) },
  kate: { b: win + P('M8.5 11.5l-2.5 2.5 2.5 2.5M15.5 11.5l2.5 2.5-2.5 2.5M13 11l-2 6') },
  menuedit: { b: L(3.5, 5.5, 13, 5.5) + L(3.5, 10, 13, 10) + L(3.5, 14.5, 9, 14.5) + L(3.5, 19, 7, 19) + P('M17.5 8.5l3 3-7.5 7.5h-3v-3Z') },
  managesoftware: { b: box, badge: 'gear' },
  printers: { b: P('M7 8V3.5h10V8') + R(3, 8, 18, 8.5, 2) + R(7, 13.5, 10, 7, 1) + F(C(17, 11, 1)) },
  reportproblem: { b: P('M12 3.5 21.5 20h-19Z') + L(12, 9.5, 12, 14.5) + F(C(12, 17.3, 1.2)) },
  restorelinks: { b: P('M10 14a3.5 3.5 0 0 0 5 0l3-3a3.5 3.5 0 0 0-5-5l-1 1M14 10a3.5 3.5 0 0 0-5 0l-3 3a3.5 3.5 0 0 0 5 5l1-1') + P('M3 6a5 5 0 0 1 4-3.5M3 2.5V6h3.5') },
  softwareupdates: { b: box, badge: 'up' },
  softwaresources: { b: R(3, 3.5, 18, 6, 1.5) + R(3, 14.5, 18, 6, 1.5) + F(C(6.5, 6.5, 1) + C(6.5, 17.5, 1)) + L(12, 9.5, 12, 14.5) + L(10, 6.5, 17.5, 6.5) + L(10, 17.5, 17.5, 17.5) },
  synaptic: { b: box, badge: 'down' },
  systemmonitor: { b: R(2.5, 4, 19, 16, 2) + P('M5 13h3l2-4.5 3 8 2-5h4') },
  systemsettings: { b: L(4, 7, 20, 7) + L(4, 12, 20, 12) + L(4, 17, 20, 17) + F(C(9, 7, 2.3) + C(15.5, 12, 2.3) + C(7, 17, 2.3)) },
  terminal: { b: R(2.5, 4, 19, 16, 3) + P('M6 9l3.5 3L6 15') + L(11.5, 15.5, 17.5, 15.5) },
  terminology: { b: R(2.5, 6, 16, 14, 2.5) + P('M5.5 10.5l3 2.5-3 2.5') + L(10, 16, 14.5, 16) + star(19.5, 4.5, 3, 1.2, 4) },
  texinfo: { b: P('M4 4.5A1.5 1.5 0 0 1 5.5 3H19v16H5.5A1.5 1.5 0 0 0 4 20.5ZM4 20.5A1.5 1.5 0 0 0 5.5 22H19v-3') + L(11.5, 9.5, 11.5, 15) + F(C(11.5, 6.8, 1.2)) },
  timeshift: { b: P('M4 12a8 8 0 1 0 2.4-5.7M4 3.5V8h4.5') + P('M12 8v4.5l3 1.8') },
  volumecontrol: { b: L(6, 3.5, 6, 20.5) + L(12, 3.5, 12, 20.5) + L(18, 3.5, 18, 20.5) + F(R(3.5, 12, 5, 3.5, 1) + R(9.5, 6, 5, 3.5, 1) + R(15.5, 15, 5, 3.5, 1)) },
  virtmanager: { b: monitor + R(6.5, 6.5, 11, 7, 1) + L(6.5, 8.8, 17.5, 8.8) },
  nvidiasettings: { b: R(2.5, 6.5, 19, 10, 1.5) + C(9, 11.5, 3) + L(14.5, 9.5, 19, 9.5) + L(14.5, 13.5, 19, 13.5) + P('M5 16.5v3M8 16.5v3M11 16.5v3') },
  elementaryconfig: { b: P('M8 5.5h-3v13h3M8 12h-3') + C(15, 12, 6.5) + C(15, 12, 2) },
  elementaryperf: { b: P('M3.5 17.5a8.5 8.5 0 1 1 17 0') + L(12, 17.5, 16, 11) + F(C(12, 17.5, 1.6)) + L(5, 20.5, 19, 20.5) },
  elementarytest: { b: P('M9 3.5h6M10 3.5v6L4.5 19a1.5 1.5 0 0 0 1.3 2.2h12.4a1.5 1.5 0 0 0 1.3-2.2L14 9.5v-6') + L(7, 15, 17, 15) },
  // ——— internet and communication ———
  chromium: { b: globe + R(14, 14, 8, 6, 1.2) },
  workchrome: { b: R(3, 8, 18, 12.5, 2) + P('M9 8V5.5A1.5 1.5 0 0 1 10.5 4h3A1.5 1.5 0 0 1 15 5.5V8') + C(12, 14.2, 3.4) + L(8.6, 14.2, 15.4, 14.2) },
  claude: { b: P('M4 4.5h16a1.5 1.5 0 0 1 1.5 1.5v10a1.5 1.5 0 0 1-1.5 1.5H10l-5 4v-4H4A1.5 1.5 0 0 1 2.5 16V6A1.5 1.5 0 0 1 4 4.5Z') + L(12, 7.5, 12, 14.5) + L(9, 9.2, 15, 12.8) + L(15, 9.2, 9, 12.8) },
  discord: { b: P('M4 13v-1.5a8 8 0 0 1 16 0V13') + R(2.5, 12, 4, 6, 1.5) + R(17.5, 12, 4, 6, 1.5) + P('M19.5 18v.5a3 3 0 0 1-3 3H13') + F(C(12, 21.5, 1.3)) },
  betterbird: { b: R(2.5, 5, 19, 14, 2) + P('M3 6l9 7 9-7') + P('M14 15c2-.5 4.5 0 6 1.5-1.7.2-3 .9-4 2') },
  filezilla: { b: R(2.5, 4, 7.5, 6.5, 1.2) + R(14, 13.5, 7.5, 6.5, 1.2) + P('M12.5 5.5h6v5M16.5 8.5l2 2 2-2M11.5 18.5h-6v-5M7.5 15.5l-2-2-2 2') },
  freetube: { b: R(2.5, 3.5, 19, 12, 2.5) + F(P('M10 6.8v5.4l4.5-2.7Z')) + L(4, 18.5, 20, 18.5) + L(4, 21.5, 14, 21.5) },
  qbittorrent: { b: F(C(5, 5, 1.6) + C(12, 3.5, 1.6) + C(19, 5, 1.6) + C(3.5, 11, 1.6) + C(20.5, 11, 1.6)) + P('M12 7.5v11M7.5 14l4.5 4.5 4.5-4.5') + L(6, 21, 18, 21) },
  signal: { b: P('M12 3.5a8.5 8.5 0 0 1 0 17c-1.5 0-3-.4-4.2-1.1L3.5 20.5l1.1-4.3A8.5 8.5 0 0 1 12 3.5Z') + R(9, 11.5, 6, 4.5, 1) + P('M10.2 11.5V10a1.8 1.8 0 0 1 3.6 0v1.5') },
  tor: { b: P('M12 21a7 7 0 0 1-7-7c0-4 3.5-6.5 7-9 3.5 2.5 7 5 7 9a7 7 0 0 1-7 7Z') + P('M12 18.5a4.5 4.5 0 0 1-4.5-4.5c0-2.5 2.2-4.2 4.5-5.8 2.3 1.6 4.5 3.3 4.5 5.8a4.5 4.5 0 0 1-4.5 4.5Z') + P('M12 5c0-1.5.8-2.3 2-2.5') },
  torsettings: { b: P('M12 21a7 7 0 0 1-7-7c0-4 3.5-6.5 7-9 3.5 2.5 7 5 7 9a7 7 0 0 1-7 7Z') + P('M12 18.5a4.5 4.5 0 0 1-4.5-4.5c0-2.5 2.2-4.2 4.5-5.8') + P('M12 5c0-1.5.8-2.3 2-2.5'), badge: 'gear' },
  nextcloud: { b: P('M7 19.5h10.5a4 4 0 0 0 .5-8 6 6 0 0 0-11.5-1A4.5 4.5 0 0 0 7 19.5Z') + P('M9.5 13.5a2.5 2.5 0 0 1 4.3-1.7M14.5 15a2.5 2.5 0 0 1-4.3 1.7M14 10.5v1.5h-1.5M10 18v-1.5h1.5') },
  remmina: { b: monitor + P('M7.5 12.5l4-4M8 8.5h3.5V12') + R(12.5, 9.5, 4, 3.5, .8) },
  rustdesk: { b: R(2, 4, 9, 7, 1.5) + R(13, 13, 9, 7, 1.5) + L(6.5, 11, 6.5, 13) + P('M6.5 16.5h4M17.5 4v6.5') + P('M15.5 8.5l2 2 2-2M8.5 14.5l2 2-2 2') },
  moonlight: { b: P('M19 15.5A8.5 8.5 0 1 1 8.5 4 7 7 0 0 0 19 15.5Z') + F(P('M15.5 5.5v5l4-2.5Z')) },
  ktailctl: { b: F(C(6, 6, 1.6) + C(12, 6, 1.6) + C(18, 6, 1.6) + C(6, 12, 1.6) + C(18, 12, 1.6) + C(6, 18, 1.6) + C(12, 18, 1.6) + C(18, 18, 1.6)) + C(12, 12, 2.4) + P('M12 6v3.6M6 12h3.6M18 12h-3.6M12 18v-3.6') },
  worldmonitor: { b: C(12, 12, 9) + P('M12 3c-3 3-3 15 0 18M12 3c3 3 3 15 0 18') + P('M3 12h4l1.8-3.5 2.5 7 2-5 1.4 1.5H21') },
  // ——— media and graphics ———
  audacity: { b: P('M2.5 12h2M5.5 8v8M8.5 4.5v15M11.5 9v6M14.5 6v12M17.5 9.5v5M20.5 11v2') },
  blender: { b: P('M12 5.5 18 9v7l-6 3.5L6 16V9Z') + P('M6 9l6 3.5L18 9M12 12.5v7') + P('M4.5 7.5A9.5 4 -20 0 1 21 5') },
  digikam: { b: R(4.5, 2.5, 13, 9, 1.5) + P('M3 9v11a1.5 1.5 0 0 0 1.5 1.5H17') + P('M4 9H2.5') + R(7.5, 13, 14, 8.5, 1.5) + C(14.5, 17.2, 2.4) + P('M17 13l1-1.5h2l1 1.5') },
  gimp: { b: R(2.5, 5, 13, 11, 2) + C(7, 9, 1.6) + P('M3 14l4-3.5 3 2.5 2.5-2 3 3') + P('M21.5 4.5 14 12M14 12c-2.5-.5-4.5 1-4.5 3.5 0 1-1 2-2 2.5 2.5 1 6 0 6.8-3') },
  gwenview: { b: R(2.5, 3.5, 19, 13, 2) + P('M3 14l5-4 3.5 3 3-2.5 6 5') + P('M5 21c2-2.5 4.5-3.5 7-3.5s5 1 7 3.5') + F(C(12, 20.4, 1.1)) },
  handbrake: { b: R(2.5, 6, 11, 12, 1.5) + L(5.5, 6, 5.5, 18) + L(10.5, 6, 10.5, 18) + L(2.5, 10, 5.5, 10) + L(2.5, 14, 5.5, 14) + L(10.5, 10, 13.5, 10) + L(10.5, 14, 13.5, 14) + P('M15.5 12h6M18.5 9l3 3-3 3') },
  imagemagick: { b: L(4, 20, 14, 10) + P('M14 10l2 2') + star(17, 7, 4.5, 1.8, 4) + F(C(6, 6, 1) + C(20, 15, 1)) },
  inkscape: { b: P('M12 3 17 12l-5 9-5-9Z') + C(12, 12.5, 1.6) + P('M12 3v8') + P('M3 20c3-6 6 0 9-7M15 9c3 3 6-1 6.5-4') },
  jellyfin: { b: P('M3.5 11 12 3.5l8.5 7.5M5.5 9.5V20h13V9.5') + F(P('M10 11.5v6l5-3Z')) },
  icefin: { b: L(12, 2.5, 12, 21.5) + L(3.8, 7.2, 20.2, 16.8) + L(3.8, 16.8, 20.2, 7.2) + P('M10 4l2 2 2-2M10 20l2-2 2 2'), badge: 'play' },
  kdenlive: { b: R(2.5, 4, 19, 16, 2) + R(5, 7, 8, 3.5, 1) + R(9, 12, 9.5, 3.5, 1) + L(5, 17.5, 14, 17.5) + L(15.5, 5.5, 15.5, 18.5) },
  lollypop: { b: C(12, 9, 6.5) + P('M12 9a2 2 0 0 1 2 2 3.5 3.5 0 0 1-5.5 1.5A5 5 0 0 1 15 4.5') + L(12, 15.5, 12, 22) },
  mpv: { b: R(2.5, 3.5, 19, 17, 4) + F(P('M9.5 8v8l6.5-4Z')) },
  picard: { b: P('M3.5 4h8l9 9-7.5 7.5-9-9ZM3.5 4v8') + F(C(7.5, 8, 1.4)) + P('M13 18v-5.5l3-.8v4.5') + F(C(12, 18, 1.5) + C(15, 15.5, 1.5)) },
  obs: { b: R(2.5, 6, 15, 12, 2) + F(C(10, 12, 2.8)) + P('M19 9a4.5 4.5 0 0 1 0 6M21.5 6.5a8 8 0 0 1 0 11') },
  okular: { b: page + P('M6 15s2-3.5 6-3.5 6 3.5 6 3.5-2 3.5-6 3.5-6-3.5-6-3.5Z') + F(C(12, 15, 1.4)) },
  spectacle: { b: P('M3.5 8V5a1.5 1.5 0 0 1 1.5-1.5h3M16 3.5h3A1.5 1.5 0 0 1 20.5 5v3M20.5 16v3a1.5 1.5 0 0 1-1.5 1.5h-3M8 20.5H5A1.5 1.5 0 0 1 3.5 19v-3') + C(12, 12, 4) + L(12, 6, 12, 8) + L(12, 16, 12, 18) + L(6, 12, 8, 12) + L(16, 12, 18, 12) },
  spotify: { b: P('M9 18V5.5l10-2V15') + C(6.5, 18, 2.5) + C(16.5, 15, 2.5) + P('M2.5 9.5c1-1 2-1 3 0M2.5 13c1-1 2-1 3 0') },
  vlc: { b: P('M10 3.5h4l5 15H5Z') + P('M8.3 10.5h7.4M7.2 14h9.6') + R(3, 18.5, 18, 2.5, 1) },
  poweriso: { b: disc + P('M12 3v3.5M12 17.5V21') + R(10.5, 6.5, 3, 3, .5) },
  rpiimager: { b: P('M6 2.5h8l4 4v15H6Z') + P('M9 2.5v3M12 2.5v3M15 4.5v1') + P('M12 10v7M9 14l3 3 3-3') },
  balenaetcher: { b: R(6.5, 9, 11, 12.5, 2) + R(8.5, 4, 7, 5, 1) + P('M10.5 6h1M12.5 6h1') + P('M12.8 11.5l-3 4.5h2.5l-1 3.5 3-4.5h-2.5Z') },
  appimagepool: { b: R(4, 3, 7, 7, 1.5) + R(13, 3, 7, 7, 1.5) + R(8.5, 10.5, 7, 7, 1.5) + P('M2.5 19.5c2 1.5 3.5 1.5 5 0s3-1.5 4.5 0 3 1.5 4.5 0 3-1.5 5 0') },
  gearlever: { b: gear(9, 15, 6.5, 4.8, 2) + L(13, 11, 20, 4) + F(C(20, 4, 2)) },
  curseforge: { b: P('M3 7.5h14c0 2.5 2 3.5 4.5 3.5-1 2.5-3.5 3.5-6 3.5H9.5C7 14.5 4.5 12 3 7.5Z') + P('M9 14.5l-1.5 4h9L15 14.5M6 20.5h12') },
  qgis: { b: P('M3 6l6-2.5 6 2.5 6-2.5v14L15 20l-6-2.5L3 20Z') + L(9, 3.5, 9, 17.5) + L(15, 6, 15, 20) + P('M17.8 13.5s-2-2-2-3.3a2 2 0 0 1 4 0c0 1.3-2 3.3-2 3.3Z') },
  grass: { b: P('M2.5 18.5c3-1.5 6-1.5 9.5 0s6.5 1.5 9.5 0M2.5 14.5c3-1.5 6-1.5 9.5 0') + P('M7 13.5c0-4-1-7-3-9.5M12 13.5c0-4 .5-7 2-10M16.5 14c.5-3 2-5.5 4.5-7') },
  qtassistant: { b: P('M4 4.5A1.5 1.5 0 0 1 5.5 3H12v18H5.5A1.5 1.5 0 0 1 4 19.5ZM20 4.5A1.5 1.5 0 0 0 18.5 3H12v18h6.5a1.5 1.5 0 0 0 1.5-1.5Z') + C(16, 10.5, 2.2) + L(17.3, 12, 18.5, 13.5) },
  qtdesigner: { b: win + R(5.5, 11, 6, 6, 1) + L(14, 11, 18.5, 11) + L(14, 14, 18.5, 14) + R(14, 16, 4.5, 2, .8) },
  qtlinguist: { b: P('M3 4h10a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1H8l-3 2.5V12H3a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1Z') + P('M21 11H11a1 1 0 0 0-1 1v6a1 1 0 0 0 1 1h5l3 2.5V19h2a1 1 0 0 0 1-1v-6a1 1 0 0 0-1-1Z') + P('M6 9.5l2-4 2 4') + L(13, 15, 19, 15) },
  vscode: { b: win + P('M8 11.5 5.5 14 8 16.5M16 11.5l2.5 2.5-2.5 2.5M13 10.5l-2 7') },
  vim: { b: P('M3 4.5h6M15 4.5h6M5 4.5l7 15 7-15') + L(14, 19.5, 18.5, 19.5) },
  idle: { b: win + P('M15.5 11c-1.5-1.5-6-1-6 1.2s5 1.6 5 3.8-4 2.6-6 1.2') },
  idle314: { b: win + P('M15.5 11c-1.5-1.5-6-1-6 1.2s5 1.6 5 3.8-4 2.6-6 1.2'), badge: 'pi' },
  rhinote: { b: P('M4 3.5h16v11l-6 6H4Z') + P('M14 20.5v-6h6') + L(7.5, 8, 16, 8) + L(7.5, 11.5, 13, 11.5) },
  keepassxc: { b: R(4, 10, 16, 11, 2.5) + P('M8 10V7a4 4 0 0 1 8 0v3') + C(12, 14.5, 1.8) + L(12, 16.3, 12, 18.5) },
  kisel: { b: P('M14 3.5l6.5 6.5-3 3-6.5-6.5Z') + L(11, 13, 4, 20) + P('M11 6.5l-2 2 6.5 6.5 2-2') },
  openrgb: { b: C(12, 8.5, 5) + C(8.5, 14.5, 5) + C(15.5, 14.5, 5) },
  libreoffice: { b: P('M7 2.5h7l4 4v12H7Z') + P('M14 2.5v4h4') + P('M4.5 6v15.5h11') },
  lobase: { b: P('M4.5 6c0-1.7 3.4-3 7.5-3s7.5 1.3 7.5 3v12c0 1.7-3.4 3-7.5 3s-7.5-1.3-7.5-3Z') + P('M4.5 6c0 1.7 3.4 3 7.5 3s7.5-1.3 7.5-3M4.5 12c0 1.7 3.4 3 7.5 3s7.5-1.3 7.5-3') },
  localc: { b: R(3, 3.5, 18, 17, 2) + L(3, 8.5, 21, 8.5) + L(3, 14.5, 21, 14.5) + L(9, 3.5, 9, 20.5) + L(15, 3.5, 15, 20.5) },
  lodraw: { b: C(8, 8, 4.5) + R(12, 12, 8.5, 8.5, 1.2) + P('M5 20.5 8.5 14l3.5 6.5Z') },
  loimpress: { b: R(2.5, 3.5, 19, 12, 1.5) + L(12, 15.5, 12, 18.5) + L(8, 21.5, 12, 18.5) + L(16, 21.5, 12, 18.5) + P('M6.5 12.5l3-3.5 2.5 2 3.5-4') },
  lomath: { b: P('M17.5 4.5h-11l6 7.5-6 7.5h11') },
  lowriter: { b: page + L(8.5, 10, 15.5, 10) + L(8.5, 13.5, 15.5, 13.5) + L(8.5, 17, 13, 17) },
  // ——— game launchers and tools ———
  steam: { b: pad + P('M10 5.5c0-1.2 1-1.5 1-2.5M13.5 5.5c0-1.2 1-1.5 1-2.5') },
  heroic: { b: shield + L(12, 6.5, 12, 17) + L(9, 9.5, 15, 9.5) },
  lutris: { b: R(4, 17, 16, 4, 1.5) + L(10, 17, 10, 9) + F(C(10, 7, 3.2)) + F(C(15.5, 14.5, 1.3)) },
  prismlauncher: { b: P('M12 3.5 20.5 19h-17Z') + P('M2 12.5h6.5M15 10.5l7-2M15.5 13l6.5.5M15 15.5l6 3') },
  mcpelauncher: { b: P('M12 3.5 20 7.5v9L12 20.5l-8-4v-9Z') + P('M4 7.5 12 11.5l8-4M12 11.5v9') + P('M4 10l8 4 8-4') },
  protonplus: { b: R(3, 3, 12, 10, 1.5) + R(6.5, 7.5, 12, 10, 1.5), badge: 'plus' },
  winezgui: { b: win + P('M9 10.5h6c0 3-1.3 4.5-3 4.5s-3-1.5-3-4.5ZM12 15v2.5M10 18h4') },
  winetricks: { b: wineglass + L(15.5, 21, 21, 15.5) + star(19.5, 11.5, 2.5, 1, 4) },
  eaapp: { b: P('M12 2.5 20.5 7.3v9.4L12 21.5l-8.5-4.8V7.3Z') + F(P('M10 8.5v7l6-3.5Z')) },
  emudeck: { b: R(2, 6.5, 20, 11, 3) + R(7, 8.5, 10, 7, 1) + F(C(4.5, 12, 1.2) + C(19.5, 12, 1.2)) },
  esde: { b: R(8.5, 5, 7, 14, 1.5) + P('M5.5 7v10M2.5 9v6M18.5 7v10M21.5 9v6') + F(P('M11 10v4l3-2Z')) },
  retroarch: { b: cartridge },
  azahar: { b: R(5, 2.5, 14, 9, 1.5) + R(7.5, 4.5, 9, 5, .8) + R(5, 12.5, 14, 9, 1.5) + R(9, 14, 6, 4, .8) + F(C(7, 19.5, .9) + C(17, 19.5, .9)) },
  cemu: { b: R(2, 6, 20, 12, 4) + R(7.5, 8, 9, 8, 1) + F(C(4.7, 10, 1) + C(19.3, 10, 1) + C(19.3, 14, 1)) + L(3.8, 14, 5.6, 14) },
  dolphinemu: { b: P('M5 6.5h14v11H5Z') + P('M8.5 6.5V4.5h7v2') + C(12, 12, 3) + P('M5 17.5 3.5 20M19 17.5l1.5 2.5') },
  duckstation: { b: disc + P('M15.5 6.5c1.5-1 3.5-.5 4 1-.5.8-1.5 1-2.5.8') },
  dosboxstaging: { b: P('M4 3.5h13l3 3v14H4Z') + R(7.5, 3.5, 8, 5, .8) + R(7, 13, 10, 7.5, 1) + P('M9.5 15.5l1.5 1.2-1.5 1.2') },
  dosboxx: { b: R(2.5, 3.5, 19, 14, 3) + T(12, 13, 'C:\\', 7) + L(8, 21, 16, 21) + L(12, 17.5, 12, 21) },
  model2: { b: P('M6 2.5h12v5l-1.5 2v12h-9v-12L6 7.5Z') + R(8, 4, 8, 4, .8) + L(9, 12.5, 15, 12.5) + F(C(10, 15, 1) + C(14, 15, 1)) },
  pcsx2: { b: R(8, 2.5, 8, 19, 1.5) + L(8, 7, 16, 7) + L(10, 10, 14, 10) + F(C(12, 18.5, 1)) },
  ppsspp: { b: R(1.5, 7, 21, 10, 5) + R(7, 8.5, 10, 7, .8) + F(C(4.3, 12, 1) + C(19.7, 11, .9) + C(19.7, 13.5, .9)) },
  rpcs3: { b: P('M3 15c0-5 4-9.5 9-9.5s9 4.5 9 9.5v1.5H3Z') + L(3, 13.5, 21, 13.5) + F(C(17.5, 15, .9)) + L(5, 19.5, 19, 19.5) },
  ryujinx: { b: R(2.5, 4, 5, 16, 2.5) + R(16.5, 4, 5, 16, 2.5) + R(8.5, 5.5, 7, 13, 1) + F(C(5, 9, 1) + C(19, 14, 1)) },
  scummvm: { b: P('M4 3.5v13l3.5-3 2.5 5.5 2.2-1-2.5-5.5H14Z') + L(15, 10, 21, 10) + L(15, 14, 21, 14) + L(15, 18, 19.5, 18) },
  shadps4: { b: pad + L(10, 9.8, 14, 9.8) },
  supermodel: { b: P('M6 2.5h12v5l-1.5 2v12h-9v-12L6 7.5Z') + R(8, 4, 8, 4, .8) + C(12, 14, 2.5) + L(9.5, 14, 14.5, 14) },
  vita3k: { b: R(1.5, 6.5, 21, 11, 5.5) + R(7, 8, 10, 8, .8) + C(4.3, 10.3, 1) + C(19.7, 10.3, 1) + F(C(19.7, 14, .9)) },
  xemu: { b: P('M6.5 7h11a4 4 0 0 1 4 3.5l.9 5.5a2.8 2.8 0 0 1-5 2L16 16.5H8L6.6 18a2.8 2.8 0 0 1-5-2l.9-5.5A4 4 0 0 1 6.5 7Z') + C(8, 11, 1.6) + F(C(15, 10, 1) + C(17, 12, 1) + C(15, 14, 1) + C(13, 12, 1)) },
  xenia: { b: C(12, 12, 3.5) + P('M5.3 8.5A8 8 0 0 1 8.5 5.3M15.5 5.3a8 8 0 0 1 3.2 3.2M18.7 15.5a8 8 0 0 1-3.2 3.2M8.5 18.7a8 8 0 0 1-3.2-3.2') },
  flashpoint: { b: P('M3.5 4h17v4h-17ZM5 8v12h14V8') + P('M12.8 9.5l-3 4.5h2.5l-1 4 3-4.5h-2.5Z') },
  setup: { b: box, badge: 'plus' },
  wmcsetup: { b: R(8, 2.5, 8, 19, 3) + C(12, 7, 2) + F(C(10.3, 12, .9) + C(13.7, 12, .9) + C(10.3, 15, .9) + C(13.7, 15, .9)), badge: 'down' },
  win95: { b: R(4, 2.5, 16, 12, 1.5) + R(6.5, 4.5, 11, 8, .8) + P('M5 17.5h14l1.5 4h-17Z') + T(12, 10.6, '95', 5.5) },
  win98: { b: R(2.5, 3, 15, 11.5, 1.5) + R(4.5, 5, 11, 7.5, .8) + P('M20 9v12.5M17.5 21.5h5M9 14.5v3h-3') + T(10, 11, '98', 5.5) },
  winmediacenter: { b: R(7, 2, 10, 20, 3) + C(12, 8.5, 3) + F(C(12, 8.5, 1)) + F(C(10, 14.5, .9) + C(14, 14.5, .9) + C(10, 17.5, .9) + C(14, 17.5, .9)) },
};

// desktop file id → glyph key (a soundtrack or second launcher of the same thing shares or badges its key)
const GLYPH_FOR_ID = { 'org.kde.bluedevilwizard.desktop': 'bluetoothadd',
  'software-properties-drivers-lxqt.desktop': 'drivers', 'software-properties-drivers.desktop': 'drivers',
  'io.github.prateekmedia.appimagepool.desktop': 'appimagepool',
  'org.kde.ark.desktop': 'ark', 'org.audacityteam.Audacity.desktop': 'audacity', 'Azahar.desktop': 'azahar',
  'balena-etcher.desktop': 'balenaetcher', 'eu.betterbird.Betterbird.desktop': 'betterbird', 'blender.desktop': 'blender', 'blender_blender.desktop': 'blender',
  'org.kde.bluedevilsendfile.desktop': 'bluesend', 'btrfs-assistant.desktop': 'btrfs',
  'Cemu.desktop': 'cemu', 'chromium.desktop': 'chromium', 'clamtk.desktop': 'clamtk', 'com.anthropic.Claude.desktop': 'claude',
  'org.coolercontrol.CoolerControl.desktop': 'coolercontrol', 'org.kde.drkonqi.coredump.gui.desktop': 'crashviewer', 'curseforge.desktop': 'curseforge',
  'org.kde.digikam.desktop': 'digikam', 'com.discordapp.Discord.desktop': 'discord', 'org.kde.discover.desktop': 'discover',
  'org.gnome.DiskUtility.desktop': 'disks', 'org.kde.dolphin.desktop': 'dolphinfm', 'org.DolphinEmu.dolphin-emu.desktop': 'dolphinemu',
  'io.github.dosbox-staging.desktop': 'dosboxstaging', 'com.dosbox_x.DOSBox-X.desktop': 'dosboxx', 'org.kubuntu.driver-manager.desktop': 'drivermanager',
  'org.duckstation.DuckStation.desktop': 'duckstation', 'DuckStation.desktop': 'duckstation', 'net.lutris.ea-app-2.desktop': 'eaapp',
  'elementary_config.desktop': 'elementaryconfig', 'elementary_perf.desktop': 'elementaryperf', 'elementary_test.desktop': 'elementarytest',
  'org.kde.plasma.emojier.desktop': 'emojier', 'EmuDeck.desktop': 'emudeck', 'ES-DE.desktop': 'esde',
  'org.kde.filelight.desktop': 'filelight', 'org.filezillaproject.Filezilla.desktop': 'filezilla',
  'flashpoint-archive-unofficial_flashpoint-archive.desktop': 'flashpoint', 'com.github.tchx84.Flatseal.desktop': 'flatseal',
  'freetube_freetube.desktop': 'freetube', 'it.mijorus.gearlever.desktop': 'gearlever',
  'gimp_gimp.desktop': 'gimp', 'gparted.desktop': 'gparted', 'grass84.desktop': 'grass', 'org.kde.gwenview.desktop': 'gwenview', 'fr.handbrake.ghb.desktop': 'handbrake',
  'org.gnome.Yelp.desktop': 'help', 'org.kde.khelpcenter.desktop': 'helpcenter', 'com.heroicgameslauncher.hgl.desktop': 'heroic',
  'org.kfocus.web.howtos.desktop': 'howtos', 'htop.desktop': 'htop', 'io.github.stealthx3.IcefinPlayer.desktop': 'icefin', 'idle.desktop': 'idle',
  'idle-python3.14.desktop': 'idle314', 'display-im7.q16.desktop': 'imagemagick', 'org.kde.kinfocenter.desktop': 'infocenter',
  'org.inkscape.Inkscape.desktop': 'inkscape', 'im-config.desktop': 'inputmethod', 'calamares.desktop': 'installsystem',
  'org.jellyfin.JellyfinDesktop.desktop': 'jellyfin', 'org.kde.kate.desktop': 'kate', 'org.kde.kcalc.desktop': 'kcalc',
  'org.kde.kcharselect.desktop': 'kcharselect', 'org.kde.kdeconnect.app.desktop': 'kdeconnect', 'org.kde.kdeconnect.nonplasma.desktop': 'kdeconnectind',
  'org.kde.kdeconnect.sms.desktop': 'kdeconnectsms', 'kdesystemsettings.desktop': 'kdesystemsettings', 'org.kde.kdenlive.desktop': 'kdenlive',
  'org.keepassxc.KeePassXC.desktop': 'keepassxc', 'org.kde.kfind.desktop': 'kfind', 'io.github.seinedkoda.kisel.desktop': 'kisel',
  'org.kde.konsole.desktop': 'konsole', 'org.kde.ksystemlog.desktop': 'ksystemlog', 'org.fkoehler.KTailctl.desktop': 'ktailctl',
  'org.kubuntu.web.home.desktop': 'kubuntuweb', 'kvantummanager.desktop': 'kvantum', 'org.kde.kwalletmanager.desktop': 'kwallet',
  'org.kde.kwrite.desktop': 'kwrite',
  'org.libreoffice.LibreOffice.desktop': 'libreoffice', 'org.libreoffice.LibreOffice.base.desktop': 'lobase', 'org.libreoffice.LibreOffice.calc.desktop': 'localc',
  'org.libreoffice.LibreOffice.draw.desktop': 'lodraw', 'org.libreoffice.LibreOffice.impress.desktop': 'loimpress', 'org.libreoffice.LibreOffice.math.desktop': 'lomath',
  'org.libreoffice.LibreOffice.writer.desktop': 'lowriter', 'org.gnome.Lollypop.desktop': 'lollypop', 'net.lutris.Lutris.desktop': 'lutris', 'org.kubuntu.manage-software.desktop': 'managesoftware', 'org.kde.kmenuedit.desktop': 'menuedit',
  'net.lutris.windows-95-7.desktop': 'win95', 'net.lutris.microsoft-windows-98-6.desktop': 'win98',
  'io.mrarm.mcpelauncher.desktop': 'mcpelauncher', 'Model 2 Emulator (Proton).desktop': 'model2', 'moonlight_moonlight.desktop': 'moonlight',
  'mpv.desktop': 'mpv', 'org.musicbrainz.Picard.desktop': 'picard', 'com.nextcloud.desktopclient.nextcloud.desktop': 'nextcloud', 'nvidia-settings.desktop': 'nvidiasettings', 'com.obsproject.Studio.desktop': 'obs',
  'org.kde.okular.desktop': 'okular', 'okular_okular.desktop': 'okular', 'openrgb.desktop': 'openrgb', 'PCSX2-QT.desktop': 'pcsx2',
  'com.poweriso.PowerISO.desktop': 'poweriso', 'org.ppsspp.PPSSPP.desktop': 'ppsspp', 'system-config-printer.desktop': 'printers',
  'org.prismlauncher.PrismLauncher.desktop': 'prismlauncher', 'com.vysp3r.ProtonPlus.desktop': 'protonplus', 'org.qbittorrent.qBittorrent.desktop': 'qbittorrent', 'org.qgis.qgis.desktop': 'qgis',
  'assistant-qt5.desktop': 'qtassistant', 'designer-qt5.desktop': 'qtdesigner', 'linguist-qt5.desktop': 'qtlinguist', 'rpi-imager_rpi-imager.desktop': 'rpiimager', 'remmina_remmina.desktop': 'remmina',
  'apport-kde.desktop': 'reportproblem', 'org.kubuntu.restore-desktop-links.desktop': 'restorelinks', 'org.libretro.RetroArch.desktop': 'retroarch',
  'rhinote.desktop': 'rhinote', 'RPCS3.desktop': 'rpcs3', 'rustdesk.desktop': 'rustdesk',
  'Ryujinx.desktop': 'ryujinx', 'org.scummvm.ScummVM.desktop': 'scummvm', 'io.github.fastrizwaan.WineZGUI_Setup.desktop': 'setup',
  'ShadPS4.desktop': 'shadps4', 'org.signal.Signal.desktop': 'signal', 'software-properties-gtk.desktop': 'softwareupdates',
  'software-properties-lxqt.desktop': 'softwaresources',
  'org.kde.spectacle.desktop': 'spectacle', 'spotify.desktop': 'spotify', 'spotify_spotify.desktop': 'spotify',
  'steam.desktop': 'steam',
  'com.supermodel3.Supermodel.desktop': 'supermodel',
  'synaptic.desktop': 'synaptic', 'org.kde.plasma-systemmonitor.desktop': 'systemmonitor', 'systemsettings.desktop': 'systemsettings',
  'org.gnome.Terminal.desktop': 'terminal', 'terminology.desktop': 'terminology', 'info.desktop': 'texinfo', 'timeshift-gtk.desktop': 'timeshift',
  'org.torproject.torbrowser-launcher.desktop': 'tor', 'org.torproject.torbrowser-launcher.settings.desktop': 'torsettings', 'vim.desktop': 'vim',
  'virt-manager.desktop': 'virtmanager', 'code_code.desktop': 'vscode', 'Vita3K.desktop': 'vita3k', 'vlc.desktop': 'vlc', 'vlc_vlc.desktop': 'vlc',
  'org.pulseaudio.pavucontrol.desktop': 'volumecontrol', 'net.lutris.windows-media-center-11.desktop': 'winmediacenter', 'winetricks.desktop': 'winetricks', 'io.github.fastrizwaan.WineZGUI.desktop': 'winezgui',
  'io.github.fastrizwaan.WineZGUI_wmcsetup-x64.desktop': 'wmcsetup', 'google-chrome.desktop': 'workchrome', 'world_monitor.desktop': 'worldmonitor',
  'app.xemu.xemu.desktop': 'xemu', 'xenia.desktop': 'xenia',
};

function glyphBody(key, bg) {
  const g = G[key];
  if (!g) return '';
  if (!g.badge) return g.b;
  // knockout disc in the background color, then the badge scaled into it
  const cx = 18.5, cy = 18.5, r = 5.6, s = 0.38;
  return g.b + `<circle cx="${cx}" cy="${cy}" r="${r + 1}" fill="${bg}" stroke="none"/>`
    + `<g transform="translate(${cx - 12 * s} ${cy - 12 * s}) scale(${s})" stroke-width="${2 / s * 0.75}">${BADGE[g.badge]}</g>`;
}
function appGlyph(key, x, y, size, color, o = {}) {
  if (!G[key]) return '';
  const s = size / 24, sw = o.sw || 2, bg = o.bg || '#ffffff';
  return `<g transform="translate(${(x - size / 2).toFixed(1)} ${(y - size / 2).toFixed(1)}) scale(${s.toFixed(4)})" fill="none" stroke="${color}" stroke-width="${sw}" stroke-linecap="round" stroke-linejoin="round" color="${color}">${glyphBody(key, bg)}</g>`;
}
const glyphKeyFor = id => GLYPH_FOR_ID[id];

module.exports = { appGlyph, glyphKeyFor, GLYPH_FOR_ID, G, BADGE };
