// v8h-88: van be mat ve bang code (khong dung anh ngoai): co, dat, cat, da, da lat, vo cay, la, ngoi, tuong, nuoc.
import * as THREE from 'three';

export function rng(seed) {
  let s = seed >>> 0;
  return () => {
    s = (s + 0x6D2B79F5) >>> 0;
    let t = s;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

// nhieu gia tri lap lai theo chu ky (tile khong lo duong noi)
function luoiNhieu(n, seed) {
  const r = rng(seed);
  const g = new Float32Array(n * n);
  for (let i = 0; i < n * n; i++) g[i] = r();
  return (x, y) => {
    const x0 = Math.floor(x), y0 = Math.floor(y);
    const fx = x - x0, fy = y - y0;
    const sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
    const a = g[((y0 % n + n) % n) * n + ((x0 % n + n) % n)];
    const b = g[((y0 % n + n) % n) * n + (((x0 + 1) % n + n) % n)];
    const c = g[(((y0 + 1) % n + n) % n) * n + ((x0 % n + n) % n)];
    const d = g[(((y0 + 1) % n + n) % n) * n + (((x0 + 1) % n + n) % n)];
    return (a * (1 - sx) + b * sx) * (1 - sy) + (c * (1 - sx) + d * sx) * sy;
  };
}

export function fbmTile(size, seed, oct = 5, base = 4) {
  const ns = [];
  for (let o = 0; o < oct; o++) ns.push(luoiNhieu(base << o, seed + o * 101));
  const out = new Float32Array(size * size);
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      let v = 0, a = 0.5, t = 0;
      for (let o = 0; o < oct; o++) {
        const f = (base << o) / size;
        v += ns[o](x * f, y * f) * a;
        t += a;
        a *= 0.5;
      }
      out[y * size + x] = v / t;
    }
  }
  return out;
}

function canvas(size) {
  const c = document.createElement('canvas');
  c.width = c.height = size;
  return c;
}

function tron(a, b, t) {
  return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
}

function tex(c, lap = true, srgb = true) {
  const t = new THREE.CanvasTexture(c);
  if (lap) t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.anisotropy = 8;
  if (srgb) t.colorSpace = THREE.SRGBColorSpace;
  t.needsUpdate = true;
  return t;
}

// anh do cao -> anh phap tuyen
export function phapTuyen(h, size, manh = 2.0) {
  const c = canvas(size);
  const g = c.getContext('2d');
  const img = g.createImageData(size, size);
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const l = h[y * size + ((x - 1 + size) % size)], r = h[y * size + ((x + 1) % size)];
      const u = h[((y - 1 + size) % size) * size + x], d = h[((y + 1) % size) * size + x];
      let nx = (l - r) * manh, ny = (u - d) * manh, nz = 1;
      const len = Math.hypot(nx, ny, nz);
      nx /= len; ny /= len; nz /= len;
      const i = (y * size + x) * 4;
      img.data[i] = (nx * 0.5 + 0.5) * 255;
      img.data[i + 1] = (ny * 0.5 + 0.5) * 255;
      img.data[i + 2] = (nz * 0.5 + 0.5) * 255;
      img.data[i + 3] = 255;
    }
  }
  g.putImageData(img, 0, 0);
  return tex(c, true, false);
}

function veMau(size, fn) {
  const c = canvas(size);
  const g = c.getContext('2d');
  const img = g.createImageData(size, size);
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const m = fn(x, y);
      const i = (y * size + x) * 4;
      img.data[i] = m[0];
      img.data[i + 1] = m[1];
      img.data[i + 2] = m[2];
      img.data[i + 3] = m.length > 3 ? m[3] : 255;
    }
  }
  g.putImageData(img, 0, 0);
  return c;
}

