// v8h-88i: boss 3D ve lai theo kieu THAT (khong hoat hinh): vat lieu co van (ri set, nguy trang, da nut, long),
// nhieu chi tiet (xich xe tung mat, banh, giap, long nhen, khop chan), chuyen dong theo quang duong di.
// 5 con: Chien Giap (mech 2 chan), Nhen Chua, Golem Da, Xe Tang, UFO.
// taoBoss3D(loai) -> {g, h, mau, ten, bay, capNhat(o)}  voi o = {t, dt, pha, toc, tBan, tDau, chet, tChet}
import * as THREE from 'three';

const them = (cha, geo, mat, x = 0, y = 0, z = 0) => { const m = new THREE.Mesh(geo, mat); m.position.set(x, y, z); cha.add(m); return m; };
function bong(g) { g.traverse((o) => { if (o.isMesh && !o.userData.khongBong) { o.castShadow = true; o.receiveShadow = true; } }); }
const sang = (c, k = 2.5) => new THREE.MeshStandardMaterial({color: 0x050505, emissive: c, emissiveIntensity: k, roughness: 0.4});
const tru = (r0, r1, h, n = 12) => new THREE.CylinderGeometry(r0, r1, h, n);
const hop = (x, y, z) => new THREE.BoxGeometry(x, y, z);

// ---------------------------------------------------------------- van vat lieu (ve bang ma, lap lai duoc)
function fbm(N, seed, oct = 5, g0 = 4) {
  const a = new Float32Array(N * N);
  let r = seed >>> 0;
  const rnd = () => { r = (Math.imul(r, 1664525) + 1013904223) >>> 0; return r / 4294967296; };
  let amp = 0.5, tong = 0;
  for (let o = 0; o < oct; o++) {
    const g = g0 << o;
    const luoi = new Float32Array(g * g);
    for (let i = 0; i < g * g; i++) luoi[i] = rnd();
    for (let y = 0; y < N; y++) {
      const fy = y / N * g, y0 = Math.floor(fy), ty = fy - y0, sy = ty * ty * (3 - 2 * ty), ya = (y0 % g) * g, yb = ((y0 + 1) % g) * g;
      for (let x = 0; x < N; x++) {
        const fx = x / N * g, x0 = Math.floor(fx), tx = fx - x0, sx = tx * tx * (3 - 2 * tx), xa = x0 % g, xb = (x0 + 1) % g;
        a[y * N + x] += ((luoi[ya + xa] * (1 - sx) + luoi[ya + xb] * sx) * (1 - sy) + (luoi[yb + xa] * (1 - sx) + luoi[yb + xb] * sx) * sy) * amp;
      }
    }
    tong += amp; amp *= 0.5;
  }
  for (let i = 0; i < a.length; i++) a[i] /= tong;
  return a;
}
// fn(i, x, y) -> [r, g, b, go (0..1), nham (0..1)]
function taoVan(N, fn) {
  const c = document.createElement('canvas'), c2 = document.createElement('canvas');
  c.width = c.height = c2.width = c2.height = N;
  const x1 = c.getContext('2d'), x2 = c2.getContext('2d');
  const d1 = x1.createImageData(N, N), d2 = x2.createImageData(N, N);
  for (let y = 0, i = 0; y < N; y++) for (let x = 0; x < N; x++, i++) {
    const v = fn(i, x, y), k = i * 4;
    d1.data[k] = v[0]; d1.data[k + 1] = v[1]; d1.data[k + 2] = v[2]; d1.data[k + 3] = 255;
    d2.data[k] = v[3] * 255; d2.data[k + 1] = v[4] * 255; d2.data[k + 2] = 0; d2.data[k + 3] = 255;
  }
  x1.putImageData(d1, 0, 0); x2.putImageData(d2, 0, 0);
  const map = new THREE.CanvasTexture(c), phu = new THREE.CanvasTexture(c2);
  map.colorSpace = THREE.SRGBColorSpace;
  for (const t of [map, phu]) { t.wrapS = t.wrapT = THREE.RepeatWrapping; t.anisotropy = 4; }
  return {map, phu};
}
const KHO = {};
function van(ten) {
  if (KHO[ten]) return KHO[ten];
  const N = 256;
  const to = fbm(N, 11, 3, 2), min = fbm(N, 23, 5, 8), ri = fbm(N, 37, 4, 4), nut = fbm(N, 51, 4, 4);
  const duong = (x, y, b) => (x % b < 2 || y % b < 2);
  const dinh = (x, y, b) => { const u = x % b, v = y % b; return (u > 5 && u < 9 && (v > 5 && v < 9 || v > b - 9 && v < b - 5)) || (u > b - 9 && u < b - 5 && (v > 5 && v < 9 || v > b - 9 && v < b - 5)); };
  let fn;
  if (ten === 'camo') fn = (i, x, y) => {
    const n = to[i], m = 0.8 + min[i] * 0.4;
    let c = n < 0.44 ? [46, 56, 36] : n < 0.57 ? [84, 92, 56] : [98, 84, 58];
    let go = 0.5 + (min[i] - 0.5) * 0.5, nh = 0.62 + min[i] * 0.25;
    const r = ri[i];
    if (r > 0.66) { const f = Math.min(1, (r - 0.66) * 6); c = [c[0] + (112 - c[0]) * f, c[1] + (66 - c[1]) * f, c[2] + (38 - c[2]) * f]; nh = 0.9; }   // ri set
    if (min[i] > 0.78) { c = [150, 150, 140]; nh = 0.35; }   // tray son lo thep
    if (duong(x, y, 64)) { c = [c[0] * 0.45, c[1] * 0.45, c[2] * 0.45]; go = 0.1; }
    if (dinh(x, y, 64)) { c = [c[0] * 1.2, c[1] * 1.2, c[2] * 1.2]; go = 0.95; }
    return [c[0] * m, c[1] * m, c[2] * m, go, nh];
  };
  else if (ten === 'thep') fn = (i, x, y) => {
    const m = 0.75 + min[i] * 0.5, r = ri[i];
    let c = [52, 54, 58], nh = 0.38 + min[i] * 0.25;
    if (r > 0.6) { const f = Math.min(1, (r - 0.6) * 5); c = [52 + 50 * f, 54 + 4 * f, 58 - 30 * f]; nh = 0.85; }
    return [c[0] * m, c[1] * m, c[2] * m, 0.5 + (min[i] - 0.5) * 0.6, nh];
  };
  else if (ten === 'giap') fn = (i, x, y) => {   // giap mech: xam xanh, vien mon, duong ghep
    const m = 0.8 + min[i] * 0.4, r = ri[i];
    let c = [78, 86, 96], go = 0.5 + (min[i] - 0.5) * 0.3, nh = 0.42 + min[i] * 0.2;
    if (to[i] > 0.6) c = [64, 70, 78];
    if (r > 0.68) { const f = Math.min(1, (r - 0.68) * 6); c = [c[0] + (120 - c[0]) * f, c[1] + (74 - c[1]) * f, c[2] + (44 - c[2]) * f]; nh = 0.85; }
    if (min[i] > 0.8) { c = [170, 172, 176]; nh = 0.25; }
    if (duong(x, y, 64)) { c = [c[0] * 0.4, c[1] * 0.4, c[2] * 0.4]; go = 0.1; }
    if (dinh(x, y, 64)) go = 0.95;
    return [c[0] * m, c[1] * m, c[2] * m, go, nh];
  };
  else if (ten === 'da') fn = (i, x, y) => {
    const n = min[i], m = 0.55 + n * 0.8;
    let c = [118, 110, 100], go = n;
    if (Math.abs(nut[i] - 0.5) < 0.018) { c = [30, 26, 24]; go = 0; }   // vet nut
    if (to[i] > 0.6 && ri[i] > 0.5) c = [70, 96, 52];   // reu
    else if (ri[i] > 0.64) c = [140, 126, 104];
    return [c[0] * m, c[1] * m, c[2] * m, go, 0.95];
  };
  else if (ten === 'long') fn = (i, x, y) => {   // vo nhen: nau den, long to soi
    const soi = min[(y * N + ((x * 7) % N)) % (N * N)], n = min[i];
    const m = 0.5 + soi * 0.9;
    let c = [34, 24, 18];
    if (to[i] > 0.58) c = [70, 42, 22];
    return [c[0] * m, c[1] * m, c[2] * m, 0.3 + soi * 0.7, 0.55 + n * 0.35];
  };
  else fn = (i, x, y) => {   // vo tau: hop kim sang, tam ghep
    const m = 0.85 + min[i] * 0.3;
    let c = [150, 156, 164], go = 0.5 + (min[i] - 0.5) * 0.15, nh = 0.22 + min[i] * 0.2;
    if (((x >> 6) + (y >> 6) * 3) % 4 === 0) c = [124, 130, 140];
    if (ri[i] > 0.7) { c = [c[0] * 0.7, c[1] * 0.68, c[2] * 0.66]; nh = 0.6; }
    if (duong(x, y, 64)) { c = [50, 54, 60]; go = 0.1; }
    if (dinh(x, y, 64)) go = 0.9;
    return [c[0] * m, c[1] * m, c[2] * m, go, nh];
  };
  return (KHO[ten] = taoVan(N, fn));
}
// vat lieu co van: lap = so lan lap van tren 1 mat
function VL(ten, o = {}) {
  const v = van(ten);
  const lap = o.lap || 1;
  delete o.lap;
  let map = v.map, phu = v.phu;
  if (lap !== 1) { map = map.clone(); phu = phu.clone(); map.repeat.set(lap, lap); phu.repeat.set(lap, lap); map.needsUpdate = phu.needsUpdate = true; }
  return new THREE.MeshStandardMaterial({map, bumpMap: phu, bumpScale: 1.6, roughnessMap: phu, roughness: 1, metalness: 0.5, ...o});
}
// khoi da / khoi tho: cau chia nho, day dinh theo nhieu
function khoiTho(r, seed, lech = 0.22, chi = 2) {
  const g = new THREE.IcosahedronGeometry(r, chi);
  const p = g.attributes.position, v = new THREE.Vector3();
  const h = (x, y, z) => { const s = Math.sin(x * 12.9898 + y * 78.233 + z * 37.719 + seed) * 43758.5453; return s - Math.floor(s); };
  for (let i = 0; i < p.count; i++) {
    v.fromBufferAttribute(p, i);
    const k = 1 + (h(Math.round(v.x / r * 3), Math.round(v.y / r * 3), Math.round(v.z / r * 3)) - 0.5) * 2 * lech;
    p.setXYZ(i, v.x * k, v.y * k, v.z * k);
  }
  g.computeVertexNormals();
  return g;
}
// doan ong noi 2 diem (trong he toa do cha)
function doan(cha, a, b, r0, r1, mat, n = 8) {
  const d = new THREE.Vector3().subVectors(b, a), l = d.length();
  const m = them(cha, tru(r1, r0, l, n), mat, (a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2);
  m.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), d.normalize());
  return m;
}
const V3 = (x, y, z) => new THREE.Vector3(x, y, z);

