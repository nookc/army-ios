// v8h-88b: Loan chien - robot bay 3D, dan (vet sang), no, so sat thuong.
import * as THREE from 'three';
import {xbr4x} from 'xbr-js';
import {DAN} from './dan_goc.js';

export function taoRobot(vx) {
  const g = new THREE.Group();
  const kim = new THREE.MeshStandardMaterial({color: 0x9aa3ad, roughness: 0.35, metalness: 0.85, map: vx.kimLoai});
  const toi = new THREE.MeshStandardMaterial({color: 0x2b3038, roughness: 0.5, metalness: 0.7});
  const mat = new THREE.MeshStandardMaterial({color: 0x220000, emissive: 0xff3322, emissiveIntensity: 2.4, roughness: 0.3});
  const xanh = new THREE.MeshStandardMaterial({color: 0x001a22, emissive: 0x33d6ff, emissiveIntensity: 2.2});
  const than = new THREE.Mesh(new THREE.SphereGeometry(0.42, 24, 16), kim);
  than.scale.set(1, 0.85, 1);
  g.add(than);
  const dai = new THREE.Mesh(new THREE.TorusGeometry(0.43, 0.06, 8, 28), toi);
  dai.rotation.x = Math.PI / 2;
  g.add(dai);
  const kinh = new THREE.Mesh(new THREE.SphereGeometry(0.3, 20, 12, -0.9, 1.8, 1.1, 0.75), mat);
  kinh.position.z = 0.16;
  kinh.scale.set(1, 0.8, 0.8);
  g.add(kinh);
  for (const s of [-1, 1]) {
    const vai = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.16, 0.3), toi);
    vai.position.set(0.5 * s, -0.05, 0.02);
    g.add(vai);
    const nong = new THREE.Mesh(new THREE.CylinderGeometry(0.045, 0.055, 0.45, 10), kim);
    nong.rotation.x = Math.PI / 2;
    nong.position.set(0.5 * s, -0.05, 0.3);
    g.add(nong);
  }
  const ang = new THREE.Mesh(new THREE.CylinderGeometry(0.015, 0.015, 0.35, 6), toi);
  ang.position.set(0.12, 0.5, -0.05);
  g.add(ang);
  const dau = new THREE.Mesh(new THREE.SphereGeometry(0.045, 8, 6), mat);
  dau.position.set(0.12, 0.69, -0.05);
  g.add(dau);
  const phut = new THREE.Mesh(new THREE.ConeGeometry(0.18, 0.28, 16, 1, true), toi);
  phut.position.y = -0.42;
  phut.rotation.x = Math.PI;
  g.add(phut);
  const lua = new THREE.Mesh(new THREE.ConeGeometry(0.13, 0.5, 12), new THREE.MeshBasicMaterial({color: 0x66e0ff, transparent: true, opacity: 0.75, blending: THREE.AdditiveBlending, depthWrite: false}));
  lua.position.y = -0.72;
  lua.rotation.x = Math.PI;
  g.add(lua);
  g.traverse((o) => { if (o.isMesh && o !== lua) o.castShadow = true; });
  g.userData = {than, mat, lua, kim, xanh};
  return g;
}

// ---------------------------------------------------------------- hieu ung