export function vanCo(S = 512) {
  const n1 = fbmTile(S, 11, 6, 4), n2 = fbmTile(S, 23, 4, 16);
  const c = veMau(S, (x, y) => {
    const a = n1[y * S + x], b = n2[y * S + x];
    let m = tron([58, 104, 34], [112, 150, 52], a);
    m = tron(m, [86, 120, 40], b * 0.6);
    const k = 0.82 + b * 0.36;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  // soi co
  const g = c.getContext('2d');
  const r = rng(5);
  for (let i = 0; i < S * 6; i++) {
    const x = r() * S, y = r() * S, l = 3 + r() * 7;
    const sang = r();
    g.strokeStyle = `rgba(${150 + sang * 60 | 0},${180 + sang * 50 | 0},${70 + sang * 40 | 0},${0.25 + r() * 0.3})`;
    g.lineWidth = 1;
    g.beginPath();
    g.moveTo(x, y);
    g.lineTo(x + (r() - 0.5) * 3, y - l);
    g.stroke();
  }
  const h = fbmTile(S, 31, 5, 16);
  return {map: tex(c), normal: phapTuyen(h, S, 3)};
}

export function vanDat(S = 512) {
  const n1 = fbmTile(S, 41, 6, 4), n2 = fbmTile(S, 43, 4, 32);
  const c = veMau(S, (x, y) => {
    const a = n1[y * S + x], b = n2[y * S + x];
    let m = tron([96, 70, 44], [150, 116, 76], a);
    const k = 0.8 + b * 0.4;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  const g = c.getContext('2d');
  const r = rng(9);
  for (let i = 0; i < 900; i++) {
    const x = r() * S, y = r() * S, s = 1 + r() * 3.5;
    const v = 110 + r() * 80;
    g.fillStyle = `rgba(${v},${v * 0.9 | 0},${v * 0.78 | 0},0.85)`;
    g.beginPath();
    g.ellipse(x, y, s, s * (0.6 + r() * 0.4), r() * 3, 0, Math.PI * 2);
    g.fill();
  }
  return {map: tex(c), normal: phapTuyen(fbmTile(S, 47, 5, 32), S, 4)};
}

export function vanCat(S = 512) {
  const n1 = fbmTile(S, 51, 5, 8), n2 = fbmTile(S, 53, 3, 64);
  const c = veMau(S, (x, y) => {
    const a = n1[y * S + x], b = n2[y * S + x];
    const m = tron([196, 176, 128], [232, 214, 168], a);
    const k = 0.9 + b * 0.2;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  // gon song cat
  const h = new Float32Array(S * S);
  for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) h[y * S + x] = Math.sin((x + n1[y * S + x] * 40) * 0.12) * 0.3 + n2[y * S + x] * 0.5;
  return {map: tex(c), normal: phapTuyen(h, S, 2)};
}

export function vanDa(S = 512, seed = 61, sang = 1) {
  const n1 = fbmTile(S, seed, 6, 4), n2 = fbmTile(S, seed + 2, 5, 16);
  const h = new Float32Array(S * S);
  const c = veMau(S, (x, y) => {
    const a = n1[y * S + x], b = n2[y * S + x];
    const ve = Math.abs(Math.sin((n1[y * S + x] * 12 + x * 0.01) * 3.0)) < 0.06 ? 0.65 : 1;
    h[y * S + x] = a * 0.7 + b * 0.3 - (ve < 1 ? 0.15 : 0);
    let m = tron([96, 94, 90], [156, 152, 144], a);
    m = tron(m, [120, 112, 96], b * 0.4);
    const k = (0.8 + b * 0.35) * ve * sang;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  return {map: tex(c), normal: phapTuyen(h, S, 5)};
}

// da lat quang truong (voronoi)
export function vanDaLat(S = 512) {
  const r = rng(71);
  const N = 7;
  const pts = [];
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) pts.push([(i + 0.15 + r() * 0.7) / N * S, (j + 0.15 + r() * 0.7) / N * S, 0.75 + r() * 0.4, r()]);
  const nz = fbmTile(S, 73, 5, 16);
  const h = new Float32Array(S * S);
  const c = veMau(S, (x, y) => {
    let d1 = 1e9, d2 = 1e9, best = null;
    for (const p of pts) {
      for (let oy = -1; oy <= 1; oy++) for (let ox = -1; ox <= 1; ox++) {
        const dx = x - (p[0] + ox * S), dy = y - (p[1] + oy * S);
        const d = dx * dx + dy * dy;
        if (d < d1) { d2 = d1; d1 = d; best = p; } else if (d < d2) d2 = d;
      }
    }
    const canh = Math.sqrt(d2) - Math.sqrt(d1);
    const vua = canh < 5;
    const n = nz[y * S + x];
    h[y * S + x] = vua ? 0 : Math.min(1, canh / 14) * 0.8 + n * 0.2;
    if (vua) return [70, 66, 60];
    const base = tron([150, 142, 128], [188, 180, 164], best[3]);
    const k = best[2] * (0.85 + n * 0.3) * Math.min(1, 0.75 + canh / 30);
    return [base[0] * k, base[1] * k, base[2] * k];
  });
  return {map: tex(c), normal: phapTuyen(h, S, 6)};
}

export function vanVo(S = 256) {
  const n1 = fbmTile(S, 81, 5, 4);
  const h = new Float32Array(S * S);
  const c = veMau(S, (x, y) => {
    const v = Math.sin(x * 0.35 + n1[y * S + x] * 14) * 0.5 + 0.5;
    h[y * S + x] = v;
    const m = tron([62, 42, 26], [118, 86, 56], v * 0.7 + n1[y * S + x] * 0.3);
    return m;
  });
  return {map: tex(c), normal: phapTuyen(h, S, 6)};
}

// chum la (co alpha) cho the la cay
export function vanLa(S = 256, mau = [[46, 96, 32], [92, 146, 52]], seed = 91, kim = false) {
  const c = canvas(S);
  const g = c.getContext('2d');
  const r = rng(seed);
  for (let i = 0; i < (kim ? 420 : 260); i++) {
    const cx = S / 2 + (r() - 0.5) * S * 0.85, cy = S / 2 + (r() - 0.5) * S * 0.85;
    const dx = cx - S / 2, dy = cy - S / 2;
    if (dx * dx + dy * dy > (S * 0.44) * (S * 0.44)) continue;
    const t = r();
    const m = tron(mau[0], mau[1], t);
    g.fillStyle = `rgb(${m[0] | 0},${m[1] | 0},${m[2] | 0})`;
    g.save();
    g.translate(cx, cy);
    g.rotate(r() * Math.PI * 2);
    g.beginPath();
    if (kim) {
      g.fillRect(-1, -S * 0.06, 2, S * 0.12);
    } else {
      const s = S * (0.035 + r() * 0.03);
      g.ellipse(0, 0, s, s * 0.5, 0, 0, Math.PI * 2);
      g.fill();
      g.strokeStyle = 'rgba(30,60,20,0.5)';
      g.beginPath();
      g.moveTo(-s, 0);
      g.lineTo(s, 0);
      g.stroke();
    }
    g.restore();
  }
  const t = tex(c, false);
  return t;
}

export function vanNgoi(S = 512) {
  const n = fbmTile(S, 101, 4, 8);
  const h = new Float32Array(S * S);
  const c = veMau(S, (x, y) => {
    const hang = Math.floor(y / (S / 8));
    const xx = (x + (hang % 2) * (S / 16)) % (S / 8);
    const yy = y % (S / 8);
    const cong = Math.sin(xx / (S / 8) * Math.PI);
    const v = Math.min(1, yy / (S / 8) * 1.2) * (0.55 + cong * 0.45);
    h[y * S + x] = v;
    const nn = n[y * S + x];
    const m = tron([120, 40, 28], [184, 72, 48], nn);
    const k = 0.55 + v * 0.5;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  return {map: tex(c), normal: phapTuyen(h, S, 4)};
}

export function vanTuong(S = 512) {
  const n = fbmTile(S, 111, 5, 8), n2 = fbmTile(S, 113, 3, 32);
  const c = veMau(S, (x, y) => {
    const m = tron([214, 198, 168], [240, 230, 206], n[y * S + x]);
    const k = 0.9 + n2[y * S + x] * 0.15;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  return {map: tex(c), normal: phapTuyen(fbmTile(S, 117, 4, 16), S, 2)};
}

export function vanGo(S = 512) {
  const n = fbmTile(S, 121, 4, 4);
  const h = new Float32Array(S * S);
  const c = veMau(S, (x, y) => {
    const v = Math.sin((y * 256 / S + n[y * S + x] * 30) * 0.25) * 0.5 + 0.5;
    h[y * S + x] = v;
    const ban = Math.floor(x / (S / 4));
    const vach = x % (S / 4) < S / 128 ? 0.55 : 1;
    const m = tron([92, 60, 36], [140, 98, 60], v * 0.6 + (ban % 2) * 0.2);
    return [m[0] * vach, m[1] * vach, m[2] * vach];
  });
  return {map: tex(c), normal: phapTuyen(h, S, 3)};
}

export function vanNuocPhapTuyen(S = 512) {
  const h1 = fbmTile(S, 131, 6, 8), h2 = fbmTile(S, 137, 5, 16);
  const h = new Float32Array(S * S);
  for (let i = 0; i < S * S; i++) h[i] = h1[i] * 0.6 + h2[i] * 0.4;
  return phapTuyen(h, S, 6);
}

// co (bui co) alpha
export function vanCoLa(S = 256) {
  const c = canvas(S);
  const g = c.getContext('2d');
  const r = rng(141);
  for (let i = 0; i < 70; i++) {
    const x = S * 0.08 + r() * S * 0.84;
    const h = S * (0.45 + r() * 0.5);
    const cong = (r() - 0.5) * S * 0.25;
    const t = r();
    const m = tron([52, 98, 30], [140, 186, 72], t);
    const grd = g.createLinearGradient(0, S, 0, S - h);
    grd.addColorStop(0, `rgb(${m[0] * 0.5 | 0},${m[1] * 0.5 | 0},${m[2] * 0.5 | 0})`);
    grd.addColorStop(1, `rgb(${m[0] | 0},${m[1] | 0},${m[2] | 0})`);
    g.fillStyle = grd;
    g.beginPath();
    g.moveTo(x - 3, S);
    g.quadraticCurveTo(x + cong * 0.5, S - h * 0.5, x + cong, S - h);
    g.quadraticCurveTo(x + cong * 0.5 + 1.5, S - h * 0.5, x + 3, S);
    g.fill();
  }
  return tex(c, false);
}

export function vanBong(S = 128) {
  const c = canvas(S);
  const g = c.getContext('2d');
  const grd = g.createRadialGradient(S / 2, S / 2, 0, S / 2, S / 2, S / 2);
  grd.addColorStop(0, 'rgba(0,0,0,0.55)');
  grd.addColorStop(0.6, 'rgba(0,0,0,0.25)');
  grd.addColorStop(1, 'rgba(0,0,0,0)');
  g.fillStyle = grd;
  g.fillRect(0, 0, S, S);
  return tex(c, false);
}

export function vanTham(S = 512) {
  // tam vai ban Bau Cua: 6 o con vat
  const c = canvas(S);
  const g = c.getContext('2d');
  g.fillStyle = '#9c1c1c';
  g.fillRect(0, 0, S, S);
  const ten = ['Bầu', 'Cua', 'Tôm', 'Cá', 'Gà', 'Nai'];
  const mau = ['#c9a43a', '#d2512f', '#e0703c', '#3a8fd8', '#c84b2f', '#b57a43'];
  for (let i = 0; i < 6; i++) {
    const x = (i % 3) * S / 3, y = Math.floor(i / 3) * S / 2;
    g.fillStyle = '#f3e6c4';
    g.fillRect(x + 10, y + 10, S / 3 - 20, S / 2 - 20);
    g.fillStyle = mau[i];
    g.beginPath();
    g.arc(x + S / 6, y + S / 4 - 18, S / 11, 0, Math.PI * 2);
    g.fill();
    g.fillStyle = '#5a2a10';
    g.font = `bold ${S / 12 | 0}px sans-serif`;
    g.textAlign = 'center';
    g.fillText(ten[i], x + S / 6, y + S / 2 - 30);
  }
  return tex(c, false);
}

// ---------------------------------------------------------------- v8h-88b: noi that, hoa, may
export function vanSan(S = 512) {
  // san go van dai
  const n = fbmTile(S, 151, 4, 4), n2 = fbmTile(S, 153, 3, 32);
  const h = new Float32Array(S * S);
  const r = rng(155);
  const ton = [];
  for (let i = 0; i < 8; i++) ton.push([r(), r() * 0.3]);
  const c = veMau(S, (x, y) => {
    const tam = Math.floor(y / (S / 8));
    const [lech, mau] = ton[tam];
    const xx = (x + lech * S) % S;
    const noi = xx % (S / 2) < S / 128 || y % (S / 8) < S / 128;
    const v = Math.sin((xx * 256 / S + n[y * S + x] * 40) * 0.09) * 0.5 + 0.5;
    h[y * S + x] = noi ? 0 : 0.6 + v * 0.2;
    const m = tron([122, 82, 48], [176, 126, 78], v * 0.5 + mau + n2[y * S + x] * 0.3);
    const k = noi ? 0.45 : 1;
    return [m[0] * k, m[1] * k, m[2] * k];
  });
  return {map: tex(c), normal: phapTuyen(h, S, 3)};
}

export function vanGiay(S = 512) {
  // giay dan tuong trong nha (soc nhat + hoa van)
  const n = fbmTile(S, 161, 3, 8);
  const c = veMau(S, (x, y) => {
    const q = S / 256;
    const soc = (x % (32 * q)) < 16 * q ? 1 : 0.94;
    const m = tron([214, 196, 160], [236, 222, 190], n[y * S + x]);
    return [m[0] * soc, m[1] * soc, m[2] * soc];
  });
  const g = c.getContext('2d');
  g.fillStyle = 'rgba(150,110,70,0.18)';
  const q = S / 256;
  for (let y = 8 * q, h = 0; y < S; y += 32 * q, h++) for (let x = 8 * q; x < S; x += 32 * q) { g.beginPath(); g.arc(x + (h % 2) * 16 * q, y, 3 * q, 0, 7); g.fill(); }
  return tex(c);
}

export function vanThamTrai(S = 512) {
  const c = canvas(S);
  const g = c.getContext('2d');
  g.fillStyle = '#7a1f22';
  g.fillRect(0, 0, S, S);
  g.strokeStyle = '#d9a441';
  const q = S / 256;
  g.lineWidth = 6 * q;
  g.strokeRect(14 * q, 14 * q, S - 28 * q, S - 28 * q);
  g.lineWidth = 2 * q;
  g.strokeRect(26 * q, 26 * q, S - 52 * q, S - 52 * q);
  g.fillStyle = '#2f4f7a';
  g.beginPath();
  g.moveTo(S / 2, 50 * q); g.lineTo(S - 50 * q, S / 2); g.lineTo(S / 2, S - 50 * q); g.lineTo(50 * q, S / 2); g.closePath(); g.fill();
  g.fillStyle = '#d9a441';
  g.beginPath(); g.arc(S / 2, S / 2, 22 * q, 0, 7); g.fill();
  return tex(c, false);
}

export function vanHoa(S = 128) {
  const c = canvas(S);
  const g = c.getContext('2d');
  const r = rng(171);
  for (let i = 0; i < 9; i++) {
    const x = 14 + r() * (S - 28), h = S * (0.45 + r() * 0.4);
    g.strokeStyle = '#3f7a2a';
    g.lineWidth = 2;
    g.beginPath(); g.moveTo(x, S); g.lineTo(x + (r() - 0.5) * 10, S - h); g.stroke();
    const mau = ['#f4e04d', '#ffffff', '#e8577e', '#b07be0', '#ff8c3a'][Math.floor(r() * 5)];
    g.fillStyle = mau;
    for (let k = 0; k < 5; k++) { g.beginPath(); g.arc(x + Math.cos(k * 1.256) * 5, S - h + Math.sin(k * 1.256) * 5, 4, 0, 7); g.fill(); }
    g.fillStyle = '#7a4a10';
    g.beginPath(); g.arc(x, S - h, 3, 0, 7); g.fill();
  }
  return tex(c, false);
}

export function vanMay(S = 512) {
  // may: nhieu fbm, kenh alpha
  const n = fbmTile(S, 181, 6, 3);
  const c = veMau(S, (x, y) => {
    const v = Math.max(0, (n[y * S + x] - 0.47) * 3.2);
    const a = Math.min(1, v) * 255;
    const s = 235 + Math.min(20, v * 20);
    return [s, s, s + 5, a];
  });
  const t = tex(c, true);
  return t;
}

export function vanKimLoai(S = 128) {
  const n = fbmTile(S, 191, 4, 8);
  const c = veMau(S, (x, y) => {
    const v = 0.7 + n[y * S + x] * 0.3;
    return [86 * v, 92 * v, 104 * v];
  });
  return tex(c);
}