// ---------------------------------------------------------------- Nhen Chua (nhen long khong lo)
function nhen() {
  const g = new THREE.Group();
  const da = VL('long', {metalness: 0.05, lap: 2}), bongM = new THREE.MeshStandardMaterial({color: 0x0c0806, roughness: 0.18, metalness: 0.3});
  const cam = new THREE.MeshStandardMaterial({color: 0x6e3412, roughness: 0.85}), mat = new THREE.MeshStandardMaterial({color: 0x050505, roughness: 0.05, metalness: 0.9, emissive: 0x7a0a00, emissiveIntensity: 0.9});
  const than = new THREE.Group();
  g.add(than);
  const bung = them(than, khoiTho(1.0, 3, 0.05, 3), da, 0, 0.15, -1.25);
  bung.scale.set(1, 0.88, 1.3);
  // hoa van dong ho cat do tren lung
  const dh = them(than, new THREE.SphereGeometry(0.4, 12, 8), new THREE.MeshStandardMaterial({color: 0x9a1408, roughness: 0.5}), 0, 0.82, -1.25);
  dh.scale.set(0.5, 0.35, 1.4);
  // long tua tua tren bung
  const long = new THREE.InstancedMesh(new THREE.ConeGeometry(0.018, 0.3, 4), new THREE.MeshStandardMaterial({color: 0x3a2414, roughness: 0.9}), 260);
  const mt = new THREE.Object3D();
  let r = 7;
  const rnd = () => { r = (Math.imul(r, 1664525) + 1013904223) >>> 0; return r / 4294967296; };
  for (let i = 0; i < 260; i++) {
    const u = rnd() * Math.PI * 2, w = Math.acos(1 - rnd() * 1.6);
    const nx = Math.sin(w) * Math.cos(u), ny = Math.cos(w), nz = Math.sin(w) * Math.sin(u);
    mt.position.set(nx * 1.02, 0.15 + ny * 0.9, -1.25 + nz * 1.32);
    mt.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), new THREE.Vector3(nx, ny + 0.15, nz - 0.35).normalize());
    mt.scale.setScalar(0.7 + rnd() * 0.9);
    mt.updateMatrix();
    long.setMatrixAt(i, mt.matrix);
  }
  long.userData.khongBong = true;
  than.add(long);
  for (const s of [-1, 1]) { const t = them(than, new THREE.ConeGeometry(0.07, 0.3, 6), bongM, 0.1 * s, -0.1, -2.5); t.rotation.x = -1.9; }
  const nguc = them(than, khoiTho(0.66, 9, 0.04, 3), da, 0, 0, 0.3);
  nguc.scale.set(1.1, 0.6, 1.25);
  them(than, new THREE.SphereGeometry(0.3, 12, 8), bongM, 0, 0.26, 0.2).scale.set(1, 0.4, 1.3);
  for (const [x, y, rr] of [[-0.1, 0.24, 0.065], [0.1, 0.24, 0.065], [-0.24, 0.2, 0.045], [0.24, 0.2, 0.045], [-0.17, 0.3, 0.035], [0.17, 0.3, 0.035], [-0.06, 0.13, 0.03], [0.06, 0.13, 0.03]]) them(than, new THREE.SphereGeometry(rr, 10, 8), mat, x, y, 1.03 - Math.abs(x) * 0.5);
  // kim + nanh
  const nanh = [];
  for (const s of [-1, 1]) {
    const k = new THREE.Group();
    k.position.set(0.15 * s, -0.02, 0.98);
    than.add(k);
    them(k, new THREE.SphereGeometry(0.13, 10, 8), da, 0, -0.08, 0.06).scale.set(1, 1.5, 1);
    const f = them(k, new THREE.ConeGeometry(0.05, 0.36, 8), bongM, 0, -0.38, 0.1);
    f.rotation.x = Math.PI - 0.25;
    nanh.push(k);
    // chan xuc giac
    const xg = new THREE.Group();
    xg.position.set(0.3 * s, -0.02, 0.85);
    than.add(xg);
    doan(xg, V3(0, 0, 0), V3(0.12 * s, 0.12, 0.4), 0.07, 0.06, da);
    doan(xg, V3(0.12 * s, 0.12, 0.4), V3(0.1 * s, -0.3, 0.65), 0.06, 0.035, da);
    them(xg, new THREE.SphereGeometry(0.075, 8, 6), cam, 0.12 * s, 0.12, 0.4);
  }
  // 8 chan 3 dot: dui (len, ra ngoai) - ong (xuong) - ban (cham dat), khop co vong long mau cam
  const chan = [];
  for (let i = 0; i < 8; i++) {
    const s = i < 4 ? -1 : 1, k = i % 4;
    const hong = new THREE.Group();
    hong.position.set(0.5 * s, 0, 0.75 - k * 0.32);
    const gocGoc = (k - 1.5) * -0.48;
    than.add(hong);
    const dui = new THREE.Group();
    hong.add(dui);
    const p1 = V3(1.05 * s, 0.75, 0), p2 = V3(1.75 * s, -0.2, 0), p3 = V3(2.08 * s, -1.13, 0);
    doan(dui, V3(0, 0, 0), p1, 0.105, 0.085, da);
    doan(dui, p1, p2, 0.08, 0.06, da);
    doan(dui, p2, p3, 0.055, 0.018, da);
    them(dui, new THREE.SphereGeometry(0.105, 8, 6), cam, p1.x, p1.y, 0);
    them(dui, new THREE.SphereGeometry(0.09, 8, 6), cam, p2.x, p2.y, 0);
    them(dui, new THREE.SphereGeometry(0.12, 8, 6), bongM, 0, 0, 0);
    chan.push({hong, dui, s, k, gocGoc, lech: ((k % 2) ^ (s > 0 ? 1 : 0)) ? 0.5 : 0});
  }
  bong(g);
  than.position.y = 1.15;
  return {g, h: 2.4, mau: 0xb4e04a, ten: 'Nhện Chúa', capNhat(o) {
    const di = Math.min(1, o.toc / 2.5);
    for (const c of chan) {
      const f = ((o.pha * 1.1 + c.lech) % 1 + 1) % 1;
      const dua = f < 0.5 ? 0.5 - f * 2 : (f - 0.5) * 2 - 0.5;
      const nhac = f < 0.5 ? 0 : Math.sin((f - 0.5) * 2 * Math.PI);
      c.hong.rotation.y = c.gocGoc + dua * 0.5 * di * -c.s;
      c.dui.rotation.z = c.s * (nhac * 0.3 * di + Math.sin(o.t * 1.7 + c.k * 1.3) * 0.012);
    }
    than.position.y = 1.15 + Math.sin(o.pha * 1.1 * Math.PI * 4) * 0.03 * di + Math.sin(o.t * 1.6) * 0.025;
    than.rotation.z = Math.sin(o.pha * 1.1 * Math.PI * 2) * 0.025 * di;
    const tb = o.t - o.tBan;
    than.rotation.x = tb >= 0 && tb < 0.45 ? -Math.sin(tb / 0.45 * Math.PI) * 0.3 : 0;   // chom len phun doc
    bung.scale.y = 0.88 + Math.sin(o.t * 2.4) * 0.02;
    for (const n of nanh) n.rotation.x = Math.sin(o.t * 3.1) * 0.08 + (tb >= 0 && tb < 0.45 ? -0.5 : 0);
    const trung = o.t - o.tDau < 0.12;
    da.emissive.setHex(trung ? 0x661410 : 0x000000);
    mat.emissiveIntensity = trung ? 5 : 0.9;
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.8); than.position.y = 1.15 - f * 0.8; than.rotation.z = f * 0.35; for (const c of chan) c.dui.rotation.z = c.s * -0.5 * f; }
  }};
}

