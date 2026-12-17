// v8h-88b: nhan vat Army dung bang mo hinh 3D (khong dung anh). Khung xuong don gian + dong tac tinh bang code:
// di (vung tay chan), dung tho, nhay (co chan), giu sung ngam / giat khi ban, trung dan (chop do), nga khi chet.
import * as THREE from 'three';
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js';

// 10 nhan vat Army: mau ao, mau quan, mu, sung
const KIEU = [
  {ten: 'Gunner', ao: 0x3f6d2e, quan: 0x5a4a32, mu: 0x4d6b34, da: 0xf1c7a0, sung: 'truong', vien: 0xd8b04a},
  {ten: 'Miss 6', ao: 0xd8487a, quan: 0x3a3550, mu: 0xf2d24a, da: 0xf6d2b2, sung: 'ngan', vien: 0xffffff, toc: 0x6a3418},
  {ten: 'Electrician', ao: 0x2a64c8, quan: 0x283a5c, mu: 0xf0c020, da: 0xeec29a, sung: 'dien', vien: 0x7fe8ff},
  {ten: 'King Kong', ao: 0x5b3b26, quan: 0x3b2a1e, mu: 0x2e2e2e, da: 0x8a6448, sung: 'bua', vien: 0xc0c0c0},
  {ten: 'Rocketer', ao: 0x8a8f96, quan: 0x40464e, mu: 0xb8312a, da: 0xf0c6a0, sung: 'ten_lua', vien: 0xffa030},
  {ten: 'Granos', ao: 0x6b4a8e, quan: 0x2f2440, mu: 0x7c5a9e, da: 0xe6bd98, sung: 'phao', vien: 0xd070ff},
  {ten: 'Chicky', ao: 0xf2c63a, quan: 0xe08a2a, mu: 0xe23a2a, da: 0xffe7b0, sung: 'ngan', vien: 0xffb020},
  {ten: 'Tarzan', ao: 0x7a5a2a, quan: 0x4f6b2a, mu: 0x3a2412, da: 0xc98e62, sung: 'cung', vien: 0xa0e060, toc: 0x2a1a0a},
  {ten: 'Apache', ao: 0x2e5a5a, quan: 0x223636, mu: 0x1e2e2e, da: 0xe8bc94, sung: 'truong', vien: 0x60ffd0},
  {ten: 'Magenta', ao: 0xb02a9a, quan: 0x3a1a3a, mu: 0x2a2a2a, da: 0xf4cfb0, sung: 'dien', vien: 0xff60e0, toc: 0xe8c040},
];

// v8h-88m: net rieng cua tung nhan vat game goc
const DANG = ['linh', 'gai', 'tho', 'khi', 'tenlua', 'bom', 'ga', 'rung', 'long', 'caoboi'];
const hinhCache = {};
function hinh(k, f) { return hinhCache[k] || (hinhCache[k] = f()); }

function vat(g, geo, mat, x, y, z) {
  const m = new THREE.Mesh(geo, mat);
  m.position.set(x || 0, y || 0, z || 0);
  m.castShadow = true;
  g.add(m);
  return m;
}

