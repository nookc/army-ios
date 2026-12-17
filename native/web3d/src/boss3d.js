// v8h-88h: boss 3D THAT (dung hinh khoi, co chieu sau, chan / banh / canh chuyen dong theo quang duong di)
// thay cho boss 2D dan phang. 4 con: Nhen Chua, Golem Da, Xe Tang, UFO.
// taoBoss3D(loai) -> {g, h, mau, ten, bay, capNhat(o)}  voi o = {t, dt, pha, toc, tBan, tDau, chet, tChet}
import * as THREE from 'three';

const M = (c, o = {}) => new THREE.MeshStandardMaterial({color: c, roughness: 0.6, metalness: 0.15, ...o});
const sang = (c, k = 2.5) => new THREE.MeshStandardMaterial({color: 0x110000, emissive: c, emissiveIntensity: k, roughness: 0.4});
const them = (cha, geo, mat, x = 0, y = 0, z = 0) => { const m = new THREE.Mesh(geo, mat); m.position.set(x, y, z); cha.add(m); return m; };
function bong(g) { g.traverse((o) => { if (o.isMesh && !o.userData.khongBong) o.castShadow = true; }); }

// ---------------------------------------------------------------- Nhen Chua
function nhen() {
  const g = new THREE.Group();
  const da = M(0x2a1638, {roughness: 0.45}), vang = M(0xd9a520, {roughness: 0.4, metalness: 0.4}), mat = sang(0xff2a1a, 3.2), doc = sang(0x7dff3a, 2.2);
  const than = new THREE.Group();
  g.add(than);
  const bung = them(than, new THREE.SphereGeometry(0.85, 24, 18), da, 0, 0, -0.95);
  bung.scale.set(1, 0.85, 1.25);
  for (let i = 0; i < 4; i++) { const v = them(than, new THREE.TorusGeometry(0.62 - i * 0.12, 0.045, 6, 24), vang, 0, 0.08 + i * 0.13, -0.95 - i * 0.12); v.rotation.x = Math.PI / 2 - 0.25; }
  const tuiDoc = them(than, new THREE.SphereGeometry(0.22, 12, 10), doc, 0, 0.1, -2.0);
  const nguc = them(than, new THREE.SphereGeometry(0.55, 20, 14), da, 0, -0.05, 0.25);
  nguc.scale.set(1.05, 0.7, 1.15);
  const dau = them(than, new THREE.SphereGeometry(0.36, 16, 12), da, 0, -0.02, 0.85);
  for (const [x, y, r] of [[-0.12, 0.16, 0.07], [0.12, 0.16, 0.07], [-0.25, 0.1, 0.05], [0.25, 0.1, 0.05], [-0.07, 0.03, 0.04], [0.07, 0.03, 0.04]]) them(than, new THREE.SphereGeometry(r, 8, 6), mat, x, y - 0.02, 1.15);
  const nanh = [];
  for (const s of [-1, 1]) { const n = them(than, new THREE.ConeGeometry(0.07, 0.38, 8), vang, 0.14 * s, -0.22, 1.12); n.rotation.x = Math.PI * 0.85; nanh.push(n); }
  // 8 chan: hong (xoay y = dua truoc sau, xoay z = nhac len) -> dui -> ong
  const chan = [];
  for (let i = 0; i < 8; i++) {
    const s = i < 4 ? -1 : 1, k = i % 4;
    const hong = new THREE.Group();
    hong.position.set(0.42 * s, 0, 0.6 - k * 0.3);
    const gocGoc = (k - 1.5) * -0.42;
    than.add(hong);
    const dui = new THREE.Group();
    hong.add(dui);
    const d1 = them(dui, new THREE.CylinderGeometry(0.075, 0.06, 1.15, 8), da, 0.55 * s, 0.32, 0);
    d1.rotation.z = -s * 1.05;
    them(dui, new THREE.SphereGeometry(0.1, 8, 6), vang, 1.05 * s, 0.61, 0);
    const d2 = them(dui, new THREE.CylinderGeometry(0.055, 0.02, 1.7, 8), da, 1.42 * s, -0.12, 0);
    d2.rotation.z = s * 0.45;
    chan.push({hong, dui, s, k, gocGoc, lech: ((k % 2) ^ (s > 0 ? 1 : 0)) ? 0.5 : 0});
  }
  bong(g);
  than.position.y = 1.0;
  return {g, h: 2.0, mau: 0x9cff4a, ten: 'Nhện Chúa', capNhat(o) {
    const di = Math.min(1, o.toc / 2.5);
    for (const c of chan) {
      const f = ((o.pha * 1.4 + c.lech) % 1 + 1) % 1;
      // nua chu ky dau: chan cham dat keo ve sau; nua sau: nhac len dua ra truoc
      const dua = f < 0.5 ? 0.5 - f * 2 : (f - 0.5) * 2 - 0.5;
      const nhac = f < 0.5 ? 0 : Math.sin((f - 0.5) * 2 * Math.PI);
      c.hong.rotation.y = c.gocGoc + dua * 0.55 * di * -c.s;
      c.dui.rotation.z = c.s * (nhac * 0.38 * di + Math.sin(o.t * 2 + c.k) * 0.02);
    }
    than.position.y = 1.0 + Math.sin(o.pha * 1.4 * Math.PI * 4) * 0.04 * di + Math.sin(o.t * 2.2) * 0.03;
    than.rotation.z = Math.sin(o.pha * 1.4 * Math.PI * 2) * 0.03 * di;
    const tb = o.t - o.tBan;
    than.rotation.x = tb >= 0 && tb < 0.4 ? -Math.sin(tb / 0.4 * Math.PI) * 0.28 : 0;   // chom len phun doc
    tuiDoc.material.emissiveIntensity = 2 + Math.sin(o.t * 5) * 0.8 + (tb >= 0 && tb < 0.4 ? 4 : 0);
    for (const n of nanh) n.rotation.z = Math.sin(o.t * 6) * 0.15;
    const trung = o.t - o.tDau < 0.12;
    da.emissive.setHex(trung ? 0x882222 : 0x000000);
    mat.emissiveIntensity = trung ? 7 : 3.2;
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.8); than.position.y = 1.0 - f * 0.75; than.rotation.z = f * 0.5; for (const c of chan) c.dui.rotation.z = c.s * -0.55 * f; }
  }};
}