// ---------------------------------------------------------------- Golem Da (da tang, loi dung nham)
function golem() {
  const g = new THREE.Group();
  const da = VL('da', {metalness: 0, flatShading: true, lap: 2}), toi = VL('da', {metalness: 0, flatShading: true, color: 0x8a8580, lap: 2});
  const loi = new THREE.MeshStandardMaterial({color: 0x200800, emissive: 0xff5a10, emissiveIntensity: 2.6, roughness: 0.6});
  let sd = 1;
  const khoi = (cha, r, x, y, z, m = da, sx = 1, sy = 1, sz = 1) => { const k = them(cha, khoiTho(r, sd++ * 7.3, 0.2, 2), m, x, y, z); k.scale.set(sx, sy, sz); k.rotation.set(sd * 1.7, sd * 0.9, sd * 2.3); return k; };
  const than = new THREE.Group();
  g.add(than);
  // loi nong ben trong, anh sang lot qua khe da
  const tim = them(than, new THREE.SphereGeometry(0.78, 16, 12), loi, 0, 2.15, 0.05);
  tim.scale.set(1.1, 1.15, 0.8);
  tim.userData.khongBong = true;
  khoi(than, 0.62, -0.5, 2.5, 0.15, da, 1.1, 1, 0.9);
  khoi(than, 0.62, 0.5, 2.5, 0.15, da, 1.1, 1, 0.9);
  khoi(than, 0.5, -0.42, 1.8, 0.2, toi, 1, 1, 0.8);
  khoi(than, 0.5, 0.42, 1.8, 0.2, toi, 1, 1, 0.8);
  khoi(than, 0.85, 0, 2.2, -0.35, toi, 1.3, 1.2, 0.7);
  khoi(than, 0.62, 0, 1.3, 0, da, 1.15, 0.75, 0.9);
  khoi(than, 0.56, -0.95, 2.9, 0, da, 1.1, 0.85, 1.05);
  khoi(than, 0.56, 0.95, 2.9, 0, da, 1.1, 0.85, 1.05);
  khoi(than, 0.3, -1.15, 3.3, -0.1, toi, 1, 1.3, 1);
  khoi(than, 0.25, 0.9, 3.35, -0.2, toi, 1, 1.5, 1);
  const dau = new THREE.Group();
  dau.position.set(0, 3.15, 0.2);
  than.add(dau);
  khoi(dau, 0.42, 0, 0.2, 0, toi, 1, 0.95, 0.95);
  khoi(dau, 0.22, 0, -0.08, 0.2, da, 1.5, 0.6, 1);
  const hoc = them(dau, hop(0.5, 0.09, 0.1), loi, 0, 0.24, 0.36);
  hoc.userData.khongBong = true;
  const tay = [], chan = [];
  for (const s of [-1, 1]) {
    const vai = new THREE.Group();
    vai.position.set(1.3 * s, 2.8, 0);
    than.add(vai);
    khoi(vai, 0.42, 0.05 * s, -0.5, 0, da, 0.85, 1.4, 0.85);
    const kh = them(vai, new THREE.SphereGeometry(0.2, 8, 6), loi, 0.08 * s, -1.02, 0);
    kh.userData.khongBong = true;
    khoi(vai, 0.48, 0.1 * s, -1.5, 0.05, toi, 0.95, 1.3, 0.95);
    khoi(vai, 0.5, 0.12 * s, -2.2, 0.1, da, 1.1, 0.9, 1.1);
    tay.push(vai);
    const hong = new THREE.Group();
    hong.position.set(0.5 * s, 1.1, 0);
    g.add(hong);
    khoi(hong, 0.42, 0, -0.3, 0, da, 0.95, 1.15, 0.95);
    khoi(hong, 0.46, 0, -0.85, 0.1, toi, 1.05, 0.6, 1.4);
    chan.push(hong);
  }
  bong(g);
  let buocCu = 0;
  return {g, h: 3.9, mau: 0xff8a2a, ten: 'Golem Đá', capNhat(o) {
    const di = Math.min(1, o.toc / 2.5), a = o.pha * 0.9 * Math.PI * 2;
    chan[0].rotation.x = Math.sin(a) * 0.5 * di;
    chan[1].rotation.x = -Math.sin(a) * 0.5 * di;
    tay[0].rotation.x = -Math.sin(a) * 0.4 * di;
    tay[1].rotation.x = Math.sin(a) * 0.4 * di;
    tay[0].rotation.z = -0.1; tay[1].rotation.z = 0.1;
    than.position.y = Math.abs(Math.cos(a)) * 0.1 * di + Math.sin(o.t * 1.3) * 0.02;
    than.rotation.z = Math.sin(a) * 0.045 * di;
    than.rotation.y = Math.sin(a) * 0.09 * di;
    const tb = o.t - o.tBan;
    if (tb >= 0 && tb < 0.55) { const f = Math.sin(tb / 0.55 * Math.PI); tay[0].rotation.x = -f * 2.2; tay[1].rotation.x = -f * 2.2; than.rotation.x = f * 0.12; } else than.rotation.x = 0;
    const trung = o.t - o.tDau < 0.12;
    loi.emissiveIntensity = 2.2 + Math.sin(o.t * 2.2) * 0.7 + (tb >= 0 && tb < 0.55 ? 3 : 0) + (trung ? 4 : 0);
    da.emissive.setHex(trung ? 0x66200a : 0x000000);
    dau.rotation.y = Math.sin(o.t * 0.7) * 0.18;
    const b = Math.floor(o.pha * 1.8);
    const dap = b !== buocCu && di > 0.3;
    buocCu = b;
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.9); than.rotation.x = f * 1.35; than.position.y = -f * 0.9; tay[0].rotation.x = tay[1].rotation.x = f * 0.8; loi.emissiveIntensity = 2.2 * (1 - f); }
    return dap;
  }};
}