function taoSung(loai, M) {
  const g = new THREE.Group();
  const B = (w, h, d) => hinh('b' + w + h + d, () => new THREE.BoxGeometry(w, h, d));
  const C = (r1, r2, h, s = 12) => hinh('c' + r1 + r2 + h + s, () => { const c = new THREE.CylinderGeometry(r1, r2, h, s); c.rotateX(Math.PI / 2); return c; });
  let dau = 0.6;
  if (loai === 'truong') {
    vat(g, B(0.07, 0.1, 0.5), M.thep, 0, 0, 0.12);
    vat(g, C(0.022, 0.022, 0.38), M.thep, 0, 0.02, 0.52);
    vat(g, B(0.06, 0.13, 0.09), M.go, 0, -0.1, 0.05);
    vat(g, B(0.06, 0.09, 0.2), M.go, 0, -0.02, -0.2);
    vat(g, B(0.04, 0.05, 0.14), M.thep, 0, 0.08, 0.15);
    dau = 0.72;
  } else if (loai === 'ngan') {
    vat(g, B(0.07, 0.11, 0.3), M.thep, 0, 0, 0.12);
    vat(g, C(0.03, 0.03, 0.16), M.vien, 0, 0.02, 0.32);
    vat(g, B(0.06, 0.14, 0.07), M.thep, 0, -0.1, 0.02);
    dau = 0.42;
  } else if (loai === 'dien') {
    vat(g, B(0.09, 0.12, 0.36), M.thep, 0, 0, 0.1);
    for (let i = 0; i < 3; i++) vat(g, hinh('vd', () => { const t = new THREE.TorusGeometry(0.06, 0.016, 6, 16); return t; }), M.vien, 0, 0.01, 0.32 + i * 0.07);
    vat(g, hinh('qd', () => new THREE.SphereGeometry(0.045, 12, 8)), M.vien, 0, 0.01, 0.55);
    dau = 0.58;
  } else if (loai === 'bua') {
    vat(g, C(0.03, 0.03, 0.5), M.go, 0, 0, 0.15);
    vat(g, B(0.2, 0.18, 0.16), M.thep, 0, 0, 0.42);
    dau = 0.5;
  } else if (loai === 'ten_lua') {
    vat(g, C(0.085, 0.085, 0.7), M.ao2, 0, 0.06, 0.1);
    vat(g, C(0.1, 0.085, 0.08), M.thep, 0, 0.06, 0.47);
    vat(g, hinh('nl', () => { const c = new THREE.ConeGeometry(0.07, 0.16, 10); c.rotateX(Math.PI / 2); return c; }), M.vien, 0, 0.06, 0.55);
    vat(g, B(0.05, 0.14, 0.06), M.thep, 0, -0.07, 0.02);
    dau = 0.62;
  } else if (loai === 'phao') {
    vat(g, C(0.09, 0.11, 0.5), M.thep, 0, 0.02, 0.15);
    vat(g, hinh('tp', () => new THREE.SphereGeometry(0.12, 14, 10)), M.ao2, 0, 0.02, -0.08);
    vat(g, hinh('vp', () => new THREE.TorusGeometry(0.1, 0.02, 6, 16)), M.vien, 0, 0.02, 0.4);
    dau = 0.48;
  } else { // cung
    const cung = vat(g, hinh('cg', () => new THREE.TorusGeometry(0.34, 0.018, 6, 24, Math.PI)), M.go, 0, 0, 0.18);
    cung.rotation.z = Math.PI / 2;
    cung.rotation.y = Math.PI / 2;
    vat(g, C(0.008, 0.008, 0.6), M.vien, 0, 0, 0.2);
    dau = 0.5;
  }
  g.userData.dau = dau;
  return g;
}