// mau hao quang / vet bay theo nhan vat (0 Gunner .. 9 Magenta)
const MAU_DAN = [0xffa040, 0xffd070, 0x40d8ff, 0xffe050, 0xff7a3a, 0xff5050, 0xffd060, 0xffb070, 0xd0d0d0, 0xff60e0];
// toc do bay (o/giay): chieu 1 bay thang nhanh, chieu 2 bay vong cung cham hon (server tinh trung theo dung toc do nay)
export const TOC_DAN = [28, 24];
// do bong vong cung cua chieu 2 (nem nhu luu dan, roi xuong dung diem)
export const cungDan = () => 0;   // v8h-88g: dan bay THANG (khong vong cung qua tuong)
const anhDan = new Map();
// anh dan goc -> phong to xBR 4x -> texture min (tai 1 lan, dung chung)
function texDan(nv, c) {
  const khoa = nv * 2 + c;
  let o = anhDan.get(khoa);
  if (o) return o.tex ? o : null;
  o = {tex: null, k: DAN[nv][c].k, g: DAN[nv][c].g};
  anhDan.set(khoa, o);
  const im = new Image();
  im.onload = () => {
    try {
      const w = im.width, h = im.height;
      const c1 = document.createElement('canvas');
      c1.width = w; c1.height = h;
      const g1 = c1.getContext('2d');
      g1.drawImage(im, 0, 0);
      const d = g1.getImageData(0, 0, w, h);
      const ra = xbr4x(new Uint32Array(d.data.buffer.slice(0)), w, h, {blendColors: true, scaleAlpha: true});
      const c2 = document.createElement('canvas');
      c2.width = w * 4; c2.height = h * 4;
      const kq = new ImageData(new Uint8ClampedArray(ra.buffer), w * 4, h * 4);
      for (let i = 3; i < kq.data.length; i += 4) if (kq.data[i] < 24) kq.data[i] = 0;
      c2.getContext('2d').putImageData(kq, 0, 0);
      const t = new THREE.CanvasTexture(c2);
      t.colorSpace = THREE.SRGBColorSpace;
      t.anisotropy = 4;
      o.tex = t; o.w = w; o.h = h;
    } catch (e) { /* bo qua: dung dan ve bang khoi */ }
  };
  im.src = DAN[nv][c].a;
  return null;
}
export function napDan(nv) { if (nv >= 0 && nv < 10) { texDan(nv, 0); texDan(nv, 1); } }