// ---------------------------------------------------------------- Golem Da
function golem() {
  const g = new THREE.Group();
  const da = M(0x76766e, {roughness: 0.95, flatShading: true}), toi = M(0x4a4a46, {roughness: 0.95, flatShading: true}), reu = M(0x4f7a35, {roughness: 1, flatShading: true}), loi = sang(0xff7a1a, 3);
  const khoi = (cha, r, x, y, z, m = da, sx = 1, sy = 1, sz = 1) => { const k = them(cha, new THREE.DodecahedronGeometry(r, 0), m, x, y, z); k.scale.set(sx, sy, sz); k.rotation.set(x * 3 + r, y * 2, z * 5); return k; };
  const than = new THREE.Group();
  g.add(than);
  khoi(than, 0.95, 0, 2.15, 0, da, 1.15, 1, 0.85);
  khoi(than, 0.7, 0, 1.35, 0, toi, 1, 0.8, 0.8);
  khoi(than, 0.5, -0.75, 2.75, 0, da, 1.1, 0.8, 1);
  khoi(than, 0.5, 0.75, 2.75, 0, da, 1.1, 0.8, 1);
  khoi(than, 0.33, 0.5, 3.0, -0.2, reu, 1.2, 0.5, 1.1);
  khoi(than, 0.28, -0.6, 3.05, 0.1, reu, 1.2, 0.5, 1.1);
  const tim = them(than, new THREE.SphereGeometry(0.3, 14, 10), loi, 0, 2.15, 0.62);
  const dau = new THREE.Group();
  dau.position.set(0, 3.05, 0.15);
  than.add(dau);
  khoi(dau, 0.42, 0, 0.2, 0, toi, 1, 0.9, 0.95);
  for (const s of [-1, 1]) them(dau, new THREE.SphereGeometry(0.075, 8, 6), loi, 0.16 * s, 0.25, 0.36);
  const tay = [], chan = [];
  for (const s of [-1, 1]) {
    const vai = new THREE.Group();
    vai.position.set(1.15 * s, 2.7, 0);
    than.add(vai);
    khoi(vai, 0.4, 0.05 * s, -0.55, 0, da, 0.85, 1.5, 0.85);
    khoi(vai, 0.5, 0.1 * s, -1.45, 0.05, toi, 1, 1.25, 1);
    them(vai, new THREE.SphereGeometry(0.12, 8, 6), loi, 0.1 * s, -1.0, 0.2);
    tay.push(vai);
    const hong = new THREE.Group();
    hong.position.set(0.45 * s, 1.05, 0);
    g.add(hong);
    khoi(hong, 0.4, 0, -0.35, 0, da, 0.95, 1.2, 0.95);
    khoi(hong, 0.45, 0, -0.85, 0.08, toi, 1, 0.75, 1.3);
    chan.push(hong);
  }
  bong(g);
  let buocCu = 0;
  return {g, h: 3.7, mau: 0xff8a2a, ten: 'Golem Đá', capNhat(o) {
    const di = Math.min(1, o.toc / 2.5), a = o.pha * 1.1 * Math.PI * 2;
    chan[0].rotation.x = Math.sin(a) * 0.55 * di;
    chan[1].rotation.x = -Math.sin(a) * 0.55 * di;
    tay[0].rotation.x = -Math.sin(a) * 0.45 * di;
    tay[1].rotation.x = Math.sin(a) * 0.45 * di;
    tay[0].rotation.z = -0.12; tay[1].rotation.z = 0.12;
    than.position.y = Math.abs(Math.cos(a)) * 0.12 * di + Math.sin(o.t * 1.6) * 0.025;
    than.rotation.z = Math.sin(a) * 0.05 * di;
    than.rotation.y = Math.sin(a) * 0.1 * di;
    const tb = o.t - o.tBan;
    if (tb >= 0 && tb < 0.5) { const f = Math.sin(tb / 0.5 * Math.PI); tay[0].rotation.x = -f * 2.3; tay[1].rotation.x = -f * 2.3; than.rotation.x = f * 0.12; } else than.rotation.x = 0;   // gio 2 tay nem da
    tim.material.emissiveIntensity = 2.6 + Math.sin(o.t * 3) * 0.9 + (tb >= 0 && tb < 0.5 ? 3 : 0);
    tim.scale.setScalar(1 + Math.sin(o.t * 3) * 0.08);
    const trung = o.t - o.tDau < 0.12;
    da.emissive.setHex(trung ? 0x993311 : 0x000000);
    dau.rotation.y = Math.sin(o.t * 0.9) * 0.2;
    const b = Math.floor(o.pha * 2.2);
    const dap = b !== buocCu && di > 0.3;
    buocCu = b;
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.9); than.rotation.x = f * 1.35; than.position.y = -f * 0.9; tay[0].rotation.x = tay[1].rotation.x = f * 0.8; }
    return dap;   // true = vua dap chan (rung dat / bui)
  }};
}