// ---------------------------------------------------------------- Xe Tang (xich tung mat, banh, giap phan ung no)
function tang() {
  const g = new THREE.Group();
  const son = VL('camo', {metalness: 0.45}), son2 = VL('camo', {metalness: 0.45, lap: 0.5}), thep = VL('thep', {metalness: 0.85}), caoSu = new THREE.MeshStandardMaterial({color: 0x121212, roughness: 0.95});
  const den = sang(0xfff0c0, 2.2), khoiM = new THREE.MeshStandardMaterial({color: 0x0a0a0a, roughness: 1});
  const than = new THREE.Group();
  g.add(than);
  // than xe: mat cat doc (z, y) keo ngang
  const sh = new THREE.Shape();
  [[-1.8, 0.5], [-1.9, 0.98], [-1.65, 1.15], [0.95, 1.15], [1.9, 0.86], [1.78, 0.5], [1.45, 0.36], [-1.5, 0.36]].forEach((p, i) => (i ? sh.lineTo(p[0], p[1]) : sh.moveTo(p[0], p[1])));
  const gt = new THREE.ExtrudeGeometry(sh, {depth: 1.6, bevelEnabled: false});
  gt.rotateY(-Math.PI / 2); gt.translate(0.8, 0, 0);
  them(than, gt, son);
  for (const s of [-1, 1]) {
    them(than, hop(0.62, 0.05, 3.85), son2, 1.1 * s, 1.0, 0);                      // chan bun
    for (let i = 0; i < 5; i++) them(than, hop(0.04, 0.34, 0.66), son2, 1.4 * s, 0.82, -1.4 + i * 0.7);   // vay giap ben
    them(than, hop(0.36, 0.2, 0.8), son2, 1.12 * s, 1.13, -1.0);                   // hom do
    them(than, hop(0.3, 0.16, 0.5), thep, 1.14 * s, 1.11, 0.2);
    const dn = them(than, tru(0.07, 0.07, 0.06, 10), den, 0.62 * s, 0.9, 1.84);    // den pha
    dn.rotation.x = Math.PI / 2 - 0.3; dn.userData.khongBong = true;
    const ox = them(than, tru(0.07, 0.07, 0.5, 8), thep, 0.5 * s, 0.9, -1.98);     // ong xa
    ox.rotation.x = Math.PI / 2 - 0.5;
  }
  // giap phan ung no tren mui
  for (let i = 0; i < 6; i++) for (let j = 0; j < 2; j++) { const e = them(than, hop(0.24, 0.07, 0.3), son2, -0.67 + i * 0.268, 1.07 - j * 0.105, 1.22 + j * 0.34); e.rotation.x = 0.31; }
  // thung dau phu sau xe + xa keo
  for (const s of [-1, 1]) { const td = them(than, tru(0.2, 0.2, 0.75, 12), son2, 0.42 * s, 1.28, -1.72); td.rotation.z = Math.PI / 2; }
  them(than, tru(0.05, 0.05, 2.4, 6), new THREE.MeshStandardMaterial({color: 0x4a3a22, roughness: 0.9}), 0, 1.06, -1.98).rotation.z = Math.PI / 2;
  // banh: 6 banh chiu luc + banh chu dong / dan huong
  const banh = [];
  const taoBanh = (x, y, z, r, s) => {
    const b = new THREE.Group();
    b.position.set(x, y, z);
    than.add(b);
    them(b, tru(r, r, 0.4, 16), caoSu).rotation.z = Math.PI / 2;
    them(b, tru(r * 0.76, r * 0.76, 0.43, 14), son2).rotation.z = Math.PI / 2;
    them(b, tru(r * 0.28, r * 0.28, 0.47, 8), thep).rotation.z = Math.PI / 2;
    for (let i = 0; i < 6; i++) { const a = i / 6 * Math.PI * 2; them(b, tru(0.022, 0.022, 0.46, 5), thep, 0, Math.cos(a) * r * 0.52, Math.sin(a) * r * 0.52).rotation.z = Math.PI / 2; }
    banh.push({b, r});
  };
  for (const s of [-1, 1]) {
    for (let i = 0; i < 6; i++) taoBanh(1.1 * s, 0.34, -1.3 + i * 0.52, 0.27, s);
    taoBanh(1.1 * s, 0.6, 1.72, 0.24, s);
    taoBanh(1.1 * s, 0.6, -1.72, 0.24, s);
  }
  // xich: tung mat xich chay theo duong vong (tren -> truoc -> duoi -> sau)
  const duongX = [];
  const R = 0.3;
  duongX.push([-1.72, 0.6 + R]);
  duongX.push([1.72, 0.6 + R]);
  for (let i = 1; i <= 6; i++) { const a = Math.PI / 2 - i / 6 * (Math.PI * 0.72); duongX.push([1.72 + Math.cos(a) * R, 0.6 + Math.sin(a) * R]); }
  duongX.push([1.3, 0.045]);
  duongX.push([-1.3, 0.045]);
  for (let i = 0; i < 6; i++) { const a = -Math.PI * 0.78 - i / 6 * (Math.PI * 0.72); duongX.push([-1.72 + Math.cos(a) * R, 0.6 + Math.sin(a) * R]); }
  const dai = [0];
  for (let i = 0; i < duongX.length; i++) { const a = duongX[i], b = duongX[(i + 1) % duongX.length]; dai.push(dai[i] + Math.hypot(b[0] - a[0], b[1] - a[1])); }
  const L = dai[duongX.length], SO = 46;
  const mx = new THREE.BoxGeometry(0.5, 0.045, L / SO * 0.86);
  const xich = new THREE.InstancedMesh(mx, thep, SO * 2);
  xich.castShadow = true;
  than.add(xich);
  const obj = new THREE.Object3D();
  const datXich = (dq) => {
    for (let k = 0; k < 2; k++) for (let i = 0; i < SO; i++) {
      let s = ((i / SO * L + dq) % L + L) % L, j = 0;
      while (j < duongX.length - 1 && dai[j + 1] < s) j++;
      const a = duongX[j], b = duongX[(j + 1) % duongX.length], f = (s - dai[j]) / Math.max(1e-6, dai[j + 1] - dai[j]);
      obj.position.set(k ? 1.1 : -1.1, a[1] + (b[1] - a[1]) * f, a[0] + (b[0] - a[0]) * f);
      obj.rotation.set(-Math.atan2(b[1] - a[1], b[0] - a[0]), 0, 0);
      obj.updateMatrix();
      xich.setMatrixAt(k * SO + i, obj.matrix);
    }
    xich.instanceMatrix.needsUpdate = true;
  };
  // thap phao
  const thap = new THREE.Group();
  thap.position.set(0, 1.15, 0.1);
  than.add(thap);
  const vo = them(thap, tru(0.8, 1.02, 0.5, 10), son, 0, 0.25, 0);
  vo.scale.z = 1.25;
  them(thap, hop(1.25, 0.38, 0.7), son2, 0, 0.26, -1.15);                // duoi thap (kho dan)
  them(thap, hop(1.3, 0.3, 0.06), thep, 0, 0.26, -1.53);                 // gio luoi
  them(thap, hop(0.8, 0.44, 0.36), son2, 0, 0.26, 1.05);                 // khien phao
  for (const s of [-1, 1]) for (let i = 0; i < 3; i++) { const e = them(thap, hop(0.07, 0.26, 0.3), son2, (0.72 + 0.06 * i) * s, 0.27, 0.72 - i * 0.36); e.rotation.y = -s * 0.35; }
  const nc = them(thap, tru(0.27, 0.3, 0.16, 12), son2, 0.32, 0.58, -0.25);   // thap chi huy
  const nap = them(thap, tru(0.24, 0.24, 0.035, 12), son2, 0.32, 0.8, -0.5);
  nap.rotation.x = -1.15;
  them(thap, tru(0.2, 0.2, 0.05, 12), son2, -0.35, 0.52, -0.2);
  // sung may phong khong
  const mg = new THREE.Group();
  mg.position.set(0.32, 0.76, -0.02);
  thap.add(mg);
  them(mg, hop(0.07, 0.09, 0.4), thep, 0, 0.05, 0);
  them(mg, tru(0.016, 0.016, 0.65, 6), thep, 0, 0.06, 0.5).rotation.x = Math.PI / 2;
  them(mg, hop(0.13, 0.13, 0.16), son2, -0.12, 0.03, 0.02);
  them(mg, tru(0.02, 0.02, 0.16, 5), thep, 0, -0.06, 0);
  // ong phong khoi
  for (const s of [-1, 1]) for (let i = 0; i < 3; i++) { const p = them(thap, tru(0.045, 0.045, 0.2, 8), thep, 0.86 * s, 0.36 + (i % 2) * 0.1, 0.45 - i * 0.14); p.rotation.set(0.9, 0, -s * 0.6); }
  them(thap, tru(0.07, 0.09, 0.12, 8), thep, -0.3, 0.56, 0.45);          // kinh ngam
  const ang = them(thap, tru(0.008, 0.014, 1.6, 5), khoiM, -0.55, 1.3, -0.95);
  const ang2 = them(thap, tru(0.008, 0.014, 1.1, 5), khoiM, 0.55, 1.05, -1.05);
  const nong = new THREE.Group();
  nong.position.set(0, 0.28, 1.1);
  thap.add(nong);
  them(nong, tru(0.075, 0.1, 2.6, 14), thep, 0, 0, 1.3).rotation.x = Math.PI / 2;
  them(nong, tru(0.13, 0.13, 0.5, 14), thep, 0, 0, 1.55).rotation.x = Math.PI / 2;      // ong hut khoi
  them(nong, tru(0.11, 0.11, 0.3, 14), thep, 0, 0, 2.62).rotation.x = Math.PI / 2;      // loa giam giat
  them(nong, tru(0.062, 0.062, 0.02, 12), khoiM, 0, 0, 2.775).rotation.x = Math.PI / 2;
  them(nong, tru(0.16, 0.16, 0.3, 12), new THREE.MeshStandardMaterial({color: 0x2a2a22, roughness: 1}), 0, 0, 0.12).rotation.x = Math.PI / 2;   // bao vai
  bong(g);
  datXich(0);
  let dqCu = -1;
  return {g, h: 2.5, mau: 0xffb13a, ten: 'Xe Tăng', capNhat(o) {
    const dq = o.pha * 2;
    if (Math.abs(dq - dqCu) > 0.004) { dqCu = dq; datXich(dq); for (const w of banh) w.b.rotation.x = dq / w.r; }
    const di = Math.min(1, o.toc / 2.5);
    than.position.y = Math.sin(o.t * 24) * 0.006 * (0.4 + di) + Math.sin(o.pha * 7) * 0.015 * di;
    than.rotation.x = Math.sin(o.pha * 3.5) * 0.012 * di;
    const tb = o.t - o.tBan;
    const giat = tb >= 0 && tb < 0.45 ? Math.sin(Math.min(1, tb / 0.06) * Math.PI / 2) * (1 - tb / 0.45) : 0;
    nong.position.z = 1.1 - giat * 0.5;
    than.rotation.x -= giat * 0.045;
    thap.rotation.y = tb >= 0 && tb < 2.5 ? 0 : Math.sin(o.t * 0.45) * 0.35 * Math.min(1, (tb - 2.5) / 1.5);   // ranh: quet thap phao cham
    mg.rotation.y = Math.sin(o.t * 0.8 + 1) * 0.5;
    ang.rotation.z = Math.sin(o.t * 5) * 0.04 * (0.3 + di); ang2.rotation.x = Math.sin(o.t * 4.3) * 0.04 * (0.3 + di);
    const trung = o.t - o.tDau < 0.12;
    son.emissive.setHex(trung ? 0x66200a : 0x000000);
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.7); thap.position.y = 1.15 + Math.sin(f * Math.PI) * 0.9; thap.rotation.z = f * 0.6; thap.rotation.x = f * 0.35; son.color.setHex(0x3a3a36); son2.color.setHex(0x3a3a36); den.emissiveIntensity = 0; }
    else { thap.position.y = 1.15; thap.rotation.z = 0; thap.rotation.x = 0; son.color.setHex(0xffffff); son2.color.setHex(0xffffff); den.emissiveIntensity = 2.2; }
  }};
}