export class HieuUng {
  constructor(scene) {
    this.scene = scene;
    this.dan = [];
    this.no = [];
    const gDan = new THREE.CylinderGeometry(0.05, 0.02, 1.1, 6);
    gDan.rotateX(Math.PI / 2);
    this.gDan = gDan;
    this.mDanVang = new THREE.MeshBasicMaterial({color: 0xffe27a, transparent: true, opacity: 0.95, blending: THREE.AdditiveBlending, depthWrite: false});
    this.mDanDo = new THREE.MeshBasicMaterial({color: 0xff4a3a, transparent: true, opacity: 0.95, blending: THREE.AdditiveBlending, depthWrite: false});
    // hat tron mem (ve bang code)
    const c = document.createElement('canvas');
    c.width = c.height = 32;
    const g = c.getContext('2d');
    const gr = g.createRadialGradient(16, 16, 0, 16, 16, 16);
    gr.addColorStop(0, 'rgba(255,255,255,1)');
    gr.addColorStop(0.4, 'rgba(255,255,255,0.8)');
    gr.addColorStop(1, 'rgba(255,255,255,0)');
    g.fillStyle = gr;
    g.fillRect(0, 0, 32, 32);
    this.hat = new THREE.CanvasTexture(c);
    const N = 40;
    this.gNo = new THREE.BufferGeometry();
    this.gNo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(N * 3), 3));
    this.N = N;
  }

  // dan theo tung nhan vat (dung vu khi cua nhan vat Army): hinh dan + vet khoi / tia
  // 0 Gunner dan phao, 1 Miss 6 tia laser hong, 2 Electrician cau dien, 3 King Kong tang da, 4 Rocketer ten lua,
  // 5 Granos luu dan, 6 Chicky qua trung, 7 Tarzan giao go, 8 Apache ten lua xam, 9 Magenta cau phep; robot: tia do
  hinhDan(kieu, laBot, mauBot = 0) {
    const g = new THREE.Group();
    const S = (c, e = 0, r = 0.5, m = 0.2) => new THREE.MeshStandardMaterial({color: c, emissive: e, emissiveIntensity: e ? 1.2 : 0, roughness: r, metalness: m});
    const quang = (c, k) => { const sp = new THREE.Sprite(new THREE.SpriteMaterial({map: this.hat, color: c, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false})); sp.scale.set(k, k, 1); g.add(sp); return sp; };
    let vet = {mau: 0xfff0b0, co: 0.22, cong: true, nhip: 0.025, xoay: 0};
    if (laBot && mauBot) {
      // dan cua boss: cau nang luong mau rieng, to, vet day
      g.add(new THREE.Mesh(new THREE.SphereGeometry(0.2, 14, 12), new THREE.MeshBasicMaterial({color: 0xffffff})));
      quang(mauBot, 1.3);
      quang(0xffffff, 0.55);
      vet = {mau: mauBot, co: 0.42, cong: true, nhip: 0.012, tia: true};
    } else if (laBot) {
      const m = new THREE.Mesh(this.gDan, this.mDanDo); g.add(m); quang(0xff7a60, 0.42);
      vet = {mau: 0xff5a40, co: 0.2, cong: true, nhip: 0.03};
    } else if (kieu === 0) {
      const m = new THREE.Mesh(new THREE.CapsuleGeometry(0.09, 0.22, 4, 10), S(0x3a3f46, 0, 0.35, 0.8)); m.rotation.x = Math.PI / 2; g.add(m);
      quang(0xffa040, 0.45).position.z = -0.2;
      vet = {mau: 0x9a9a9a, co: 0.32, cong: false, nhip: 0.03};
    } else if (kieu === 1) {
      for (const dx of [-0.08, 0.08]) { const m = new THREE.Mesh(this.gDan, new THREE.MeshBasicMaterial({color: 0xff6ad5, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false})); m.position.x = dx; g.add(m); }
      quang(0xff9ae6, 0.5);
      vet = {mau: 0xff6ad5, co: 0.18, cong: true, nhip: 0.02};
    } else if (kieu === 2) {
      g.add(new THREE.Mesh(new THREE.SphereGeometry(0.13, 12, 10), new THREE.MeshBasicMaterial({color: 0xbff6ff})));
      quang(0x40d8ff, 0.8);
      vet = {mau: 0x40d8ff, co: 0.2, cong: true, nhip: 0.015, tia: true};
    } else if (kieu === 3) {
      const m = new THREE.Mesh(new THREE.DodecahedronGeometry(0.2, 0), S(0x7a6a58, 0, 0.95, 0)); g.add(m);
      vet = {mau: 0xa89a84, co: 0.3, cong: false, nhip: 0.04, xoay: 9};
    } else if (kieu === 4 || kieu === 8) {
      const than = kieu === 4 ? 0xd8d8d8 : 0x6c7078;
      const m = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.06, 0.42, 10), S(than, 0, 0.4, 0.5)); m.rotation.x = Math.PI / 2; g.add(m);
      const mui = new THREE.Mesh(new THREE.ConeGeometry(0.06, 0.16, 10), S(kieu === 4 ? 0xd8312a : 0x2e3238, 0, 0.4, 0.3)); mui.rotation.x = Math.PI / 2; mui.position.z = 0.29; g.add(mui);
      for (let i = 0; i < 4; i++) { const c = new THREE.Mesh(new THREE.BoxGeometry(0.02, 0.12, 0.1), S(0x2e3238)); c.position.z = -0.17; c.rotation.z = i * Math.PI / 2; c.position.x = Math.cos(i * Math.PI / 2) * 0.06; c.position.y = Math.sin(i * Math.PI / 2) * 0.06; g.add(c); }
      quang(0xffb050, 0.5).position.z = -0.3;
      vet = {mau: 0xbdbdbd, co: 0.36, cong: false, nhip: 0.018};
    } else if (kieu === 5) {
      g.add(new THREE.Mesh(new THREE.SphereGeometry(0.12, 12, 10), S(0x4c6a2e, 0, 0.6, 0.2)));
      const kh = new THREE.Mesh(new THREE.TorusGeometry(0.05, 0.015, 6, 12), S(0xc0c0c0, 0, 0.3, 0.8)); kh.position.y = 0.12; g.add(kh);
      vet = {mau: 0x8a8a8a, co: 0.22, cong: false, nhip: 0.05, xoay: 12};
    } else if (kieu === 6) {
      const m = new THREE.Mesh(new THREE.SphereGeometry(0.11, 14, 12), S(0xfff6e4, 0, 0.45, 0)); m.scale.set(1, 1.3, 1); g.add(m);
      vet = {mau: 0xfff6e4, co: 0.16, cong: true, nhip: 0.05, xoay: 14};
    } else if (kieu === 7) {
      const m = new THREE.Mesh(new THREE.CylinderGeometry(0.025, 0.025, 0.9, 6), S(0x8a5a30, 0, 0.8, 0)); m.rotation.x = Math.PI / 2; g.add(m);
      const mui = new THREE.Mesh(new THREE.ConeGeometry(0.05, 0.18, 6), S(0xcfcfcf, 0, 0.3, 0.8)); mui.rotation.x = Math.PI / 2; mui.position.z = 0.53; g.add(mui);
      vet = {mau: 0xfff0b0, co: 0.1, cong: true, nhip: 0.04};
    } else if (kieu === 9) {
      g.add(new THREE.Mesh(new THREE.SphereGeometry(0.12, 12, 10), new THREE.MeshBasicMaterial({color: 0xffc8f4})));
      quang(0xe040ff, 0.85);
      vet = {mau: 0xe060ff, co: 0.24, cong: true, nhip: 0.015, lap: true};
    } else {
      const m = new THREE.Mesh(this.gDan, this.mDanVang); g.add(m);
      quang(0xfff2b0, 0.42).position.z = 0.5;
    }
    return {g, vet};
  }

  // dan GOC cua game (sprite) - chieu 1 / chieu 2
  hinhDanGoc(kieu, chieu) {
    const o = texDan(kieu, chieu - 1);
    if (!o) return null;
    const g = new THREE.Group();
    const mau = MAU_DAN[kieu];
    const q = new THREE.Sprite(new THREE.SpriteMaterial({map: this.hat, color: mau, transparent: true, opacity: chieu === 2 ? 0.55 : 0.4, blending: THREE.AdditiveBlending, depthWrite: false}));
    const co = chieu === 2 ? 0.85 : 0.6;
    q.scale.set(co * 1.15, co * 1.15, 1);
    g.add(q);
    const sp = new THREE.Sprite(new THREE.SpriteMaterial({map: o.tex, transparent: true, alphaTest: 0.08, depthWrite: false}));
    const tl = co / Math.max(o.w, o.h) * 20;
    sp.scale.set(o.w / 20 * tl, o.h / 20 * tl, 1);
    sp.renderOrder = 3;
    g.add(sp);
    return {g, sp, o, vet: {mau, co: chieu === 2 ? 0.22 : 0.14, cong: true, nhip: chieu === 2 ? 0.03 : 0.045}};
  }

  ban(a, b, laBot, xong, kieu = -1, chieu = 1, mauBot = 0) {
    const goc = !laBot && kieu >= 0 ? this.hinhDanGoc(kieu, chieu) : null;
    const {g, vet} = goc || this.hinhDan(kieu, laBot, mauBot);
    g.position.copy(a);
    if (!goc) g.lookAt(b);
    this.scene.add(g);
    // bong dan tren mat dat -> thay ro dan bay SAT DAT ra xa (co chieu sau), khong phai bay len troi
    let bongD = null;
    if (this.nen) {
      if (!this.gBong) { this.gBong = new THREE.CircleGeometry(0.5, 14); this.gBong.rotateX(-Math.PI / 2); }
      bongD = new THREE.Mesh(this.gBong, new THREE.MeshBasicMaterial({color: 0x000000, transparent: true, opacity: 0.38, depthWrite: false}));
      bongD.scale.setScalar(chieu === 2 ? 0.55 : 0.36);
      bongD.renderOrder = 1;
      this.scene.add(bongD);
    }
    const kc = a.distanceTo(b);
    const toc = TOC_DAN[chieu === 2 ? 1 : 0];
    this.dan.push({m: g, a: a.clone(), b: b.clone(), t: 0, het: Math.max(0.05, kc / toc), xong, vet, vetLuc: 0, rieng: (kieu >= 0 && !laBot) || !!mauBot,
      goc, chieu, cung: cungDan(chieu, kc), xoay: 0, kieu, bongD});
    // loe nong
    this.chop(a, laBot ? 0xff6a40 : (kieu >= 0 ? MAU_DAN[kieu] : 0xfff0a0), chieu === 2 ? 0.55 : 0.35, chieu === 2 ? 14 : 8);
  }

  // vet bay sau dan: hat don, dung chung 1 kho (khong tao lien tuc)
  vet(p, mau, co, cong) {
    if (!this.kho) { this.kho = []; this.vetDs = []; }
    let sp = this.kho.pop();
    if (!sp) sp = new THREE.Sprite(new THREE.SpriteMaterial({map: this.hat, transparent: true, depthWrite: false}));
    sp.material.color.setHex(mau);
    sp.material.blending = cong ? THREE.AdditiveBlending : THREE.NormalBlending;
    sp.material.opacity = cong ? 0.9 : 0.55;
    sp.position.copy(p);
    sp.scale.set(co, co, 1);
    this.scene.add(sp);
    this.vetDs.push({sp, t: 0, het: cong ? 0.22 : 0.55, co, cong});
  }

  chop(p, mau, co = 0.6, n = 18) {
    const pos = new Float32Array(n * 3), vel = [];
    for (let i = 0; i < n; i++) {
      pos[i * 3] = p.x; pos[i * 3 + 1] = p.y; pos[i * 3 + 2] = p.z;
      const v = new THREE.Vector3(Math.random() - 0.5, Math.random() * 0.8, Math.random() - 0.5).normalize().multiplyScalar(2 + Math.random() * 4 * co);
      vel.push(v);
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    const m = new THREE.Points(g, new THREE.PointsMaterial({color: mau, map: this.hat, size: 0.22 + co * 0.16, transparent: true, opacity: 1, blending: THREE.AdditiveBlending, depthWrite: false}));
    this.scene.add(m);
    this.no.push({m, vel, t: 0, het: 0.45 + co * 0.4});
  }

  // bui duoi chan khi buoc (mau dat, tan cham, khong phat sang)
  bui(p) {
    if (this.no.length > 40) return;
    const n = 6, pos = new Float32Array(n * 3), vel = [];
    for (let i = 0; i < n; i++) {
      pos[i * 3] = p.x + (Math.random() - 0.5) * 0.2; pos[i * 3 + 1] = p.y; pos[i * 3 + 2] = p.z + (Math.random() - 0.5) * 0.2;
      vel.push(new THREE.Vector3((Math.random() - 0.5) * 0.9, 0.5 + Math.random() * 0.5, (Math.random() - 0.5) * 0.9));
    }
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    const m = new THREE.Points(g, new THREE.PointsMaterial({color: 0xcbbda5, map: this.hat, size: 0.3, transparent: true, opacity: 0.55, depthWrite: false}));
    this.scene.add(m);
    this.no.push({m, vel, t: 0, het: 0.5, nhe: true, mo: 0.55});
  }

  // no chieu 2: cau lua loe + vong song xung kich tren mat dat + tia lua + khoi
  noChieu2(p, mau) {
    this.chop(p, mau, 1.2, 36);
    this.chop(p, 0xfff2d0, 0.8, 14);
    this.chop(p, 0x5a5a5a, 0.55, 14);
    if (!this.dsVong) this.dsVong = [];
    const vong = new THREE.Mesh(new THREE.RingGeometry(0.55, 0.8, 40), new THREE.MeshBasicMaterial({color: mau, transparent: true, opacity: 0.9, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide}));
    vong.rotation.x = -Math.PI / 2;
    vong.position.set(p.x, p.y - 0.25, p.z);
    this.scene.add(vong);
    const cau = new THREE.Sprite(new THREE.SpriteMaterial({map: this.hat, color: mau, transparent: true, opacity: 1, blending: THREE.AdditiveBlending, depthWrite: false}));
    cau.position.copy(p);
    this.scene.add(cau);
    this.dsVong.push({vong, cau, t: 0});
    if (this.rung) this.rung(0.35);
  }

  noLon(p) {
    this.chop(p, 0xffb040, 1.4, 50);
    this.chop(p, 0xff5020, 1.0, 30);
    this.chop(p, 0x555555, 0.7, 24);
  }

  capNhat(dt) {
    for (let i = this.dan.length - 1; i >= 0; i--) {
      const d = this.dan[i];
      if (d.daVe) d.t += dt; else d.daVe = true;   // v8h-88k: khung dau tien ve dan DUNG tai dau nong (truoc day da bay 1 khung -> hien ra tren dau)
      const f = Math.min(1, d.t / d.het);
      d.m.position.lerpVectors(d.a, d.b, f);
      d.m.scale.setScalar(0.25 + 0.75 * Math.min(1, d.t / 0.12));   // v8h-88k: dan nho o dau nong roi lon dan -> thay ro dan chui ra tu nong sung
      if (d.cung) d.m.position.y += 4 * d.cung * f * (1 - f);
      if (d.bongD) d.bongD.position.set(d.m.position.x, this.nen(d.m.position.x, d.m.position.z) + 0.05, d.m.position.z);
      if (d.goc && this.cam) {
        // huong bay tren man hinh -> quay / lat anh dan goc cho dung chieu
        const sp = d.goc.sp, o = d.goc.o;
        const f2 = Math.min(1, f + 0.04);
        const p2 = new THREE.Vector3().lerpVectors(d.a, d.b, f2);
        if (d.cung) p2.y += 4 * d.cung * f2 * (1 - f2);
        const s1 = d.m.position.clone().project(this.cam), s2 = p2.project(this.cam);
        const dx = s2.x - s1.x, dy = s2.y - s1.y;
        if (o.k === 'h') { if (Math.abs(dx) + Math.abs(dy) > 1e-5) sp.material.rotation = Math.atan2(dy, dx) - o.g; }
        else if (o.k === 'x') { d.xoay += dt * (d.kieu === 7 ? 20 : (d.chieu === 2 ? 5 : 9)) * (dx < 0 ? 1 : -1); sp.material.rotation = d.xoay; }
        else if (o.k === 'l') { const sx = Math.abs(sp.scale.x); if (Math.abs(dx) > 1e-4) d.latDan = dx < 0; sp.scale.x = d.latDan ? -sx : sx; sp.material.rotation = 0; }
        else sp.material.rotation = 0;
      }
      const v = d.vet;
      if (v) {
        if (v.xoay) d.m.rotateX(v.xoay * dt);
        d.vetLuc += dt;
        while (d.vetLuc >= v.nhip) {
          d.vetLuc -= v.nhip;
          const p = d.m.position.clone();
          if (v.tia) { p.x += (Math.random() - 0.5) * 0.25; p.y += (Math.random() - 0.5) * 0.25; p.z += (Math.random() - 0.5) * 0.25; }
          this.vet(p, v.mau, v.co * (0.8 + Math.random() * 0.4), v.cong);
        }
      }
      if (f >= 1) {
        this.scene.remove(d.m);
        if (d.rieng || d.vet) d.m.traverse((o) => { if (o.isMesh && o.geometry !== this.gDan) o.geometry.dispose(); if (o.material && o.material !== this.mDanVang && o.material !== this.mDanDo) o.material.dispose(); });
        this.dan.splice(i, 1);
        if (d.bongD) { this.scene.remove(d.bongD); d.bongD.material.dispose(); }
        if (d.goc) { d.m.traverse((o) => { if (o.material) o.material.dispose(); }); }
        // chieu 2: no to hon (khoi + tia lua)
        if (d.chieu === 2) this.noChieu2(d.b, MAU_DAN[d.kieu] ?? 0xffb040);
        if (d.xong) d.xong();
      }
    }
    if (this.dsVong) {
      for (let i = this.dsVong.length - 1; i >= 0; i--) {
        const v = this.dsVong[i];
        v.t += dt;
        const f = v.t / 0.45;
        if (f >= 1) { this.scene.remove(v.vong); this.scene.remove(v.cau); v.vong.geometry.dispose(); v.vong.material.dispose(); v.cau.material.dispose(); this.dsVong.splice(i, 1); continue; }
        const k = 1 + f * 5;
        v.vong.scale.set(k, k, k);
        v.vong.material.opacity = 0.9 * (1 - f);
        const c = 1.2 + f * 2.6;
        v.cau.scale.set(c, c, 1);
        v.cau.material.opacity = Math.max(0, 1 - f * 1.6);
      }
    }
    if (this.vetDs) {
      for (let i = this.vetDs.length - 1; i >= 0; i--) {
        const q = this.vetDs[i];
        q.t += dt;
        const f = q.t / q.het;
        if (f >= 1) { this.scene.remove(q.sp); this.kho.push(q.sp); this.vetDs.splice(i, 1); continue; }
        q.sp.material.opacity = (q.cong ? 0.9 : 0.55) * (1 - f);
        const k = q.co * (q.cong ? 1 - f * 0.6 : 1 + f * 1.8);
        q.sp.scale.set(k, k, 1);
        if (!q.cong) q.sp.position.y += dt * 0.4;
      }
    }
    for (let i = this.no.length - 1; i >= 0; i--) {
      const n = this.no[i];
      n.t += dt;
      const p = n.m.geometry.attributes.position;
      for (let k = 0; k < n.vel.length; k++) {
        n.vel[k].y -= (n.nhe ? 1.2 : 9) * dt;
        p.setXYZ(k, p.getX(k) + n.vel[k].x * dt, p.getY(k) + n.vel[k].y * dt, p.getZ(k) + n.vel[k].z * dt);
      }
      p.needsUpdate = true;
      n.m.material.opacity = Math.max(0, 1 - n.t / n.het) * (n.mo || 1);
      if (n.nhe) n.m.material.size = 0.3 + n.t * 0.6;
      if (n.t >= n.het) {
        this.scene.remove(n.m);
        n.m.geometry.dispose();
        n.m.material.dispose();
        this.no.splice(i, 1);
      }
    }
  }
}