// ---------------------------------------------------------------- Xe Tang
function tang() {
  const g = new THREE.Group();
  const son = M(0x4f6b3a, {roughness: 0.7, metalness: 0.35}), dam = M(0x34452a, {roughness: 0.75, metalness: 0.35}), thep = M(0x2a2d30, {roughness: 0.5, metalness: 0.8}), xich = M(0x1b1b1b, {roughness: 0.9}), den = sang(0xff3a2a, 3), sao = sang(0xffd23a, 1.6);
  const than = new THREE.Group();
  g.add(than);
  them(than, new THREE.BoxGeometry(1.9, 0.55, 3.3), son, 0, 0.85, 0);
  const mui = them(than, new THREE.BoxGeometry(1.9, 0.4, 0.9), dam, 0, 0.72, 1.75);
  mui.rotation.x = 0.5;
  them(than, new THREE.BoxGeometry(1.5, 0.25, 1.1), dam, 0, 1.2, -0.95);
  const banh = [];
  for (const s of [-1, 1]) {
    them(than, new THREE.BoxGeometry(0.5, 0.62, 3.6), xich, 1.08 * s, 0.42, 0);
    them(than, new THREE.BoxGeometry(0.56, 0.1, 3.7), dam, 1.08 * s, 0.78, 0);
    for (let i = 0; i < 5; i++) {
      const b = them(than, new THREE.CylinderGeometry(0.3, 0.3, 0.54, 12), thep, 1.09 * s, 0.34, -1.4 + i * 0.7);
      b.rotation.z = Math.PI / 2;
      const nan = them(b, new THREE.BoxGeometry(0.5, 0.56, 0.08), son, 0, 0, 0);
      nan.userData.khongBong = true;
      banh.push(b);
    }
  }
  const thap = new THREE.Group();
  thap.position.set(0, 1.2, 0.15);
  than.add(thap);
  them(thap, new THREE.CylinderGeometry(0.72, 0.85, 0.55, 18), son, 0, 0.27, 0);
  them(thap, new THREE.CylinderGeometry(0.3, 0.3, 0.2, 12), dam, 0.25, 0.63, -0.2);
  them(thap, new THREE.SphereGeometry(0.09, 8, 6), den, -0.35, 0.6, 0.3);
  const s5 = them(thap, new THREE.CircleGeometry(0.2, 5), sao, 0, 0.3, 0);
  s5.position.set(0.74, 0.28, 0); s5.rotation.y = Math.PI / 2; s5.userData.khongBong = true;
  const nong = new THREE.Group();
  nong.position.set(0, 0.3, 0.6);
  thap.add(nong);
  const n1 = them(nong, new THREE.CylinderGeometry(0.11, 0.13, 2.1, 12), thep, 0, 0, 1.05);
  n1.rotation.x = Math.PI / 2;
  const n2 = them(nong, new THREE.CylinderGeometry(0.17, 0.17, 0.35, 12), thep, 0, 0, 2.05);
  n2.rotation.x = Math.PI / 2;
  const ang = them(thap, new THREE.CylinderGeometry(0.015, 0.015, 1.3, 5), thep, -0.45, 1.1, -0.45);
  bong(g);
  return {g, h: 2.4, mau: 0xffb13a, ten: 'Xe Tăng', capNhat(o) {
    for (const b of banh) b.rotation.x = o.pha * 6;
    const di = Math.min(1, o.toc / 2.5);
    than.position.y = Math.sin(o.t * 22) * 0.012 * (0.3 + di) + Math.sin(o.pha * 9) * 0.02 * di;
    than.rotation.x = Math.sin(o.pha * 4.5) * 0.015 * di;
    const tb = o.t - o.tBan;
    const giat = tb >= 0 && tb < 0.35 ? Math.sin(Math.min(1, tb / 0.07) * Math.PI / 2) * (1 - tb / 0.35) : 0;
    nong.position.z = 0.6 - giat * 0.45;
    than.rotation.x -= giat * 0.05;
    thap.rotation.y = Math.sin(o.t * 0.7) * 0.25 * (1 - Math.min(1, Math.max(0, 1 - tb)));   // vua ban: thap phao thang; ranh: quet qua lai
    ang.rotation.z = Math.sin(o.t * 5) * 0.05 * (0.3 + di);
    const trung = o.t - o.tDau < 0.12;
    son.emissive.setHex(trung ? 0x993311 : 0x000000);
    den.emissiveIntensity = 2 + (Math.sin(o.t * 8) > 0 ? 2.5 : 0);
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.7); thap.position.y = 1.2 + Math.sin(f * Math.PI) * 0.9; thap.rotation.z = f * 0.7; thap.rotation.x = f * 0.4; son.color.setHex(0x2b2b26); }
    else { thap.position.y = 1.2; thap.rotation.z = 0; thap.rotation.x = 0; son.color.setHex(0x4f6b3a); }
  }};
}