// ---------------------------------------------------------------- UFO (dia bay hop kim, vom kinh toi, vanh dong co)
function ufo() {
  const g = new THREE.Group();
  const vo = VL('tau', {metalness: 0.92, lap: 3}), toi = VL('thep', {metalness: 0.9, lap: 2});
  const kinh = new THREE.MeshPhysicalMaterial({color: 0x0a1118, roughness: 0.04, metalness: 0.95, clearcoat: 1, clearcoatRoughness: 0.05});
  const vanhS = new THREE.MeshStandardMaterial({color: 0x001018, emissive: 0x2ad0ff, emissiveIntensity: 2.4, roughness: 0.4});
  const loi = new THREE.MeshStandardMaterial({color: 0x001008, emissive: 0x6affc0, emissiveIntensity: 2.6, roughness: 0.4});
  const than = new THREE.Group();
  than.position.y = 2.8;
  g.add(than);
  const pf = [[0, -0.5], [0.55, -0.5], [0.8, -0.36], [1.5, -0.14], [1.98, -0.03], [2.0, 0.03], [1.5, 0.14], [0.95, 0.3], [0.8, 0.36], [0, 0.4]].map((p) => new THREE.Vector2(p[0], p[1]));
  them(than, new THREE.LatheGeometry(pf, 48), vo);
  them(than, new THREE.TorusGeometry(1.99, 0.035, 6, 64), vanhS).rotation.x = Math.PI / 2;
  them(than, new THREE.SphereGeometry(0.8, 28, 14, 0, Math.PI * 2, 0, Math.PI / 2), kinh, 0, 0.33, 0).scale.y = 0.75;
  them(than, new THREE.TorusGeometry(0.82, 0.05, 8, 40), toi, 0, 0.34, 0).rotation.x = Math.PI / 2;
  const dc = them(than, tru(0.52, 0.4, 0.12, 24), loi, 0, -0.54, 0);
  dc.userData.khongBong = true;
  them(than, new THREE.TorusGeometry(0.56, 0.06, 8, 32), toi, 0, -0.5, 0).rotation.x = Math.PI / 2;
  // vanh dong co quay: cac khoi may + den
  const quay = new THREE.Group();
  than.add(quay);
  const den = [];
  for (let i = 0; i < 12; i++) {
    const a = i / 12 * Math.PI * 2;
    const k = them(quay, hop(0.3, 0.1, 0.2), toi, Math.cos(a) * 1.3, -0.2, Math.sin(a) * 1.3);
    k.rotation.y = -a;
    const d = them(quay, new THREE.SphereGeometry(0.055, 8, 6), new THREE.MeshStandardMaterial({color: 0x050505, emissive: 0xffe9b0, emissiveIntensity: 2}), Math.cos(a) * 1.62, -0.13, Math.sin(a) * 1.62);
    d.userData.khongBong = true;
    den.push(d);
  }
  for (let i = 0; i < 3; i++) { const a = i / 3 * Math.PI * 2 + 0.5; const p = them(than, tru(0.12, 0.08, 0.3, 10), toi, Math.cos(a) * 1.0, -0.42, Math.sin(a) * 1.0); }
  // 2 nong phao duoi bung
  for (const s of [-1, 1]) { const p = them(than, tru(0.035, 0.045, 0.7, 8), toi, 0.3 * s, -0.5, 0.75); p.rotation.x = Math.PI / 2 - 0.15; }
  const tia = them(than, new THREE.ConeGeometry(1.1, 2.7, 24, 1, true), new THREE.MeshBasicMaterial({color: 0x7dffd0, transparent: true, opacity: 0.08, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide}), 0, -1.9, 0);
  tia.userData.khongBong = true;
  bong(g);
  return {g, h: 3.6, mau: 0x66ffc0, ten: 'UFO', bay: 2.8, capNhat(o) {
    const di = Math.min(1, o.toc / 2.5);
    than.position.y = 2.8 + Math.sin(o.t * 1.5) * 0.15;
    than.rotation.x = 0.14 * di + Math.sin(o.t * 1.1) * 0.03;
    than.rotation.z = Math.sin(o.t * 0.9) * 0.04;
    quay.rotation.y = o.t * 1.2;
    const tb = o.t - o.tBan;
    const nap = tb >= 0 && tb < 0.3;
    for (let i = 0; i < den.length; i++) den[i].material.emissiveIntensity = ((Math.floor(o.t * 8) + i) % 4 === 0) ? 4 : 0.8;
    loi.emissiveIntensity = 2.2 + Math.sin(o.t * 5) * 0.5 + (nap ? 4 : 0);
    tia.material.opacity = 0.07 + Math.sin(o.t * 3) * 0.02 + (nap ? 0.3 : 0);
    const trung = o.t - o.tDau < 0.12;
    vo.emissive.setHex(trung ? 0x66200a : 0x000000);
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.9); than.position.y = 2.8 - f * f * 2.4; than.rotation.z = f * 1.0; than.rotation.x = f * 0.5; tia.material.opacity = 0; vanhS.emissiveIntensity = 2.4 * (1 - f); } else vanhS.emissiveIntensity = 2.4;
  }};
}