// v8h-88l: mau = mau lay tu chinh hinh nhan vat goc cua game (mu, ao, quan, da) -> ban 3D cua dung nhan vat + trang bi dang mac
export function taoLinh(nv, eq, vx, mau) {
  const K = {...KIEU[((nv | 0) % KIEU.length + KIEU.length) % KIEU.length]};
  if (mau) for (const k of ['mu', 'ao', 'quan', 'da']) if (mau[k] != null) K[k] = mau[k];
  const dang = DANG[((nv | 0) % 10 + 10) % 10];
  if (mau && mau.toc != null) K.toc = mau.toc;
  // trang bi doi sac mau ao 1 chut -> moi nguoi khac nhau
  let hat = 0;
  if (eq) for (const e of eq) hat = (hat * 31 + (e | 0) + 7) >>> 0;
  const lech = ((hat % 1000) / 1000 - 0.5) * 0.12;
  const S = (c, r = 0.75, m = 0, map = null) => new THREE.MeshStandardMaterial({color: c, roughness: r, metalness: m, map});
  // v8h-88k: quan phuc linh that (mau tram, xam dat), chi giu chut mau rieng cua nhan vat o ao + bang tay
  const ao = new THREE.Color(K.ao);
  if (eq && eq.length) ao.offsetHSL(lech, 0, 0);
  const M = {
    da: S(K.da, 0.6), ao: S(ao, 0.8, 0, vx.vai || null), ao2: S(new THREE.Color(K.ao).multiplyScalar(0.62), 0.8, 0.05), quan: S(K.quan, 0.9, 0, vx.vai || null), giap: S(new THREE.Color(K.quan).multiplyScalar(0.6), 0.85, 0.05),
    mu: S(K.mu, 0.55, 0.15), giay: S(0x1c1612, 0.8), thep: S(0x3a3f46, 0.35, 0.85), go: S(0x6b4528, 0.7),
    vien: new THREE.MeshStandardMaterial({color: K.vien, emissive: K.vien, emissiveIntensity: 0.35, roughness: 0.4, metalness: 0.3}),
    mat: S(0x1a1a1a, 0.3), trang: S(0xffffff, 0.3), toc: S(K.toc || K.mu, 0.8), dai: S(0x2a2218, 0.6),
  };
  const goc = new THREE.Group();
  const hong = new THREE.Group();
  hong.position.y = 0.72;
  goc.add(hong);
  const H = (k, f) => hinh(k, f);
  // chan: dui -> ong chan -> giay
  const chan = [];
  for (const s of [-1, 1]) {
    const dui = new THREE.Group();
    dui.position.set(0.11 * s, 0, 0);
    hong.add(dui);
    vat(dui, H('dui', () => new THREE.CapsuleGeometry(0.085, 0.22, 4, 10)), M.quan, 0, -0.17, 0);
    const goi = new THREE.Group();
    goi.position.y = -0.36;
    dui.add(goi);
    vat(goi, H('ong', () => new THREE.CapsuleGeometry(0.075, 0.2, 4, 10)), M.quan, 0, -0.14, 0);
    const giay = vat(goi, H('giay', () => new THREE.BoxGeometry(0.15, 0.1, 0.25, 1, 1, 1)), M.giay, 0, -0.32, 0.04);
    vat(goi, H('cogiay', () => new THREE.CylinderGeometry(0.085, 0.08, 0.14, 10)), M.giay, 0, -0.22, 0);

    chan.push({dui, goi});
  }
  // than
  const than = new THREE.Group();
  hong.add(than);
  vat(than, H('than', () => new THREE.CapsuleGeometry(0.19, 0.24, 6, 14)), M.ao, 0, 0.24, 0).scale.set(1.05, 1, 0.78);
  vat(than, H('dai', () => new THREE.CylinderGeometry(0.2, 0.2, 0.07, 16)), M.dai, 0, 0.04, 0).scale.set(1, 1, 0.8);
  vat(than, H('khoa', () => new THREE.BoxGeometry(0.07, 0.06, 0.02)), M.thep, 0, 0.04, 0.16);
  vat(than, H('balo', () => new THREE.BoxGeometry(0.28, 0.3, 0.13)), M.ao2, 0, 0.27, -0.21);

  // dau
  const co = new THREE.Group();
  co.position.y = 0.5;
  than.add(co);
  const dau = new THREE.Group();
  dau.position.y = 0.16;
  co.add(dau);
  vat(dau, H('dau', () => new THREE.SphereGeometry(0.2, 20, 16)), M.da, 0, 0, 0);
  for (const s of [-1, 1]) {
    vat(dau, H('mat', () => new THREE.SphereGeometry(0.032, 10, 8)), M.trang, 0.075 * s, 0.01, 0.175);
    vat(dau, H('con', () => new THREE.SphereGeometry(0.018, 8, 6)), M.mat, 0.075 * s, 0.01, 0.2);
  }
  vat(dau, H('mui', () => new THREE.SphereGeometry(0.025, 8, 6)), M.da, 0, -0.04, 0.2);
  // dau: moi nhan vat 1 kieu rieng (mu linh, mao ga + mo, khi dot, mu cao boi + toc dai, long chim, ...)
  const non = () => { const m = vat(dau, H('mu', () => new THREE.SphereGeometry(0.215, 20, 12, 0, Math.PI * 2, 0, Math.PI * 0.52)), M.mu, 0, 0.02, 0); m.rotation.x = -0.12; return m; };
  const tocDai = (dai) => { const t = vat(dau, H('toc' + dai, () => new THREE.SphereGeometry(0.2, 14, 10, 0, Math.PI * 2, Math.PI * 0.3, Math.PI * 0.55)), M.toc, 0, -0.03, -0.05); t.scale.set(1.08, dai, 1.1); };
  if (dang === 'ga') {
    for (let i = 0; i < 4; i++) vat(dau, H('mao' + i, () => new THREE.SphereGeometry(0.07 - i * 0.008, 10, 8)), M.mu, 0, 0.21 - i * 0.015, 0.1 - i * 0.08).scale.set(0.55, 1.25, 1);
    const mo = vat(dau, H('mo', () => { const c = new THREE.ConeGeometry(0.06, 0.16, 8); c.rotateX(Math.PI / 2); return c; }), M.vien, 0, -0.04, 0.25);
    vat(dau, H('yem', () => new THREE.SphereGeometry(0.035, 8, 6)), M.mu, 0, -0.13, 0.19).scale.set(0.7, 1.3, 0.7);
    vat(than, H('duoi', () => new THREE.SphereGeometry(0.1, 10, 8)), M.mu, 0, 0.18, -0.2).scale.set(0.5, 1.3, 1.2);
  } else if (dang === 'khi') {
    vat(dau, H('longkhi', () => new THREE.SphereGeometry(0.212, 18, 12, 0, Math.PI * 2, 0, Math.PI * 0.62)), M.ao, 0, 0.0, -0.02).rotation.x = -0.35;
    vat(dau, H('mom', () => new THREE.SphereGeometry(0.11, 12, 10)), M.da, 0, -0.08, 0.14).scale.set(1.2, 0.85, 1);
    for (const s of [-1, 1]) vat(dau, H('tai', () => new THREE.SphereGeometry(0.06, 8, 6)), M.da, 0.2 * s, 0.02, 0).scale.set(0.5, 1, 1);
    vat(than, H('nguc', () => new THREE.SphereGeometry(0.15, 12, 8)), M.da, 0, 0.3, 0.1).scale.set(1.1, 1, 0.5);
  } else if (dang === 'caoboi' || dang === 'gai') {
    tocDai(dang === 'caoboi' ? 1.9 : 1.6);
    if (dang === 'caoboi') {
      vat(dau, H('chop', () => new THREE.CylinderGeometry(0.13, 0.17, 0.14, 16)), M.mu, 0, 0.2, 0);
      vat(dau, H('vanhr', () => new THREE.CylinderGeometry(0.33, 0.33, 0.022, 24)), M.mu, 0, 0.13, 0).rotation.x = -0.08;
    } else {
      for (const s of [-1, 1]) vat(dau, H('no', () => new THREE.SphereGeometry(0.06, 8, 6)), M.vien, 0.07 * s, 0.2, -0.02).scale.set(1.2, 0.8, 0.6);
    }
  } else if (dang === 'rung') {
    tocDai(1.5);
    vat(dau, H('bangdau', () => new THREE.CylinderGeometry(0.204, 0.204, 0.035, 18)), M.vien, 0, 0.09, 0);
  } else if (dang === 'long') {
    vat(dau, H('bangdau', () => new THREE.CylinderGeometry(0.204, 0.204, 0.035, 18)), M.mu, 0, 0.09, 0);
    for (let i = -3; i <= 3; i++) { const l = vat(dau, H('long1', () => new THREE.ConeGeometry(0.035, 0.24, 6)), i % 2 ? M.vien : M.trang, i * 0.05, 0.24 - Math.abs(i) * 0.012, -0.08); l.rotation.set(-0.35, 0, -i * 0.16); }
    tocDai(1.3);
  } else if (dang === 'bom') {
    non().scale.set(1.12, 1.15, 1.12);
    vat(dau, H('ngoi', () => new THREE.CylinderGeometry(0.02, 0.02, 0.1, 6)), M.vien, 0, 0.27, 0);
  } else {
    non();
    vat(dau, H('vanh', () => new THREE.CylinderGeometry(0.23, 0.24, 0.025, 22)), M.mu, 0, 0.0, 0.03).rotation.x = -0.12;
    if (dang === 'tho') vat(dau, H('den', () => new THREE.SphereGeometry(0.04, 8, 6)), M.vien, 0, 0.14, 0.19);
    else vat(dau, H('kinh', () => new THREE.BoxGeometry(0.22, 0.05, 0.04)), M.mat, 0, 0.11, 0.17).rotation.x = -0.3;
    if (dang === 'tenlua') for (const s of [-1, 1]) { vat(than, H('binh', () => new THREE.CylinderGeometry(0.07, 0.07, 0.34, 10)), M.thep, 0.09 * s, 0.3, -0.3); vat(than, H('lua', () => new THREE.ConeGeometry(0.05, 0.12, 8)), M.vien, 0.09 * s, 0.07, -0.3).rotation.x = Math.PI; }
  }
  // tay: vai -> khuyu -> ban tay; sung gan vao tay phai
  const tay = [];
  for (const s of [-1, 1]) {
    const vai = new THREE.Group();
    vai.position.set(0.25 * s, 0.42, 0);
    than.add(vai);
    const canh = vat(vai, H('canh', () => new THREE.CapsuleGeometry(0.065, 0.16, 4, 10)), dang === 'rung' ? M.da : M.ao, 0, -0.12, 0);
    if (dang === 'khi') canh.scale.set(1.5, 1.1, 1.5);
    const khuyu = new THREE.Group();
    khuyu.position.y = -0.25;
    vai.add(khuyu);
    vat(khuyu, H('cang', () => new THREE.CapsuleGeometry(0.055, 0.14, 4, 10)), M.da, 0, -0.1, 0);
    vat(khuyu, H('nam', () => new THREE.SphereGeometry(0.06, 10, 8)), M.giay, 0, -0.22, 0);
    vat(khuyu, H('cang2', () => new THREE.CylinderGeometry(0.06, 0.058, 0.12, 8)), M.ao, 0, -0.04, 0);
    if (s < 0) vat(vai, H('bangtay', () => new THREE.CylinderGeometry(0.072, 0.072, 0.05, 10)), M.vien, 0, -0.1, 0);
    tay.push({vai, khuyu});
  }
  const sung = taoSung(K.sung, M);
  // v8h-88k: sung om CHINH GIUA nguc, nong thang ra truoc mat -> dan ra thang hang voi nguoi
  sung.position.set(0.02, 0.33, 0.24);
  sung.scale.setScalar(1.15);
  than.add(sung);
  dau.scale.setScalar(1.12);   // dau to kieu nhan vat Army goc
  // loe nong sung
  const loe = new THREE.Mesh(H('loe', () => new THREE.SphereGeometry(0.09, 8, 6)), new THREE.MeshBasicMaterial({color: 0xffe08a, transparent: true, opacity: 0, blending: THREE.AdditiveBlending, depthWrite: false}));
  loe.position.set(0, 0.02, sung.userData.dau);
  sung.add(loe);
  loe.userData.giu = true;
  // gop cac manh cung 1 khop thanh 1 mesh (mau dinh) -> moi nhan vat ~12 lenh ve thay vi ~45
  const thuong = new THREE.MeshStandardMaterial({vertexColors: true, roughness: 0.86, metalness: 0.04});
  const sang = new THREE.MeshStandardMaterial({vertexColors: true, roughness: 0.4, metalness: 0.3, emissive: K.vien, emissiveIntensity: 0.35});
  const khop = [];
  goc.traverse((o) => { if (o.isGroup || o === goc) khop.push(o); });
  for (const k of khop) {
    const nhom = {thuong: [], sang: []};
    for (const c of k.children.slice()) {
      if (!c.isMesh || c.userData.giu) continue;
      c.updateMatrix();
      const g = c.geometry.index ? c.geometry.clone() : c.geometry.clone();
      g.applyMatrix4(c.matrix);
      for (const a of Object.keys(g.attributes)) if (a !== 'position' && a !== 'normal' && a !== 'uv') g.deleteAttribute(a);
      const n = g.attributes.position.count, mau = new Float32Array(n * 3), cl = c.material.color;
      for (let i = 0; i < n; i++) { mau[i * 3] = cl.r; mau[i * 3 + 1] = cl.g; mau[i * 3 + 2] = cl.b; }
      g.setAttribute('color', new THREE.BufferAttribute(mau, 3));
      (c.material === M.vien ? nhom.sang : nhom.thuong).push(g.index ? g : g);
      k.remove(c);
    }
    for (const [ten, ds] of Object.entries(nhom)) {
      if (!ds.length) continue;
      const gop = mergeGeometries(ds.map((g) => (g.index ? g.toNonIndexed() : g)), false);
      const m = new THREE.Mesh(gop, ten === 'sang' ? sang : thuong);
      m.castShadow = true;
      k.add(m);
    }
  }
  for (const v of Object.values(M)) v.dispose();
  M.ao = thuong;
  M.da = thuong;

  const L = {
    g: goc, hong, than, co, dau, chan, tay, sung, loe, M, K,
    pha: 0, huong: 0, nga: 0, gioBan: 9, chop: 9, tho: Math.random() * 6,
    // dau nong sung (toa do the gioi) -> dan bay ra tu day
    dauSung(v) { loe.getWorldPosition(v); return v; },
    capNhat(dt, o) {
      // o: {di: 0..1 (toc do), bay: dang tren khong, ngam: dang ngam/ban, chet}
      this.tho += dt;
      this.gioBan += dt;
      this.chop += dt;
      const di = o.di || 0;
      this.pha += dt * (4 + 7 * di) * (di > 0.05 ? 1 : 0);
      const p = this.pha;
      const vung = di > 0.05 ? Math.sin(p) : 0;
      const vung2 = di > 0.05 ? Math.sin(p + Math.PI) : 0;
      // chan
      const bay = o.bay ? 1 : 0;
      chan[0].dui.rotation.x = vung * 0.7 * di - bay * 0.6;
      chan[1].dui.rotation.x = vung2 * 0.7 * di - bay * 0.2;
      chan[0].goi.rotation.x = Math.max(0, -Math.cos(p)) * 0.9 * di + bay * 1.0;
      chan[1].goi.rotation.x = Math.max(0, Math.cos(p)) * 0.9 * di + bay * 0.5;
      // nhun hong khi di, tho khi dung
      hong.position.y = 0.72 + (di > 0.05 ? Math.abs(Math.cos(p)) * 0.05 * di - 0.02 * di : Math.sin(this.tho * 2) * 0.006);
      than.rotation.y = vung * 0.12 * di;
      than.rotation.x = 0.08 * di + (o.ngam ? 0.03 : 0);
      than.scale.y = 1 + Math.sin(this.tho * 2) * 0.01;
      dau.rotation.y = -vung * 0.08 * di;
      // tay: ngam -> 2 tay dua sung ra truoc; khong ngam -> om sung ngang bung, vung nhe
      const ngam = o.ngam ? 1 : 0;
      const gi = Math.max(0, 1 - this.gioBan / 0.12); // giat lui khi ban
      const tP = tay[1], tT = tay[0];
      // 2 tay om sung giua nguc: tay phai nam bang sung (gan nguoi), tay trai do op lot tay (xa hon)
      tP.vai.rotation.set(-0.55 + gi * 0.08, 0, -0.5);
      tP.khuyu.rotation.set(-1.25, 0, 0);
      tT.vai.rotation.set(-1.05 + gi * 0.08, 0, 0.5);
      tT.khuyu.rotation.set(-0.55, 0, 0);
      sung.rotation.x = -(o.cao || 0) - gi * 0.16;
      sung.position.z = 0.24 - gi * 0.05;
      this.loe.material.opacity = gi;
      this.loe.scale.setScalar(0.7 + gi * 1.2);
      // trung dan: chop do
      const c = Math.max(0, 1 - this.chop / 0.18);
      M.ao.emissive.setRGB(c * 0.9, c * 0.1, c * 0.05);
      M.da.emissive.setRGB(c * 0.9, c * 0.1, c * 0.05);
      // chet: nga ngua (xoay quanh chan)
      const nga = o.chet ? Math.min(1, this.nga + dt * 3.2) : Math.max(0, this.nga - dt * 4);
      this.nga = nga;
      const e = nga * nga * (3 - 2 * nga);
      goc.rotation.x = -e * 1.5;
      goc.position.y = e * 0.12;
    },
    ban() { this.gioBan = 0; },
    trung() { this.chop = 0; },
  };
  return L;
}