// ---------------------------------------------------------------- UFO
function ufo() {
  const g = new THREE.Group();
  const bac = M(0xb9c2cc, {roughness: 0.25, metalness: 0.9}), toi = M(0x3a4048, {roughness: 0.4, metalness: 0.8});
  const kinh = new THREE.MeshStandardMaterial({color: 0x66e8ff, emissive: 0x2ad0ff, emissiveIntensity: 1.2, roughness: 0.1, metalness: 0.2, transparent: true, opacity: 0.75});
  const than = new THREE.Group();
  than.position.y = 2.6;
  g.add(than);
  const dia = them(than, new THREE.SphereGeometry(1.7, 32, 16), bac);
  dia.scale.set(1, 0.24, 1);
  const vanh = them(than, new THREE.TorusGeometry(1.68, 0.09, 8, 40), toi);
  vanh.rotation.x = Math.PI / 2;
  them(than, new THREE.SphereGeometry(0.75, 20, 14, 0, Math.PI * 2, 0, Math.PI / 2), kinh, 0, 0.22, 0);
  them(than, new THREE.CylinderGeometry(0.55, 0.85, 0.3, 20), toi, 0, -0.42, 0);
  const nguoi = them(than, new THREE.SphereGeometry(0.26, 12, 10), M(0x6ad13a, {roughness: 0.5}), 0, 0.42, 0);
  nguoi.scale.set(1, 1.25, 1);
  for (const s of [-1, 1]) them(than, new THREE.SphereGeometry(0.07, 8, 6), new THREE.MeshBasicMaterial({color: 0x111111}), 0.1 * s, 0.5, 0.2);
  const den = [], quay = new THREE.Group();
  than.add(quay);
  for (let i = 0; i < 10; i++) {
    const a = i / 10 * Math.PI * 2;
    const d = them(quay, new THREE.SphereGeometry(0.1, 8, 6), sang(i % 2 ? 0xffe23a : 0xff3ad0, 3), Math.cos(a) * 1.35, -0.17, Math.sin(a) * 1.35);
    den.push(d);
  }
  const tia = them(than, new THREE.ConeGeometry(1.0, 2.4, 20, 1, true), new THREE.MeshBasicMaterial({color: 0x7dffb0, transparent: true, opacity: 0.16, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide}), 0, -1.75, 0);
  tia.userData.khongBong = true;
  kinh.userData = {};
  bong(g);
  return {g, h: 3.6, mau: 0x66ffc0, ten: 'UFO', bay: 2.6, capNhat(o) {
    const di = Math.min(1, o.toc / 2.5);
    than.position.y = 2.6 + Math.sin(o.t * 1.8) * 0.18;
    than.rotation.x = 0.16 * di + Math.sin(o.t * 1.3) * 0.04;   // chui mui khi bay toi
    than.rotation.z = Math.sin(o.t * 1.1) * 0.05;
    quay.rotation.y = o.t * 1.6;
    for (let i = 0; i < den.length; i++) den[i].material.emissiveIntensity = ((Math.floor(o.t * 6) + i) % 3 === 0) ? 5 : 1.2;
    const tb = o.t - o.tBan;
    tia.material.opacity = 0.14 + Math.sin(o.t * 4) * 0.04 + (tb >= 0 && tb < 0.3 ? 0.35 : 0);
    tia.scale.set(1 + Math.sin(o.t * 3) * 0.06, 1, 1 + Math.sin(o.t * 3) * 0.06);
    const trung = o.t - o.tDau < 0.12;
    bac.emissive.setHex(trung ? 0x993311 : 0x000000);
    if (o.chet) { const f = Math.min(1, (o.t - o.tChet) / 0.9); than.position.y = 2.6 - f * f * 2.3; than.rotation.z = f * 1.1; than.rotation.x = f * 0.5; tia.material.opacity = 0; }
  }};
}

const TAO = {nhen, golem, tang, ufo};
export function taoBoss3D(loai) { return TAO[loai](); }
// id quai cua server -> boss 3D
export const BOSS_3D = {32: 'nhen', 34: 'golem', 36: 'tang', 38: 'ufo'};