// ---------------------------------------------------------------- Chien Giap (mech 2 chan khop nguoc, sung 6 nong + ten lua)
function mech() {
  const g = new THREE.Group();
  const giap = VL('giap', {metalness: 0.6}), giap2 = VL('giap', {metalness: 0.6, lap: 0.5}), thep = VL('thep', {metalness: 0.88}), canh = new THREE.MeshStandardMaterial({color: 0xb8860b, roughness: 0.55, metalness: 0.4});
  const kinh = new THREE.MeshStandardMaterial({color: 0x100600, emissive: 0xff7a1a, emissiveIntensity: 1.6, roughness: 0.2, metalness: 0.5}), den = sang(0xff2a1a, 2.5), toiM = new THREE.MeshStandardMaterial({color: 0x0a0a0a, roughness: 1});
  const hong = new THREE.Group();   // xuong chau + than tren
  hong.position.y = 2.05;
  g.add(hong);
  them(hong, hop(1.0, 0.36, 0.7), thep, 0, 0, 0);
  them(hong, tru(0.2, 0.2, 1.5, 12), thep).rotation.z = Math.PI / 2;
  const than = new THREE.Group();
  than.position.y = 0.3;
  hong.add(than);
  them(than, tru(0.34, 0.4, 0.3, 14), thep, 0, 0, 0);                       // mam xoay
  // buong lai: mat cat doc
  const sh = new THREE.Shape();
  [[-0.85, 0.15], [-0.95, 0.95], [-0.5, 1.3], [0.35, 1.3], [0.95, 0.85], [1.0, 0.45], [0.6, 0.15]].forEach((p, i) => (i ? sh.lineTo(p[0], p[1]) : sh.moveTo(p[0], p[1])));
  const gb = new THREE.ExtrudeGeometry(sh, {depth: 1.3, bevelEnabled: true, bevelSize: 0.05, bevelThickness: 0.05, bevelSegments: 1});
  gb.rotateY(-Math.PI / 2); gb.translate(0.65, 0, 0);
  them(than, gb, giap);
  const ks = them(than, hop(1.0, 0.2, 0.05), kinh, 0, 0.95, 0.86);          // kinh buong lai
  ks.rotation.x = -0.62; ks.userData.khongBong = true;
  them(than, hop(1.42, 0.1, 0.5), canh, 0, 0.28, 0.55).rotation.x = 0.1;     // vach canh bao
  for (const s of [-1, 1]) {
    them(than, hop(0.12, 0.5, 0.9), giap2, 0.75 * s, 0.75, -0.2);            // giap suon
    them(than, tru(0.1, 0.1, 0.5, 8), thep, 0.4 * s, 1.0, -1.05).rotation.x = 1.2;   // ong xa
    const d = them(than, new THREE.SphereGeometry(0.06, 8, 6), den, 0.5 * s, 0.4, 0.98);
    d.userData.khongBong = true;
  }
  them(than, tru(0.01, 0.016, 1.3, 5), toiM, -0.5, 1.9, -0.6);
  // gia ten lua tren noc
  const tl = new THREE.Group();
  tl.position.set(0.3, 1.5, -0.25);
  than.add(tl);
  them(tl, hop(0.75, 0.42, 0.8), giap2).rotation.x = -0.25;
  for (let i = 0; i < 3; i++) for (let j = 0; j < 2; j++) { const lo = them(tl, tru(0.085, 0.085, 0.04, 10), toiM, -0.24 + i * 0.24, -0.02 + j * 0.2 - 0.1, 0.4 - (j * 0.2 - 0.1) * 0.25); lo.rotation.x = Math.PI / 2 - 0.25; }
  // tay sung: trai = sung 6 nong quay, phai = phao
  const vai = [];
  const nongQuay = new THREE.Group();
  for (const s of [-1, 1]) {
    const v = new THREE.Group();
    v.position.set(1.0 * s, 0.75, 0);
    than.add(v);
    them(v, new THREE.SphereGeometry(0.3, 12, 10), thep);
    them(v, hop(0.5, 0.5, 1.2), giap2, 0.15 * s, -0.12, 0.25);
    if (s < 0) {
      nongQuay.position.set(0.15 * s, -0.12, 0.85);
      v.add(nongQuay);
      for (let i = 0; i < 6; i++) { const a = i / 6 * Math.PI * 2; them(nongQuay, tru(0.035, 0.035, 1.1, 6), thep, Math.cos(a) * 0.11, Math.sin(a) * 0.11, 0.55).rotation.x = Math.PI / 2; }
      them(nongQuay, tru(0.17, 0.17, 0.08, 12), thep, 0, 0, 0.35).rotation.x = Math.PI / 2;
      them(nongQuay, tru(0.17, 0.17, 0.08, 12), thep, 0, 0, 1.02).rotation.x = Math.PI / 2;
      them(v, hop(0.3, 0.5, 0.5), canh, 0.15 * s, -0.55, 0.0);                // hop dan
    } else {
      them(v, tru(0.09, 0.12, 1.5, 12), thep, 0.15 * s, -0.12, 1.5).rotation.x = Math.PI / 2;
      them(v, tru(0.15, 0.15, 0.3, 12), thep, 0.15 * s, -0.12, 2.2).rotation.x = Math.PI / 2;
      them(v, tru(0.07, 0.07, 0.02, 10), toiM, 0.15 * s, -0.12, 2.36).rotation.x = Math.PI / 2;
    }
    vai.push(v);
  }
  // chan khop nguoc: hong -> dui (xuong + ra truoc) -> goi -> ong (xuong + ra sau) -> co chan -> ban chan
  const chan = [];
  for (const s of [-1, 1]) {
    const h = new THREE.Group();
    h.position.set(0.72 * s, 2.05, 0);
    g.add(h);
    them(h, tru(0.28, 0.28, 0.34, 12), giap2).rotation.z = Math.PI / 2;
    const dui = them(h, hop(0.36, 1.0, 0.5), giap, 0, -0.42, 0.26);
    dui.rotation.x = -0.55;
    them(h, tru(0.06, 0.06, 0.9, 6), thep, 0.12 * s, -0.4, 0.0).rotation.x = -0.75;   // xi lanh
    const goi = new THREE.Group();
    goi.position.set(0, -0.85, 0.52);
    h.add(goi);
    them(goi, tru(0.2, 0.2, 0.44, 12), thep).rotation.z = Math.PI / 2;
    const ong = them(goi, hop(0.28, 1.05, 0.34), giap2, 0, -0.45, -0.3);
    ong.rotation.x = 0.6;
    const co = new THREE.Group();
    co.position.set(0, -0.9, -0.6);
    goi.add(co);
    them(co, tru(0.14, 0.14, 0.36, 10), thep).rotation.z = Math.PI / 2;
    them(co, hop(0.55, 0.16, 1.05), giap, 0, -0.2, 0.2);
    for (const k of [-1, 1]) them(co, hop(0.2, 0.14, 0.4), thep, 0.17 * k, -0.22, 0.85).rotation.x = 0.2;
    them(co, hop(0.3, 0.14, 0.3), thep, 0, -0.2, -0.42);
    chan.push({h, goi, co});
  }
  bong(g);
  let buocCu = 0;
  return {g, h: 4.0, mau: 0xff9a3a, ten: 'Chiến Giáp', capNhat(o) {
    const di = Math.min(1, o.toc / 2.5), a = o.pha * 0.8 * Math.PI * 2;
    for (let i = 0; i < 2; i++) {
      const p = a + i * Math.PI, sn = Math.sin(p), nh = Math.max(0, Math.cos(p));   // nh: pha nhac chan
      const c = chan[i];
      c.h.rotation.x = -sn * 0.42 * di;
      c.goi.rotation.x = nh * 0.55 * di;
      c.co.rotation.x = sn * 0.42 * di - nh * 0.55 * di;   // ban chan luon song song mat dat
      c.h.position.y = 2.05 + Math.abs(Math.cos(a)) * 0.07 * di;
    }
    hong.position.y = 2.05 + Math.abs(Math.cos(a)) * 0.07 * di + Math.sin(o.t * 1.4) * 0.015;
    hong.rotation.z = Math.sin(a) * 0.03 * di;
    than.rotation.y = Math.sin(a) * 0.06 * di + Math.sin(o.t * 0.5) * 0.08;
    than.rotation.x = 0.05 * di;
    const tb = o.t - o.tBan, ban = tb >= 0 && tb < 0.6;
    if (ban) { nongQuay.rotation.z += o.dt * 30; than.rotation.x -= Math.max(0, 1 - tb / 0.15) * 0.05; }
    vai[1].position.z = ban ? -Math.max(0, 1 - tb / 0.3) * 0.18 : 0;
    const trung = o.t - o.tDau < 0.12;
    giap.emissive.setHex(trung ? 0x66200a : 0x000000);
    kinh.emissiveIntensity = 1.4 + Math.sin(o.t * 2) * 0.3;
    den.emissiveIntensity = Math.sin(o.t * 6) > 0 ? 3 : 0.4;
    const b = Math.floor(o.pha * 1.6);
    const dap = b !== buocCu && di > 0.3;
    buocCu = b;
    if (o.chet) {
      const f = Math.min(1, (o.t - o.tChet) / 0.9);
      hong.position.y = 2.05 - f * 1.2; hong.rotation.x = f * 0.9;
      for (const c of chan) { c.h.position.y = 2.05 - f * 1.2; c.h.rotation.x = -f * 0.9; c.goi.rotation.x = f * 1.5; c.co.rotation.x = -f * 0.6; }
      kinh.emissiveIntensity = 1.4 * (1 - f);
    } else hong.rotation.x = 0;
    return dap;
  }};
}

const TAO = {nhen, golem, tang, ufo, mech};
export function taoBoss3D(loai) { return TAO[loai](); }
// id quai cua server -> boss 3D
export const BOSS_3D = {30: 'mech', 32: 'nhen', 34: 'golem', 36: 'tang', 38: 'ufo'};
