// v8h-88: THE GIOI 3D (Army2.5.0) - ve bang GPU (Three.js) trong app APK / IPA.
// Du lieu (ban do, nguoi choi, vi tri, chat) do game gui qua cau noi TG.nhan(json); di chuyen gui nguoc lai bang dang().
import * as THREE from 'three';
import {Sky} from 'three/examples/jsm/objects/Sky.js';
import {EffectComposer} from 'three/examples/jsm/postprocessing/EffectComposer.js';
import {RenderPass} from 'three/examples/jsm/postprocessing/RenderPass.js';
import {UnrealBloomPass} from 'three/examples/jsm/postprocessing/UnrealBloomPass.js';
import {OutputPass} from 'three/examples/jsm/postprocessing/OutputPass.js';
import {ShaderPass} from 'three/examples/jsm/postprocessing/ShaderPass.js';
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js';
import * as V from './vanxu.js';
import {taoNhaVao, NHA_W, NHA_D, NHA_H, CUA_R, CUA_C, NEN} from './nha.js';
import {xbr4x} from 'xbr-js';
import {taoRobot, HieuUng, TOC_DAN, napDan, cungDan} from './chien.js';
import {DAN} from './dan_goc.js';
import {QUAI, LOAI_QUAI, MAU_QUAI} from './quai_goc.js';
import {MoiTruong} from './moitruong.js';
import {taoBoss3D, BOSS_3D} from './boss3d.js';
import {taoSung, DAI_NONG} from './sung.js';
import {taoLinh} from './linh.js';

const MAX = 40; // 0..29 nguoi choi, 30..39 robot
const O_NUOC = 0, O_CAT = 1, O_CO = 2, O_DUONG = 3, O_DA = 4, O_NUI = 5;

// ============================================================ cau noi voi game
function dang(o) {
  const s = JSON.stringify(o);
  try {
    if (window.TgNat && window.TgNat.post) { window.TgNat.post(s); return; }
    if (window.webkit && window.webkit.messageHandlers && window.webkit.messageHandlers.tg) { window.webkit.messageHandlers.tg.postMessage(s); return; }
    if (window.chrome && window.chrome.webview) { window.chrome.webview.postMessage(s); return; }
    if (window.TG_THU) window.TG_THU(o);
  } catch (e) { /* bo qua */ }
}

// ============================================================ trang thai
const st = {
  map: null, toi: -1, tenKhu: '', mic: false, loa: true, micBat: true, mucMic: 0,
  ng: [], phim: 0, chat: [], ganVat: -1,
  kieu: 0, banGiu: false, banLuc: -9, ngam: -1, chetLuc: -1,
};
for (let i = 0; i < MAX; i++) st.ng.push(null);

// ============================================================ renderer, canh
const khung = document.getElementById('khung');
const renderer = new THREE.WebGLRenderer({canvas: khung, antialias: true, powerPreference: 'high-performance'});
const DPR_MAX = Math.min(window.devicePixelRatio || 1, 2);
let DPR = DPR_MAX;
renderer.setPixelRatio(DPR);
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 0.8;
renderer.outputColorSpace = THREE.SRGBColorSpace;

const scene = new THREE.Scene();
const camera = new THREE.PerspectiveCamera(50, window.innerWidth / window.innerHeight, 0.1, 600);
const MAU_CHAN_TROI = new THREE.Color(0xbcd6e6);
scene.fog = new THREE.Fog(MAU_CHAN_TROI, 38, 150);

// troi + mat troi
const sky = new Sky();
sky.scale.setScalar(4000);
const su = sky.material.uniforms;
su.turbidity.value = 5.5;
su.rayleigh.value = 1.4;
su.mieCoefficient.value = 0.004;
su.mieDirectionalG.value = 0.82;
const sun = new THREE.Vector3();
const phi = THREE.MathUtils.degToRad(90 - 36), theta = THREE.MathUtils.degToRad(215);
sun.setFromSphericalCoords(1, phi, theta);
su.sunPosition.value.copy(sun);
scene.add(sky);

// moi truong cho vat lieu PBR (phan chieu troi)
const pmrem = new THREE.PMREMGenerator(renderer);
const troiRieng = new THREE.Scene();
const sky2 = new Sky();
sky2.scale.setScalar(4000);
Object.assign(sky2.material.uniforms.turbidity, {value: 5.5});
sky2.material.uniforms.sunPosition.value.copy(sun);
troiRieng.add(sky2);
scene.environment = pmrem.fromScene(troiRieng, 0.02).texture;
scene.environmentIntensity = 0.75;

const hemi = new THREE.HemisphereLight(0xd8ecff, 0x7a8a4a, 0.85);
scene.add(hemi);
const nang = new THREE.DirectionalLight(0xffe9c0, 3.6);
nang.position.copy(sun).multiplyScalar(60);
nang.castShadow = true;
nang.shadow.mapSize.set(2048, 2048);
const SC = 20;
Object.assign(nang.shadow.camera, {left: -SC, right: SC, top: SC, bottom: -SC, near: 1, far: 160});
nang.shadow.bias = -0.0004;
nang.shadow.normalBias = 0.03;
scene.add(nang);
scene.add(nang.target);
// 1 den am duy nhat: dat vao nha nguoi choi dang o (de khong nang may)
const denNha = new THREE.PointLight(0xffb060, 0, 7, 1.6);
scene.add(denNha);

// may tren troi (2 lop troi cham) + dao xa
let mayLop = [];
function taoMay(m0) {
  const cx = m0 ? m0.w / 2 : 32, cz = m0 ? m0.h / 2 : 32;
  const vx = taoVan();
  for (let i = 0; i < 2; i++) {
    const t = vx.may.clone();
    t.needsUpdate = true;
    t.repeat.set(2.5 + i, 2.5 + i);
    const m = new THREE.Mesh(new THREE.PlaneGeometry(1400, 1400), new THREE.MeshBasicMaterial({map: t, transparent: true, opacity: i ? 0.55 : 0.8, depthWrite: false, fog: false, side: THREE.DoubleSide}));
    m.rotation.x = Math.PI / 2;
    m.position.set(cx, 95 + i * 25, cz);
    m.renderOrder = -1;
    scene.add(m);
    mayLop.push(m);
  }
  const rd = V.rng(9);
  for (let i = 0; i < 7; i++) {
    const g = new THREE.IcosahedronGeometry(1, 4);
    const p = g.attributes.position;
    const col = new Float32Array(p.count * 3);
    for (let k = 0; k < p.count; k++) {
      const v = new THREE.Vector3(p.getX(k), p.getY(k), p.getZ(k));
      const n = 1 + Math.sin(v.x * 4 + i) * 0.12 + Math.cos(v.z * 5 + i * 2) * 0.1;
      v.multiplyScalar(n);
      if (v.y < 0) v.y *= 0.1;
      p.setXYZ(k, v.x, v.y, v.z);
      const cao = v.y;
      const c = cao > 0.55 ? [0.55, 0.55, 0.5] : (cao > 0.08 ? [0.28, 0.42, 0.22] : [0.72, 0.66, 0.48]);
      col[k * 3] = c[0]; col[k * 3 + 1] = c[1]; col[k * 3 + 2] = c[2];
    }
    g.setAttribute('color', new THREE.BufferAttribute(col, 3));
    g.computeVertexNormals();
    const m = new THREE.Mesh(g, new THREE.MeshStandardMaterial({vertexColors: true, roughness: 0.95}));
    const a = i / 7 * Math.PI * 2 + rd() * 0.5, r = 170 + rd() * 110;
    m.position.set(cx + Math.cos(a) * r, -0.5, cz + Math.sin(a) * r);
    m.scale.set(30 + rd() * 40, 12 + rd() * 22, 25 + rd() * 35);
    scene.add(m);
  }
}

// hau ky: bloom nhe
// khung ve co khu rang cua (MSAA) cho hau ky
const rtMsaa = new THREE.WebGLRenderTarget(window.innerWidth * DPR, window.innerHeight * DPR, {type: THREE.HalfFloatType, samples: renderer.capabilities.isWebGL2 ? 4 : 0});
const composer = new EffectComposer(renderer, rtMsaa);
composer.addPass(new RenderPass(scene, camera));
const bloom = new UnrealBloomPass(new THREE.Vector2(window.innerWidth / 2, window.innerHeight / 2), 0.28, 0.5, 0.9);
composer.addPass(bloom);
composer.addPass(new OutputPass());
// v8h-88g: chinh mau cuoi - mau tuoi hon, tuong phan mem, bong am / sang lanh nhe, toi 4 goc
composer.addPass(new ShaderPass({
  uniforms: {tDiffuse: {value: null}},
  vertexShader: 'varying vec2 vUv; void main() { vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }',
  fragmentShader: `uniform sampler2D tDiffuse; varying vec2 vUv;
    void main() {
      vec3 c = texture2D(tDiffuse, vUv).rgb;
      float l = dot(c, vec3(0.299, 0.587, 0.114));
      c = mix(vec3(l), c, 1.28);                                  // do tuoi
      c = mix(c, c * c * (3.0 - 2.0 * c), 0.35);                  // tuong phan chu S
      c += vec3(0.035, 0.012, -0.02) * (1.0 - l);                 // bong am
      c += vec3(-0.01, 0.0, 0.02) * l;                            // vung sang lanh nhe
      vec2 d = vUv - 0.5;
      c *= 1.0 - dot(d, d) * 0.55;                                // toi goc
      gl_FragColor = vec4(clamp(c, 0.0, 1.0), 1.0);
    }`,
}));

// gio (cay co dung dua)
const GIO = {thoi: {value: 0}};

// ============================================================ van be mat
let VX = null;
function taoVan() {
  if (VX) return VX;
  VX = {
    co: V.vanCo(), dat: V.vanDat(), cat: V.vanCat(), da: V.vanDa(), daLat: V.vanDaLat(), vo: V.vanVo(),
    la: V.vanLa(256, [[40, 88, 28], [96, 150, 54]], 91), la2: V.vanLa(256, [[58, 98, 26], [150, 170, 60]], 93),
    kim: V.vanLa(256, [[24, 64, 34], [58, 112, 60]], 95, true), ngoi: V.vanNgoi(), tuong: V.vanTuong(), go: V.vanGo(),
    nuoc: V.vanNuocPhapTuyen(), coLa: V.vanCoLa(), bong: V.vanBong(), tham: V.vanTham(), daCot: V.vanDa(256, 67, 1.15),
    san: V.vanSan(), giay: V.vanGiay(), thamTrai: V.vanThamTrai(), hoa: V.vanHoa(), may: V.vanMay(), kimLoai: V.vanKimLoai(),
    lua: (() => {
      const c = document.createElement('canvas');
      c.width = c.height = 64;
      const g = c.getContext('2d');
      const grd = g.createRadialGradient(32, 40, 2, 32, 40, 30);
      grd.addColorStop(0, 'rgba(255,240,180,1)');
      grd.addColorStop(0.4, 'rgba(255,150,40,0.9)');
      grd.addColorStop(1, 'rgba(255,60,0,0)');
      g.fillStyle = grd;
      g.fillRect(0, 0, 64, 64);
      const t = new THREE.CanvasTexture(c);
      t.colorSpace = THREE.SRGBColorSpace;
      return t;
    })(),
  };
  return VX;
}

// ============================================================ dia hinh
const CHIA = 2; // dinh / o
let diaHinh = null, nuocMat = null, caoLuoi = null, LW = 0, LH = 0;

function caoDinh(m, x, z) {
  x = Math.max(0, Math.min(m.w, x));
  z = Math.max(0, Math.min(m.h, z));
  return m.cao[z * (m.w + 1) + x] / 4;
}

function loaiO(m, x, z) {
  if (x < 0 || z < 0 || x >= m.w || z >= m.h) return O_NUOC;
  return m.loai[z * m.w + x];
}

function nhieu2(x, z) {
  return Math.sin(x * 1.7 + Math.sin(z * 0.9)) * 0.5 + Math.sin(z * 2.3 + Math.sin(x * 1.3) * 1.5) * 0.5;
}

// do cao min (luoi CHIA) - dung chung cho ve va di chuyen
// mat dat de dung: dat, hoac san nha / nen da / bac cua neu dang o tren
function nenTai(x, z) {
  let y = caoMin(x, z);
  for (const h of nhaDs) {
    const dx = x - h.x, dz = z - h.z;
    if (dx * dx + dz * dz > 40) continue;
    const lx = (dx * h.cs + dz * h.sn) / h.s, lz = (-dx * h.sn + dz * h.cs) / h.s;
    if (Math.abs(lx) < NHA_W / 2 + 0.2 && Math.abs(lz) < NHA_D / 2 + 0.2) y = Math.max(y, h.y + (NEN + 0.01) * h.s);
    else if (Math.abs(lx) < 0.75 && lz >= NHA_D / 2 + 0.2 && lz < NHA_D / 2 + 0.6) y = Math.max(y, h.y + NEN * 0.6 * h.s);
    else if (Math.abs(lx) < 0.75 && lz >= NHA_D / 2 + 0.6 && lz < NHA_D / 2 + 0.95) y = Math.max(y, h.y + NEN * 0.2 * h.s);
  }
  return y;
}

function caoMin(x, z) {
  if (!caoLuoi) return 0;
  const fx = x * CHIA, fz = z * CHIA;
  let ix = Math.floor(fx), iz = Math.floor(fz);
  ix = Math.max(0, Math.min(LW - 2, ix));
  iz = Math.max(0, Math.min(LH - 2, iz));
  const tx = Math.min(1, Math.max(0, fx - ix)), tz = Math.min(1, Math.max(0, fz - iz));
  const a = caoLuoi[iz * LW + ix], b = caoLuoi[iz * LW + ix + 1], c = caoLuoi[(iz + 1) * LW + ix], d = caoLuoi[(iz + 1) * LW + ix + 1];
  // 2 tam giac nhu luoi ve
  if (tx + tz <= 1) return a + (b - a) * tx + (c - a) * tz;
  return d + (c - d) * (1 - tx) + (b - d) * (1 - tz);
}

function taoDiaHinh(m) {
  const vx = taoVan();
  LW = m.w * CHIA + 1;
  LH = m.h * CHIA + 1;
  caoLuoi = new Float32Array(LW * LH);
  const pos = new Float32Array(LW * LH * 3), w1 = new Float32Array(LW * LH * 4), w2 = new Float32Array(LW * LH), uv = new Float32Array(LW * LH * 2);
  for (let j = 0; j < LH; j++) {
    for (let i = 0; i < LW; i++) {
      const x = i / CHIA, z = j / CHIA;
      // noi suy bac 2 (muot) tu dinh goc
      const x0 = Math.floor(x), z0 = Math.floor(z), fx = x - x0, fz = z - z0;
      let h = 0, tong = 0;
      for (let dz = -1; dz <= 2; dz++) for (let dx = -1; dx <= 2; dx++) {
        const wx = Math.max(0, 1 - Math.abs(dx - fx) / 1.5), wz = Math.max(0, 1 - Math.abs(dz - fz) / 1.5);
        const w = wx * wz;
        h += caoDinh(m, x0 + dx, z0 + dz) * w;
        tong += w;
      }
      h /= tong;
      // loai o xung quanh -> trong so van
      const k = j * LW + i;
      let g = 0, d = 0, s = 0, r = 0, c = 0, n = 0;
      for (const oz of [-0.45, 0.45]) for (const ox of [-0.45, 0.45]) {
        const t = loaiO(m, Math.floor(x + ox), Math.floor(z + oz));
        n++;
        if (t === O_CO) g++; else if (t === O_DUONG) d++; else if (t === O_CAT || t === O_NUOC) s++; else if (t === O_NUI) r++; else if (t === O_DA) c++;
      }
      const tuNhien = c === 0 && d === 0;
      if (tuNhien) h += nhieu2(x, z) * 0.12 + nhieu2(x * 2.7, z * 2.7) * 0.05;
      caoLuoi[k] = h;
      pos[k * 3] = x;
      pos[k * 3 + 1] = h;
      pos[k * 3 + 2] = z;
      uv[k * 2] = x;
      uv[k * 2 + 1] = z;
      w1[k * 4] = g / n;
      w1[k * 4 + 1] = d / n;
      w1[k * 4 + 2] = s / n;
      w1[k * 4 + 3] = r / n;
      w2[k] = c / n;
    }
  }
  // doc -> da; gan nuoc -> cat
  const nuoc = m.nuoc / 4;
  for (let j = 1; j < LH - 1; j++) for (let i = 1; i < LW - 1; i++) {
    const k = j * LW + i;
    const dx = caoLuoi[k + 1] - caoLuoi[k - 1], dz = caoLuoi[k + LW] - caoLuoi[k - LW];
    const doc = Math.hypot(dx, dz) * CHIA / 2;
    const tDa = Math.min(1, Math.max(0, (doc - 0.55) * 2.2));
    if (tDa > 0 && w2[k] === 0) {
      for (let q = 0; q < 4; q++) w1[k * 4 + q] *= (1 - tDa);
      w1[k * 4 + 3] += tDa;
    }
    const tCat = Math.min(1, Math.max(0, 1 - (caoLuoi[k] - nuoc) / 0.6));
    if (tCat > 0 && w2[k] === 0 && w1[k * 4 + 1] < 0.5) {
      for (let q = 0; q < 4; q++) w1[k * 4 + q] *= (1 - tCat);
      w1[k * 4 + 2] += tCat;
    }
  }
  // bong ram (AO) quanh chan nha, cay, da, dai phun nuoc - nuong san vao dinh
  const ao = new Float32Array(LW * LH).fill(1);
  for (const v of m.vat) {
    const [l, x16, z16, , to] = v;
    const vx0 = x16 / 16, vz0 = z16 / 16, s0 = to / 10;
    let r, manh;
    if (l === 3) { r = 3.4 * s0; manh = 0.45; } else if (l === 1 || l === 2) { r = 1.6 * s0; manh = 0.42; } else if (l === 4) { r = 0.9 * s0; manh = 0.35; } else if (l === 8) { r = 2.6; manh = 0.3; } else if (l === 6) { r = 1.8; manh = 0.35; } else continue;
    const i0 = Math.max(0, Math.floor((vx0 - r) * CHIA)), i1 = Math.min(LW - 1, Math.ceil((vx0 + r) * CHIA));
    const j0 = Math.max(0, Math.floor((vz0 - r) * CHIA)), j1 = Math.min(LH - 1, Math.ceil((vz0 + r) * CHIA));
    for (let j = j0; j <= j1; j++) for (let i = i0; i <= i1; i++) {
      const d = Math.hypot(i / CHIA - vx0, j / CHIA - vz0) / r;
      if (d < 1) ao[j * LW + i] *= 1 - manh * (1 - d) * (1 - d);
    }
  }
  const idx = [];
  for (let j = 0; j < LH - 1; j++) for (let i = 0; i < LW - 1; i++) {
    const a = j * LW + i, b = a + 1, c = a + LW, d = c + 1;
    idx.push(a, c, b, b, c, d);
  }
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
  geo.setAttribute('uv', new THREE.BufferAttribute(uv, 2));
  geo.setAttribute('aW1', new THREE.BufferAttribute(w1, 4));
  geo.setAttribute('aW2', new THREE.BufferAttribute(w2, 1));
  geo.setAttribute('aAO', new THREE.BufferAttribute(ao, 1));
  geo.setIndex(idx);
  geo.computeVertexNormals();
  const mat = new THREE.MeshStandardMaterial({roughness: 0.95, metalness: 0, map: vx.co.map, normalMap: vx.co.normal});
  mat.normalScale.set(0.8, 0.8);
  mat.onBeforeCompile = (sh) => {
    sh.uniforms.tDat = {value: vx.dat.map};
    sh.uniforms.tCat = {value: vx.cat.map};
    sh.uniforms.tDa = {value: vx.da.map};
    sh.uniforms.tLat = {value: vx.daLat.map};
    sh.uniforms.nDat = {value: vx.dat.normal};
    sh.uniforms.nLat = {value: vx.daLat.normal};
    sh.uniforms.nDa = {value: vx.da.normal};
    sh.vertexShader = sh.vertexShader
      .replace('#include <common>', '#include <common>\nattribute vec4 aW1; attribute float aW2; attribute float aAO; varying vec4 vW1; varying float vW2; varying vec2 vXZ; varying float vAO;')
      .replace('#include <uv_vertex>', '#include <uv_vertex>\nvW1 = aW1; vW2 = aW2; vXZ = position.xz; vAO = aAO;');
    sh.fragmentShader = sh.fragmentShader
      .replace('#include <common>', '#include <common>\nuniform sampler2D tDat, tCat, tDa, tLat, nDat, nLat, nDa; varying vec4 vW1; varying float vW2; varying vec2 vXZ; varying float vAO;')
      .replace('#include <map_fragment>', `
        vec2 uvA = vXZ * 0.45; vec2 uvB = vXZ * 0.13;
        vec3 cCo = mix(texture2D(map, uvA).rgb, texture2D(map, uvB).rgb, 0.45);
        vec3 cDat = texture2D(tDat, uvA).rgb;
        vec3 cCat = texture2D(tCat, uvA * 0.8).rgb;
        vec3 cDa = mix(texture2D(tDa, uvA * 0.6).rgb, texture2D(tDa, uvB).rgb, 0.4);
        vec3 cLat = texture2D(tLat, vXZ * 0.33).rgb;
        float tong = vW1.x + vW1.y + vW1.z + vW1.w + vW2 + 1e-4;
        vec3 mau = (cCo * vW1.x + cDat * vW1.y + cCat * vW1.z + cDa * vW1.w + cLat * vW2) / tong;
        // bien mau theo vung lon cho tu nhien
        float bienM = texture2D(tDa, vXZ * 0.021).r;
        mau *= mix(0.86, 1.12, bienM);
        diffuseColor.rgb *= mau * vAO;
      `)
      .replace('#include <normal_fragment_maps>', `
        vec3 nCo = texture2D(normalMap, vXZ * 0.45).xyz * 2.0 - 1.0;
        vec3 nD = texture2D(nDat, vXZ * 0.45).xyz * 2.0 - 1.0;
        vec3 nL = texture2D(nLat, vXZ * 0.33).xyz * 2.0 - 1.0;
        vec3 nR = texture2D(nDa, vXZ * 0.27).xyz * 2.0 - 1.0;
        float tg = vW1.x + vW1.y + vW1.z + vW1.w + vW2 + 1e-4;
        vec3 mapN = normalize((nCo * (vW1.x + vW1.z) + nD * vW1.y + nR * vW1.w + nL * vW2 * 1.6) / tg);
        mapN.xy *= normalScale;
        normal = normalize( tbn * mapN );
      `);
  };
  diaHinh = new THREE.Mesh(geo, mat);
  diaHinh.receiveShadow = true;
  scene.add(diaHinh);

  // nuoc: phan chieu troi (moi truong), song 2 lop, nong o bo -> trong + bot trang (khong ve lai canh -> nhe may)
  const D8 = new Uint8Array(LW * LH * 4);
  for (let k = 0; k < LW * LH; k++) {
    const v = Math.max(0, Math.min(255, Math.round((caoLuoi[k] + 5) / 40 * 255)));
    D8[k * 4] = v; D8[k * 4 + 1] = v; D8[k * 4 + 2] = v; D8[k * 4 + 3] = 255;
  }
  const caoTex = new THREE.DataTexture(D8, LW, LH, THREE.RGBAFormat);
  caoTex.magFilter = THREE.LinearFilter;
  caoTex.minFilter = THREE.LinearFilter;
  caoTex.needsUpdate = true;
  const mn = new THREE.MeshStandardMaterial({color: 0xffffff, roughness: 0.04, metalness: 0.0, transparent: true, normalMap: vx.nuoc, envMapIntensity: 1.25});
  mn.onBeforeCompile = (sh) => {
    sh.uniforms.uT = GIO.thoi;
    sh.uniforms.tCao = {value: caoTex};
    sh.uniforms.uMuc = {value: nuoc};
    sh.uniforms.uMap = {value: new THREE.Vector2(m.w, m.h)};
    sh.vertexShader = sh.vertexShader
      .replace('#include <common>', '#include <common>\nvarying vec3 vWp;')
      .replace('#include <worldpos_vertex>', '#include <worldpos_vertex>\nvWp = (modelMatrix * vec4(transformed, 1.0)).xyz;');
    sh.fragmentShader = sh.fragmentShader
      .replace('#include <common>', `#include <common>
        uniform float uT; uniform sampler2D tCao; uniform float uMuc; uniform vec2 uMap; varying vec3 vWp;
        float caoDat(vec2 xz) { vec2 q = xz / uMap; if (q.x < 0.0 || q.y < 0.0 || q.x > 1.0 || q.y > 1.0) return -5.0; return texture2D(tCao, q).r * 40.0 - 5.0; }`)
      .replace('#include <map_fragment>', `
        float sau = uMuc - caoDat(vWp.xz);
        vec3 cNong = vec3(0.30, 0.66, 0.64), cSau = vec3(0.02, 0.17, 0.27);
        vec3 cn = mix(cNong, cSau, smoothstep(0.0, 3.0, sau));
        float bot = smoothstep(0.42, 0.0, sau) * (0.6 + 0.4 * sin(sau * 34.0 - uT * 2.6 + vWp.x * 0.9 + vWp.z * 0.6));
        cn = mix(cn, vec3(0.96), clamp(bot, 0.0, 1.0) * 0.85);
        diffuseColor.rgb = cn;
        diffuseColor.a = clamp(smoothstep(0.0, 1.1, sau) * 0.72 + 0.26 + bot * 0.4, 0.0, 0.96);
      `)
      .replace('#include <normal_fragment_maps>', `
        vec3 n1 = texture2D(normalMap, vWp.xz * 0.06 + vec2(uT * 0.011, uT * 0.007)).xyz * 2.0 - 1.0;
        vec3 n2 = texture2D(normalMap, vWp.xz * 0.13 - vec2(uT * 0.008, -uT * 0.012)).xyz * 2.0 - 1.0;
        vec3 mapN = normalize(vec3(n1.xy + n2.xy, n1.z * n2.z));
        mapN.xy *= 0.55;
        normal = normalize(tbn * mapN);
      `);
  };
  nuocMat = new THREE.Mesh(new THREE.PlaneGeometry(700, 700), mn);
  nuocMat.rotation.x = -Math.PI / 2;
  nuocMat.position.set(m.w / 2, nuoc, m.h / 2);
  nuocMat.renderOrder = 1;
  scene.add(nuocMat);
  if (!mayLop.length) taoMay(m);
}

// ============================================================ do vat 3D
const NHOM = new THREE.Group();
scene.add(NHOM);
const nhan3d = []; // {pos, ten, loai, i}
const dongVat = []; // vat co hoat canh
const vaCham = []; // {x, z, r} | {x, z, hx, hz, cs, sn} | {x, z, nha}
const nhaDs = []; // nha vao duoc

function vatLieu(o) {
  return new THREE.MeshStandardMaterial(Object.assign({roughness: 0.85, metalness: 0}, o));
}

// la cay dung dua theo gio
// vat sat camera (tan la, than cay, bui) mo dan bang cham ro -> khong che mat nhan vat
const MO_GAN = `
  float dCamG = length(vViewPosition);
  if (dCamG < 4.2) {
    // sat camera: an han; 2,6 - 4,2: mo dan theo luoi Bayer 4x4 (deu, khong lam nhieu)
    if (dCamG < 2.6) discard;
    float kG = (dCamG - 2.6) / 1.6;
    vec2 qG = mod(floor(gl_FragCoord.xy), 4.0);
    int iG = int(qG.x) + int(qG.y) * 4;
    float bG = 0.0;
    if (iG == 0) bG = 0.0; else if (iG == 1) bG = 8.0; else if (iG == 2) bG = 2.0; else if (iG == 3) bG = 10.0;
    else if (iG == 4) bG = 12.0; else if (iG == 5) bG = 4.0; else if (iG == 6) bG = 14.0; else if (iG == 7) bG = 6.0;
    else if (iG == 8) bG = 3.0; else if (iG == 9) bG = 11.0; else if (iG == 10) bG = 1.0; else if (iG == 11) bG = 9.0;
    else if (iG == 12) bG = 15.0; else if (iG == 13) bG = 7.0; else if (iG == 14) bG = 13.0; else bG = 5.0;
    if ((bG + 0.5) / 16.0 > kG) discard;
  }`;
function moGan(mat) {
  const cu = mat.onBeforeCompile;
  mat.onBeforeCompile = (sh, r) => {
    if (cu) cu(sh, r);
    sh.fragmentShader = sh.fragmentShader.replace('#include <clipping_planes_fragment>', '#include <clipping_planes_fragment>' + MO_GAN);
  };
  const khoaCu = mat.customProgramCacheKey.bind(mat);
  mat.customProgramCacheKey = () => 'moGan|' + khoaCu();
  return mat;
}

function gioCho(mat, manh = 0.08, xa = false) {
  mat.onBeforeCompile = (sh) => {
    sh.uniforms.uGio = GIO.thoi;
    sh.vertexShader = sh.vertexShader
      .replace('#include <common>', '#include <common>\nuniform float uGio;')
      .replace('#include <begin_vertex>', `#include <begin_vertex>
        #ifdef USE_INSTANCING
          vec4 gocI = instanceMatrix * vec4(0.0, 0.0, 0.0, 1.0);
        #else
          vec4 gocI = vec4(0.0);
        #endif
        float hs = max(0.0, position.y);
        float pha = gocI.x * 0.7 + gocI.z * 0.9;
        transformed.x += sin(uGio * 1.6 + pha + position.y * 0.8) * ${manh.toFixed(3)} * hs;
        transformed.z += cos(uGio * 1.3 + pha * 1.3) * ${(manh * 0.7).toFixed(3)} * hs;
        ${xa ? 'vec4 wq = modelMatrix * gocI; transformed *= smoothstep(34.0, 22.0, distance(wq.xz, cameraPosition.xz));' : ''}`);
  };
  // moi muc gio rieng 1 chuong trinh (khong dung chung shader sai bien do)
  mat.customProgramCacheKey = () => 'gio|' + manh.toFixed(3) + '|' + (xa ? 1 : 0);
  return mat;
}

// the la: nhieu mat phang nho xoay ngau nhien quanh 1 tam (phap tuyen huong ra ngoai -> sang nhu tan cay that)
function tanLa(cx, cy, cz, r, n, seed, dt = 0.62) {
  const rd = V.rng(seed);
  const geos = [];
  for (let i = 0; i < n; i++) {
    const p = new THREE.PlaneGeometry(dt * r, dt * r);
    const u = rd() * 2 - 1, t = rd() * Math.PI * 2, rr = Math.cbrt(rd()) * r;
    const sx = Math.sqrt(1 - u * u) * Math.cos(t), sz = Math.sqrt(1 - u * u) * Math.sin(t);
    p.rotateX(rd() * Math.PI);
    p.rotateY(rd() * Math.PI * 2);
    p.rotateZ(rd() * Math.PI);
    p.translate(cx + sx * rr, cy + u * rr * 0.8, cz + sz * rr);
    // phap tuyen hinh cau
    const pos = p.attributes.position, nor = p.attributes.normal;
    for (let k = 0; k < pos.count; k++) {
      const v = new THREE.Vector3(pos.getX(k) - cx, (pos.getY(k) - cy) * 1.2, pos.getZ(k) - cz).normalize();
      nor.setXYZ(k, v.x, v.y, v.z);
    }
    geos.push(p);
  }
  return mergeGeometries(geos);
}

let MAU = null;
function mauVat() {
  if (MAU) return MAU;
  const vx = taoVan();
  const geoVo = (h, r0, r1) => { const g = new THREE.CylinderGeometry(r1, r0, h, 7, 3); g.translate(0, h / 2, 0); return g; };
  MAU = {};
  // cay tron 3 kieu
  MAU.cay = [0, 1, 2].map((k) => {
    const vo = geoVo(1.6 + k * 0.3, 0.17, 0.1);
    const la = mergeGeometries([tanLa(0, 2.2 + k * 0.3, 0, 1.05 + k * 0.1, 46, 11 + k), tanLa(0.35, 2.8 + k * 0.3, 0.2, 0.7, 26, 21 + k), tanLa(-0.4, 2.5 + k * 0.3, -0.25, 0.75, 26, 31 + k)]);
    return {vo, la};
  });
  MAU.matVo = moGan(vatLieu({map: vx.vo.map, normalMap: vx.vo.normal, roughness: 0.95}));
  MAU.matLa = moGan(gioCho(vatLieu({map: vx.la, alphaTest: 0.45, side: THREE.DoubleSide, roughness: 0.8}), 0.05));
  MAU.matLa2 = moGan(gioCho(vatLieu({map: vx.la2, alphaTest: 0.45, side: THREE.DoubleSide, roughness: 0.8}), 0.05));
  // thong: tang la hinh non
  {
    const vo = geoVo(2.4, 0.14, 0.06);
    const geos = [];
    for (let t = 0; t < 5; t++) {
      const y = 0.9 + t * 0.55, r = 1.25 - t * 0.22;
      geos.push(tanLa(0, y, 0, r, 22 - t * 2, 41 + t, 0.75));
    }
    MAU.thong = {vo, la: mergeGeometries(geos)};
    MAU.matKim = moGan(gioCho(vatLieu({map: vx.kim, alphaTest: 0.4, side: THREE.DoubleSide, roughness: 0.85}), 0.035));
  }
  // da
  MAU.da = [0, 1, 2].map((k) => {
    const g = new THREE.IcosahedronGeometry(0.55, 2);
    const p = g.attributes.position;
    const rd = V.rng(51 + k);
    for (let i = 0; i < p.count; i++) {
      const v = new THREE.Vector3(p.getX(i), p.getY(i), p.getZ(i));
      const n = 0.75 + Math.sin(v.x * 5 + k) * 0.1 + Math.cos(v.z * 6) * 0.08 + rd() * 0.1;
      v.multiplyScalar(n);
      v.y *= 0.62;
      p.setXYZ(i, v.x, v.y + 0.12, v.z);
    }
    g.computeVertexNormals();
    return g;
  });
  MAU.matDa = vatLieu({map: vx.da.map, normalMap: vx.da.normal, roughness: 0.9});
  // bui
  MAU.bui = tanLa(0, 0.45, 0, 0.55, 22, 61, 0.7);
  // co
  {
    const geos = [];
    for (let i = 0; i < 3; i++) {
      const p = new THREE.PlaneGeometry(0.55, 0.42);
      p.translate(0, 0.21, 0);
      p.rotateY(i * Math.PI / 3);
      geos.push(p);
    }
    MAU.co = mergeGeometries(geos);
    const n = MAU.co.attributes.normal;
    for (let i = 0; i < n.count; i++) n.setXYZ(i, 0, 1, 0);
    MAU.matCo = moGan(gioCho(vatLieu({map: vx.coLa, alphaTest: 0.5, side: THREE.DoubleSide, roughness: 0.9}), 0.22, true));
    MAU.matHoa = moGan(gioCho(vatLieu({map: vx.hoa, alphaTest: 0.5, side: THREE.DoubleSide, roughness: 0.8}), 0.18, true));
  }
  // noi that + do trang tri
  MAU.matSan = vatLieu({map: vx.san.map, normalMap: vx.san.normal, roughness: 0.7});
  MAU.matTham = vatLieu({map: vx.thamTrai, roughness: 0.95});
  MAU.matGiay = vatLieu({map: vx.giay, roughness: 0.9});
  MAU.matVang = vatLieu({color: 0xd9a441, roughness: 0.3, metalness: 0.9});
  MAU.matNem = vatLieu({color: 0xeeeae0, roughness: 0.95});
  MAU.matChan = vatLieu({color: 0xa83232, roughness: 0.9});
  MAU.matSach1 = vatLieu({color: 0x7a2a2a, roughness: 0.8});
  MAU.matSach2 = vatLieu({color: 0x2a4a7a, roughness: 0.8});
  MAU.matSach3 = vatLieu({color: 0x2f6a3a, roughness: 0.8});
  MAU.matDen0 = vatLieu({color: 0x140c08, roughness: 1});
  MAU.matLua = new THREE.MeshBasicMaterial({map: vx.lua, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, side: THREE.DoubleSide});
  MAU.matSatTo = vatLieu({color: 0x3a3a3a, roughness: 0.5, metalness: 0.7});
  MAU.matTuong = vatLieu({map: vx.tuong.map, normalMap: vx.tuong.normal, roughness: 0.92});
  MAU.matNgoi = vatLieu({map: vx.ngoi.map, normalMap: vx.ngoi.normal, roughness: 0.8});
  MAU.matGo = vatLieu({map: vx.go.map, normalMap: vx.go.normal, roughness: 0.8});
  MAU.matGoToi = vatLieu({color: 0x3a2618, roughness: 0.8});
  MAU.matDaCot = vatLieu({map: vx.daCot.map, normalMap: vx.daCot.normal, roughness: 0.88});
  MAU.matKinh = vatLieu({color: 0x9fd0ef, roughness: 0.08, metalness: 0.2, emissive: 0x1a2a38, emissiveIntensity: 0.4});
  MAU.matSat = vatLieu({color: 0x2a2a2c, roughness: 0.45, metalness: 0.8});
  MAU.matDen = vatLieu({color: 0xfff0b0, emissive: 0xffd27a, emissiveIntensity: 2.2});
  MAU.matNgoi2 = MAU.matNgoi.clone();
  MAU.matNgoi2.side = THREE.DoubleSide;
  MAU.matTuong2 = MAU.matTuong.clone();
  MAU.matTuong2.side = THREE.DoubleSide;
  return MAU;
}

function datLapVo(mesh) {
  mesh.castShadow = true;
  mesh.receiveShadow = true;
  return mesh;
}

// nha: tuong vua, khung go, mai ngoi, cua, cua so, ong khoi
function taoNha() {
  const M = mauVat();
  const g = new THREE.Group();
  const W = 2.9, D = 2.5, H = 1.9;
  const nen = new THREE.Mesh(new THREE.BoxGeometry(W + 0.3, 0.35, D + 0.3), M.matDaCot);
  nen.position.y = 0.1;
  g.add(nen);
  const tuong = new THREE.Mesh(new THREE.BoxGeometry(W, H, D), M.matTuong);
  tuong.position.y = 0.25 + H / 2;
  g.add(tuong);
  // khung go
  const cot = new THREE.BoxGeometry(0.14, H, 0.14);
  for (const [x, z] of [[-W / 2, -D / 2], [W / 2, -D / 2], [-W / 2, D / 2], [W / 2, D / 2], [0, D / 2], [0, -D / 2]]) {
    const c = new THREE.Mesh(cot, M.matGoToi);
    c.position.set(x, 0.25 + H / 2, z);
    g.add(c);
  }
  for (const y of [0.3, 0.25 + H]) {
    for (const z of [-D / 2, D / 2]) {
      const d = new THREE.Mesh(new THREE.BoxGeometry(W + 0.12, 0.13, 0.13), M.matGoToi);
      d.position.set(0, y, z);
      g.add(d);
    }
  }
  // mai
  const R = 1.25;
  const mai = new THREE.BufferGeometry();
  const L = W / 2 + 0.35, Dz = D / 2 + 0.45, yo = 0.25 + H, yd = yo + R;
  const v = [
    -L, yo, Dz, L, yo, Dz, L, yd, 0, -L, yo, Dz, L, yd, 0, -L, yd, 0,
    L, yo, -Dz, -L, yo, -Dz, -L, yd, 0, L, yo, -Dz, -L, yd, 0, L, yd, 0,
  ];
  const uvm = [0, 0, 3, 0, 3, 2, 0, 0, 3, 2, 0, 2, 0, 0, 3, 0, 3, 2, 0, 0, 3, 2, 0, 2];
  mai.setAttribute('position', new THREE.Float32BufferAttribute(v, 3));
  mai.setAttribute('uv', new THREE.Float32BufferAttribute(uvm, 2));
  mai.computeVertexNormals();
  const maiM = new THREE.Mesh(mai, M.matNgoi.clone());
  maiM.material.side = THREE.DoubleSide;
  maiM.material.map = M.matNgoi.map.clone();
  maiM.material.map.repeat.set(1, 1);
  g.add(maiM);
  const hoi = new THREE.BufferGeometry();
  hoi.setAttribute('position', new THREE.Float32BufferAttribute([
    -W / 2, yo, D / 2, -W / 2, yo, -D / 2, -W / 2, yd - 0.1, 0, W / 2, yo, -D / 2, W / 2, yo, D / 2, W / 2, yd - 0.1, 0], 3));
  hoi.setAttribute('uv', new THREE.Float32BufferAttribute([0, 0, 1, 0, 0.5, 0.5, 0, 0, 1, 0, 0.5, 0.5], 2));
  hoi.computeVertexNormals();
  g.add(new THREE.Mesh(hoi, M.matTuong));
  // cua + cua so
  const cua = new THREE.Mesh(new THREE.BoxGeometry(0.6, 1.15, 0.08), M.matGo);
  cua.position.set(0, 0.25 + 0.58, D / 2 + 0.03);
  g.add(cua);
  for (const x of [-0.95, 0.95]) {
    const k = new THREE.Mesh(new THREE.BoxGeometry(0.55, 0.5, 0.06), M.matKinh);
    k.position.set(x, 0.25 + 1.15, D / 2 + 0.02);
    g.add(k);
    const kh = new THREE.Mesh(new THREE.BoxGeometry(0.65, 0.08, 0.1), M.matGoToi);
    kh.position.set(x, 0.25 + 0.88, D / 2 + 0.04);
    g.add(kh);
  }
  for (const x of [-0.7, 0.7]) {
    const k = new THREE.Mesh(new THREE.BoxGeometry(0.5, 0.48, 0.06), M.matKinh);
    k.position.set(x, 0.25 + 1.15, -D / 2 - 0.02);
    g.add(k);
  }
  const khoi = new THREE.Mesh(new THREE.BoxGeometry(0.35, 1.0, 0.35), M.matDaCot);
  khoi.position.set(W / 2 - 0.55, yo + 0.85, -0.45);
  g.add(khoi);
  g.traverse((o) => { if (o.isMesh) datLapVo(o); });
  return g;
}

function taoDen() {
  const M = mauVat();
  const g = new THREE.Group();
  const cot = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.08, 2.2, 8), M.matSat);
  cot.position.y = 1.1;
  g.add(cot);
  const de = new THREE.Mesh(new THREE.CylinderGeometry(0.16, 0.2, 0.25, 8), M.matDaCot);
  de.position.y = 0.12;
  g.add(de);
  const long = new THREE.Mesh(new THREE.BoxGeometry(0.26, 0.32, 0.26), M.matDen);
  long.position.y = 2.32;
  g.add(long);
  const mu = new THREE.Mesh(new THREE.ConeGeometry(0.25, 0.2, 4), M.matSat);
  mu.position.y = 2.58;
  mu.rotation.y = Math.PI / 4;
  g.add(mu);
  g.traverse((o) => { if (o.isMesh) { o.castShadow = true; } });
  return g;
}

function taoBan() {
  const M = mauVat();
  const vx = taoVan();
  const g = new THREE.Group();
  const mat = new THREE.Mesh(new THREE.BoxGeometry(2.2, 0.1, 1.4), [M.matGo, M.matGo, vatLieu({map: vx.tham, roughness: 0.95}), M.matGo, M.matGo, M.matGo]);
  mat.position.y = 0.82;
  g.add(mat);
  for (const [x, z] of [[-0.95, -0.55], [0.95, -0.55], [-0.95, 0.55], [0.95, 0.55]]) {
    const c = new THREE.Mesh(new THREE.BoxGeometry(0.1, 0.8, 0.1), M.matGoToi);
    c.position.set(x, 0.4, z);
    g.add(c);
  }
  // 3 xuc xac
  const xx = vatLieu({color: 0xf8f4ea, roughness: 0.4});
  for (let i = 0; i < 3; i++) {
    const d = new THREE.Mesh(new THREE.BoxGeometry(0.16, 0.16, 0.16), xx);
    d.position.set(-0.25 + i * 0.25, 0.95, (i - 1) * 0.12);
    d.rotation.y = i * 0.6;
    g.add(d);
  }
  // mai che soc do trang
  const c2 = document.createElement('canvas');
  c2.width = 256; c2.height = 64;
  const gg = c2.getContext('2d');
  for (let i = 0; i < 8; i++) { gg.fillStyle = i % 2 ? '#f4efe2' : '#c3352b'; gg.fillRect(i * 32, 0, 32, 64); }
  const tSoc = new THREE.CanvasTexture(c2);
  tSoc.colorSpace = THREE.SRGBColorSpace;
  const mai = new THREE.Mesh(new THREE.ConeGeometry(1.9, 0.7, 8, 1, true), moGan(vatLieu({map: tSoc, side: THREE.DoubleSide, roughness: 0.9})));
  mai.position.y = 2.75;
  g.add(mai);
  const cot = new THREE.Mesh(new THREE.CylinderGeometry(0.05, 0.05, 2.5, 8), M.matGoToi);
  cot.position.set(0, 1.4, 0);
  g.add(cot);
  g.traverse((o) => { if (o.isMesh) datLapVo(o); });
  return g;
}

// cong: cot da + vom + mat cong xoay (shader), hat bay
function taoCong(mau) {
  const M = mauVat();
  const g = new THREE.Group();
  for (const x of [-1.15, 1.15]) {
    const c = new THREE.Mesh(new THREE.BoxGeometry(0.5, 2.9, 0.55), M.matDaCot);
    c.position.set(x, 1.45, 0);
    g.add(datLapVo(c));
  }
  const vom = new THREE.Mesh(new THREE.TorusGeometry(1.15, 0.27, 8, 18, Math.PI), M.matDaCot);
  vom.position.y = 2.9;
  g.add(datLapVo(vom));
  const mat = new THREE.ShaderMaterial({
    transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, side: THREE.DoubleSide,
    uniforms: {uT: GIO.thoi, uMau: {value: new THREE.Color(mau)}},
    vertexShader: 'varying vec2 vUv; void main(){ vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }',
    fragmentShader: `uniform float uT; uniform vec3 uMau; varying vec2 vUv;
      void main(){ vec2 p = vUv * 2.0 - 1.0; p.y *= 0.75; float r = length(p); float a = atan(p.y, p.x);
        float xoay = sin(a * 5.0 + r * 9.0 - uT * 3.0) * 0.5 + 0.5;
        float vien = smoothstep(1.0, 0.75, r);
        float tam = smoothstep(0.9, 0.0, r);
        vec3 c = uMau * (0.5 + xoay * 0.9) + vec3(1.0) * tam * 0.35;
        gl_FragColor = vec4(c, vien * (0.55 + xoay * 0.35)); }`,
  });
  const mat2 = new THREE.Mesh(new THREE.CircleGeometry(1.0, 40), mat);
  mat2.scale.set(0.95, 1.25, 1);
  mat2.position.y = 1.65;
  g.add(mat2);
  // hat sang
  const N = 40;
  const p = new Float32Array(N * 3);
  const pg = new THREE.BufferGeometry();
  pg.setAttribute('position', new THREE.BufferAttribute(p, 3));
  const pm = new THREE.PointsMaterial({color: mau, size: 0.08, transparent: true, opacity: 0.9, depthWrite: false, blending: THREE.AdditiveBlending});
  const pts = new THREE.Points(pg, pm);
  g.add(pts);
  const rd = V.rng(7);
  const hat = [];
  for (let i = 0; i < N; i++) hat.push([rd() * Math.PI * 2, rd(), rd()]);
  dongVat.push((t) => {
    for (let i = 0; i < N; i++) {
      const h = hat[i];
      const y = ((h[1] + t * 0.15) % 1);
      const r = 0.8 + h[2] * 0.4;
      p[i * 3] = Math.cos(h[0] + t * 0.8) * r * 0.9;
      p[i * 3 + 1] = 0.3 + y * 2.6;
      p[i * 3 + 2] = Math.sin(h[0] + t * 0.8) * 0.25;
    }
    pg.attributes.position.needsUpdate = true;
  });
  return g;
}

// dai phun nuoc: chau da (lathe), mat nuoc, tia nuoc hat
function taoDai() {
  const M = mauVat();
  const g = new THREE.Group();
  const pts = [new THREE.Vector2(0, 0), new THREE.Vector2(1.9, 0), new THREE.Vector2(1.95, 0.55), new THREE.Vector2(1.7, 0.6), new THREE.Vector2(1.65, 0.2), new THREE.Vector2(0, 0.2)];
  const chau = new THREE.Mesh(new THREE.LatheGeometry(pts, 32), M.matDaCot);
  g.add(datLapVo(chau));
  const mn = new THREE.Mesh(new THREE.CircleGeometry(1.66, 40), new THREE.MeshStandardMaterial({color: 0x2f7fa8, roughness: 0.05, metalness: 0.1, transparent: true, opacity: 0.85, normalMap: taoVan().nuoc}));
  mn.rotation.x = -Math.PI / 2;
  mn.position.y = 0.46;
  g.add(mn);
  dongVat.push((t) => { mn.material.normalMap.offset.set(t * 0.03, t * 0.02); });
  const tru = new THREE.Mesh(new THREE.CylinderGeometry(0.18, 0.28, 1.4, 12), M.matDaCot);
  tru.position.y = 0.9;
  g.add(datLapVo(tru));
  const bat = new THREE.Mesh(new THREE.LatheGeometry([new THREE.Vector2(0, 0), new THREE.Vector2(0.7, 0.1), new THREE.Vector2(0.75, 0.25), new THREE.Vector2(0, 0.15)], 24), M.matDaCot);
  bat.position.y = 1.55;
  g.add(datLapVo(bat));
  // tia nuoc
  const N = 160;
  const p = new Float32Array(N * 3);
  const pg = new THREE.BufferGeometry();
  pg.setAttribute('position', new THREE.BufferAttribute(p, 3));
  const pm = new THREE.PointsMaterial({color: 0xcfeeff, size: 0.07, transparent: true, opacity: 0.75, depthWrite: false});
  g.add(new THREE.Points(pg, pm));
  const rd = V.rng(3);
  const hat = [];
  for (let i = 0; i < N; i++) hat.push([rd() * Math.PI * 2, rd(), 0.5 + rd() * 0.5]);
  dongVat.push((t) => {
    for (let i = 0; i < N; i++) {
      const h = hat[i];
      const s = (h[1] + t * 0.7) % 1;
      const r = s * 1.1 * h[2];
      p[i * 3] = Math.cos(h[0]) * r;
      p[i * 3 + 1] = 1.75 + s * 1.6 - s * s * 2.4;
      p[i * 3 + 2] = Math.sin(h[0]) * r;
    }
    pg.attributes.position.needsUpdate = true;
  });
  return g;
}

function taoDoVat(m) {
  const M = mauVat();
  NHOM.clear();
  nhan3d.length = 0;
  dongVat.length = 0;
  vaCham.length = 0;
  nhaDs.length = 0;
  const buc = {cay: [[], [], []], thong: [], da: [[], [], []], bui: [], thung: [], hom: [], ghe: []};
  const MAU_CONG = {'Loạn chiến': 0xff5a3a, 'Giành cờ': 0x3aa0ff, 'Săn boss': 0xb04aff, 'Bầu Cua': 0xffc23a};
  m.vat.forEach((v, i) => {
    const [l, x16, z16, xoay, to, nhan] = v;
    const x = x16 / 16, z = z16 / 16;
    const s = to / 10;
    const goc = xoay / 256 * Math.PI * 2;
    const y = caoMin(x, z);
    const mt = new THREE.Matrix4().compose(new THREE.Vector3(x, y - 0.05, z), new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 1, 0), goc), new THREE.Vector3(s, s, s));
    if (l === 1) { buc.cay[i % 3].push(mt); vaCham.push({x, z, r: 0.3 * s}); }
    else if (l === 2) { buc.thong.push(mt); vaCham.push({x, z, r: 0.28 * s}); }
    else if (l === 4) { buc.da[i % 3].push(mt); vaCham.push({x, z, r: 0.45 * s}); }
    else if (l === 9) buc.bui.push(mt);
    else {
      let o = null;
      // nen phang: lay do cao thap nhat quanh do vat
      let yy = y;
      if (l === 3 || l === 6 || l === 7 || l === 8) {
        yy = Math.min(caoMin(x - 1, z - 1), caoMin(x + 1, z + 1), caoMin(x + 1, z - 1), caoMin(x - 1, z + 1), y);
      }
      if (l === 3) {
        const sn = s * 0.95;
        // nen nha = diem dat cao nhat trong khuon nha -> dat khong troi len san (chan nen da keo xuong che phan thap)
        const cg = Math.cos(goc), sg = Math.sin(goc);
        yy = -1e9;
        for (let a = -1; a <= 1.001; a += 0.25) {
          for (let b = -1; b <= 1.001; b += 0.25) {
            const lx = a * (NHA_W / 2 + 0.2), lz = b * (NHA_D / 2 + 0.2);
            yy = Math.max(yy, caoMin(x + (lx * cg - lz * sg) * sn, z + (lx * sg + lz * cg) * sn));
          }
        }
        yy += 0.02;
        const nh = taoNhaVao(M, i);
        o = nh.g;
        const rec = {nh, x, z, y: yy, s: sn, cs: Math.cos(goc), sn: Math.sin(goc), trong: false};
        nhaDs.push(rec);
        vaCham.push({x, z, nha: rec});
        // thung go + hom ben ngoai nha
        const ra = (lx, lz) => [x + (lx * rec.cs - lz * rec.sn) * sn, z + (lx * rec.sn + lz * rec.cs) * sn];
        const [bx, bz] = ra(NHA_W / 2 + 0.55, NHA_D / 2 - 0.2);
        buc.thung.push(new THREE.Matrix4().compose(new THREE.Vector3(bx, caoMin(bx, bz), bz), new THREE.Quaternion(), new THREE.Vector3(1, 1, 1)));
        vaCham.push({x: bx, z: bz, r: 0.36});
        const [hx, hz] = ra(-NHA_W / 2 - 0.55, NHA_D / 2 - 0.4);
        buc.hom.push(new THREE.Matrix4().compose(new THREE.Vector3(hx, caoMin(hx, hz), hz), new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 1, 0), goc + 0.3), new THREE.Vector3(1, 1, 1)));
        vaCham.push({x: hx, z: hz, r: 0.42});
        o.position.set(x, yy, z);
        o.rotation.y = -goc;
        o.scale.setScalar(sn);
        NHOM.add(o);
        o = null;
      }
      else if (l === 5) { o = taoDen(); vaCham.push({x, z, r: 0.15}); }
      else if (l === 6) { o = taoBan(); vaCham.push({x, z, r: 1.1 * s + 0.2}); }
      else if (l === 7) { o = taoCong(MAU_CONG[nhan] || 0x8a5cf5); vaCham.push({x, z, hx: 1.45, hz: 0.35, cs: Math.cos(goc), sn: Math.sin(goc), cong: 1}); }
      else if (l === 8) {
        o = taoDai();
        vaCham.push({x, z, r: 1.95 * s + 0.3});
        // ghe da quanh dai phun nuoc
        for (let k = 0; k < 4; k++) {
          const a = Math.PI / 4 + k * Math.PI / 2, gx = x + Math.cos(a) * 3.6, gz = z + Math.sin(a) * 3.6;
          buc.ghe.push(new THREE.Matrix4().compose(new THREE.Vector3(gx, caoMin(gx, gz), gz), new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(0, 1, 0), -a + Math.PI / 2), new THREE.Vector3(1, 1, 1)));
          vaCham.push({x: gx, z: gz, r: 0.55});
        }
      }
      if (o) {
        o.position.set(x, yy, z);
        o.rotation.y = -goc;
        o.scale.setScalar(s);
        NHOM.add(o);
      }
    }
    if (nhan) nhan3d.push({pos: new THREE.Vector3(x, y + (l === 7 ? 3.6 : 3.3), z), ten: nhan, loai: l, i, x, z});
  });
  const datInst = (geo, mat, ms, bong = true) => {
    if (!ms.length) return;
    const im = new THREE.InstancedMesh(geo, mat, ms.length);
    ms.forEach((mt, k) => im.setMatrixAt(k, mt));
    im.castShadow = bong;
    im.receiveShadow = true;
    NHOM.add(im);
  };
  for (let k = 0; k < 3; k++) {
    datInst(M.cay[k].vo, M.matVo, buc.cay[k]);
    datInst(M.cay[k].la, k === 1 ? M.matLa2 : M.matLa, buc.cay[k]);
    datInst(M.da[k], M.matDa, buc.da[k]);
  }
  datInst(M.thong.vo, M.matVo, buc.thong);
  datInst(M.thong.la, M.matKim, buc.thong);
  datInst(M.bui, M.matLa2, buc.bui);
  // thung go, hom, ghe da
  {
    const vo = new THREE.CylinderGeometry(0.3, 0.3, 0.82, 16, 1);
    vo.translate(0, 0.41, 0);
    const dai = mergeGeometries([0.12, 0.41, 0.7].map((yy) => { const t = new THREE.TorusGeometry(0.305, 0.025, 6, 20); t.rotateX(Math.PI / 2); t.translate(0, yy, 0); return t; }));
    datInst(vo, M.matGo, buc.thung);
    datInst(dai, M.matSatTo, buc.thung);
    const hom = new THREE.BoxGeometry(0.66, 0.6, 0.66);
    hom.translate(0, 0.3, 0);
    datInst(hom, M.matGo, buc.hom);
    const ghe = mergeGeometries([(() => { const g = new THREE.BoxGeometry(1.4, 0.12, 0.45); g.translate(0, 0.45, 0); return g; })(),
      (() => { const g = new THREE.BoxGeometry(0.16, 0.45, 0.4); g.translate(-0.55, 0.22, 0); return g; })(),
      (() => { const g = new THREE.BoxGeometry(0.16, 0.45, 0.4); g.translate(0.55, 0.22, 0); return g; })()]);
    datInst(ghe, M.matDaCot, buc.ghe);
  }
  // khong moc co / hoa trong nha (va sat tuong ngoai)
  const trongNha = (x, z, le) => {
    for (const h of nhaDs) {
      const dx = x - h.x, dz = z - h.z;
      if (dx * dx + dz * dz > 30) continue;
      const lx = (dx * h.cs + dz * h.sn) / h.s, lz = (-dx * h.sn + dz * h.cs) / h.s;
      if (Math.abs(lx) < NHA_W / 2 + le && Math.abs(lz) < NHA_D / 2 + le) return true;
    }
    return false;
  };
  // co moc tren o co
  const rd = V.rng(77);
  const coMt = [];
  const tam = new THREE.Vector3(), q = new THREE.Quaternion(), sc = new THREE.Vector3();
  const coToi = Math.round(7000 * Math.min(2.4, m.w * m.h / 4096));
  for (let k = 0; k < coToi * 2; k++) {
    if (coMt.length >= coToi) break;
    const x = 1 + rd() * (m.w - 2), z = 1 + rd() * (m.h - 2);
    const t = loaiO(m, Math.floor(x), Math.floor(z));
    if (t !== O_CO) continue;
    const y = caoMin(x, z);
    if (y < m.nuoc / 4 + 0.3) continue;
    let gan = false;
    for (const c of vaCham) if (c.hx && Math.abs(x - c.x) < 2.2 && Math.abs(z - c.z) < 2.2) { gan = true; break; }
    if (gan || trongNha(x, z, 0.35)) continue;
    tam.set(x, y - 0.02, z);
    q.setFromAxisAngle(new THREE.Vector3(0, 1, 0), rd() * Math.PI);
    const s = 0.7 + rd() * 0.8;
    sc.set(s, s * (0.8 + rd() * 0.6), s);
    coMt.push(new THREE.Matrix4().compose(tam, q, sc));
  }
  datInst(M.co, M.matCo, coMt, false);
  // hoa dai thanh tung khom
  const hoaMt = [];
  for (let k = 0; k < 90; k++) {
    const cx = 2 + rd() * (m.w - 4), cz = 2 + rd() * (m.h - 4);
    if (loaiO(m, Math.floor(cx), Math.floor(cz)) !== O_CO) continue;
    for (let j = 0; j < 9; j++) {
      const x = cx + (rd() - 0.5) * 2.2, z = cz + (rd() - 0.5) * 2.2;
      if (loaiO(m, Math.floor(x), Math.floor(z)) !== O_CO || trongNha(x, z, 0.35)) continue;
      tam.set(x, caoMin(x, z) - 0.02, z);
      q.setFromAxisAngle(new THREE.Vector3(0, 1, 0), rd() * Math.PI);
      const s = 0.55 + rd() * 0.4;
      sc.set(s, s, s);
      hoaMt.push(new THREE.Matrix4().compose(tam, q, sc));
    }
  }
  datInst(M.co, M.matHoa, hoaMt, false);
}

// ============================================================ nhan vat: hinh goc cua game Army (6 khung tu chinh game ve ra), robot 3D (chien.js)
const NHAN = new THREE.Group();
scene.add(NHAN);
const lop = document.getElementById('lop');
let bongTex = null;

const HU = new HieuUng(scene);
HU.cam = camera;
let rungMH = 0;
HU.rung = (k) => { rungMH = Math.min(0.6, rungMH + k); };
HU.nen = (x, z) => nenTai(x, z);
const MT = new MoiTruong(scene, HU.hat);

// ---- v8h-88g: quai = boss goc cua game (Linh Mieu / Hac Long / Hon Don), sprite sheet hoat hinh, di tren mat dat
const quaiTex = [], quaiCho = [];
const NHAY_QUAI = {0: [20, 21], 2: [20, 21]};   // khung vo moi cua Linh Mieu / Hon Don
function taoQuai(lq) {
  const q = QUAI[lq];
  if (!quaiTex[lq]) {
    quaiCho[lq] = [];
    quaiTex[lq] = new THREE.TextureLoader().load(q.a, () => { for (const c of quaiCho[lq]) c.needsUpdate = true; quaiCho[lq] = null; });
    quaiTex[lq].colorSpace = THREE.SRGBColorSpace;
  }
  const tex = quaiTex[lq].clone();   // dung chung anh, rieng offset khung
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.anisotropy = 4;
  tex.repeat.set(q.cw / q.W, q.ch / q.H);
  if (quaiCho[lq]) quaiCho[lq].push(tex); else tex.needsUpdate = true;
  const sp = new THREE.Sprite(new THREE.SpriteMaterial({map: tex, transparent: true, alphaTest: 0.04, fog: true}));
  sp.center.set(q.ax / q.cw, 1 - q.ay / q.ch);
  const h = q.cao, w = h * q.cw / q.ch;
  sp.scale.set(w, h, 1);
  const g = new THREE.Group();
  g.add(sp);
  // hao quang mau duoi chan
  const hq = new THREE.Sprite(new THREE.SpriteMaterial({map: HU.hat, color: q.mau, transparent: true, opacity: 0.35, blending: THREE.AdditiveBlending, depthWrite: false}));
  hq.scale.set(w * 0.9, h * 0.5, 1);
  hq.position.y = h * 0.3;
  g.add(hq);
  return {g, sp, hq, tex, q, w, h};
}
function khungQuai(qq, k) {
  const q = qq.q;
  qq.tex.offset.set((k % q.cols) * q.cw / q.W, 1 - (Math.floor(k / q.cols) + 1) * q.ch / q.H);
}

function taoNguoi(id, laBot = false) {
  if (!bongTex) bongTex = taoVan().bong;
  const n = {
    id, ten: '', x: 0, z: 0, y: 0, tx: 0, tz: 0, ty: 0, h: 128, an: 0, di: 0, diLuc: 0, bot: laBot, hp: 100, max: 100, chet: false,
    goc: null, sprite: null, tex: null, khung: 1, fw: 1, cao: 1.6, loe: null, nv: -1, robot: null, bong: null, nhan: null, chat: null, chatLuc: 0, noiLuc: 0, banLuc: -9, dauLuc: -9, gocY: 0, tocDo: 0,
  };
  n.goc = new THREE.Group();
  NHAN.add(n.goc);
  if (laBot) {
    const lq = LOAI_QUAI[id];
    if (BOSS_3D[id]) { n.b3 = taoBoss3D(BOSS_3D[id]); n.robot = n.b3.g; n.goc.add(n.robot); } else
    if (lq !== undefined) { n.quai = taoQuai(lq); n.quai.mauGoc = new THREE.Color(MAU_QUAI[id] ?? 0xffffff); n.robot = n.quai.g; } else n.robot = taoRobot(taoVan());
    if (!n.b3) n.goc.add(n.robot);
  } else {
    const sm = new THREE.SpriteMaterial({transparent: true, alphaTest: 0.06, fog: true, opacity: 0});
    n.sprite = new THREE.Sprite(sm);
    n.sprite.center.set(0.5, 0.02);
    n.sprite.scale.set(1.2, 1.5, 1);
    NHAN.add(n.sprite);
    // loe nong sung khi ban
    n.loe = new THREE.Sprite(new THREE.SpriteMaterial({map: taoLoe(), color: 0xffe2a0, transparent: true, opacity: 0, blending: THREE.AdditiveBlending, depthWrite: false}));
    n.loe.scale.set(0.7, 0.7, 1);
    NHAN.add(n.loe);
    // v8h-88i: sung 3D that - nong chi dung huong ban, di chuyen thi dung yen
    // v8h-88n: dung lai DUNG hinh nhan vat game goc; sung la sung trong hinh goc (4 khung ngam cua game), khong gan sung 3D roi
  }
  n.bong = new THREE.Mesh(new THREE.PlaneGeometry(1.0, 0.7), new THREE.MeshBasicMaterial({map: bongTex, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2}));
  n.bong.rotation.x = -Math.PI / 2;
  NHAN.add(n.bong);
  n.nhan = document.createElement('div');
  n.nhan.className = 'ten' + (laBot ? ' bot' : '');
  n.nhanChu = document.createElement('span');
  n.nhan.appendChild(n.nhanChu);
  n.thanh = document.createElement('i');
  n.thanh.className = 'mau';
  n.thanhTrong = document.createElement('b');
  n.thanh.appendChild(n.thanhTrong);
  n.nhan.appendChild(n.thanh);
  lop.appendChild(n.nhan);
  n.chat = document.createElement('div');
  n.chat.className = 'bongchat';
  lop.appendChild(n.chat);
  return n;
}

function boVatLieu(g) {
  g.traverse((o) => { if (o.isMesh) { if (o.material && o.material.dispose) o.material.dispose(); if (o.geometry) o.geometry.dispose(); } });
}

let loeTex = null;
function taoLoe() {
  if (loeTex) return loeTex;
  const c = document.createElement('canvas');
  c.width = c.height = 64;
  const g = c.getContext('2d');
  const gr = g.createRadialGradient(32, 32, 0, 32, 32, 32);
  gr.addColorStop(0, 'rgba(255,255,240,1)');
  gr.addColorStop(0.25, 'rgba(255,220,120,0.9)');
  gr.addColorStop(0.6, 'rgba(255,140,40,0.35)');
  gr.addColorStop(1, 'rgba(255,100,0,0)');
  g.fillStyle = gr;
  g.fillRect(0, 0, 64, 64);
  loeTex = new THREE.CanvasTexture(c);
  return loeTex;
}

const PX = 0.028;
// bo nho anh HD theo noi dung (nhieu nguoi cung trang bi -> lam 1 lan)
const hdCache = new Map();
function anhHD(o, d) {
  const khoa = o.w + 'x' + o.h + ':' + o.rgba.length + ':' + o.rgba.slice(0, 96) + o.rgba.slice(-96) + o.rgba.slice(o.rgba.length >> 1, (o.rgba.length >> 1) + 96);
  if (hdCache.has(khoa)) return hdCache.get(khoa);
  let kq = null;
  try {
    // diem anh trong suot: mang mau cua diem dac ben canh (alpha van 0) -> noi suy khong bi vien den
    const p8 = new Uint8ClampedArray(d);
    const W = o.w, H = o.h;
    for (let lan = 0; lan < 2; lan++) {
      const nguon = new Uint8ClampedArray(p8);
      for (let y = 0; y < H; y++) {
        for (let x = 0; x < W; x++) {
          const i = (y * W + x) * 4;
          if (nguon[i + 3] > 0 || (nguon[i] | nguon[i + 1] | nguon[i + 2])) continue;
          let r = 0, gg = 0, b = 0, k = 0;
          for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) {
            const xx = x + dx, yy = y + dy;
            if (xx < 0 || yy < 0 || xx >= W || yy >= H) continue;
            const j = (yy * W + xx) * 4;
            if (nguon[j + 3] > 0 || (nguon[j] | nguon[j + 1] | nguon[j + 2])) { r += nguon[j]; gg += nguon[j + 1]; b += nguon[j + 2]; k++; }
          }
          if (k) { p8[i] = r / k; p8[i + 1] = gg / k; p8[i + 2] = b / k; }
        }
      }
    }
    const u32 = new Uint32Array(p8.buffer);
    const ra = xbr4x(u32, o.w, o.h, {blendColors: true, scaleAlpha: true});
    kq = new ImageData(new Uint8ClampedArray(ra.buffer), o.w * 4, o.h * 4);
    // nhan lai alpha theo mau (premultiplied nhe) de vien mem
    const q = kq.data;
    for (let i = 3; i < q.length; i += 4) if (q[i] < 24) q[i] = 0;
  } catch (e) { kq = null; }
  if (hdCache.size > 40) hdCache.clear();
  hdCache.set(khoa, kq);
  return kq;
}
// mau chinh cua nhan vat goc theo vung (mu / ao / quan / da) tu khung dung cua hinh game
function mauTuAnh(o) {
  try {
    const s = atob(o.rgba), W = o.w, H = o.h, fw = Math.round(W / o.k), f0 = Math.min(4, o.k - 1) * fw;
    let tren = H, duoi = 0;
    for (let y = 0; y < H; y++) for (let x = 0; x < fw; x++) if (s.charCodeAt((y * W + f0 + x) * 4 + 3) > 100) { if (y < tren) tren = y; if (y > duoi) duoi = y; }
    if (duoi <= tren) return null;
    const h = duoi - tren + 1;
    const laDa = (r, g, b) => r > 170 && g > 110 && b > 70 && r > g && g >= b && r - b > 30 && r - b < 150;
    const vung = (a, b, da) => {
      const dem = new Map();
      for (let y = Math.floor(tren + h * a); y < Math.min(H, Math.ceil(tren + h * b)); y++) for (let x = 0; x < fw; x++) {
        const i = (y * W + f0 + x) * 4;
        if (s.charCodeAt(i + 3) < 200) continue;
        const r = s.charCodeAt(i), g = s.charCodeAt(i + 1), bl = s.charCodeAt(i + 2);
        if (r + g + bl < 130 || laDa(r, g, bl) !== da) continue;
        const k = (r >> 5) << 6 | (g >> 5) << 3 | (bl >> 5);
        const e = dem.get(k) || [0, 0, 0, 0];
        e[0]++; e[1] += r; e[2] += g; e[3] += bl;
        dem.set(k, e);
      }
      let tot = null;
      for (const e of dem.values()) if (!tot || e[0] > tot[0]) tot = e;
      return tot && tot[0] >= 3 ? (Math.round(tot[1] / tot[0]) << 16 | Math.round(tot[2] / tot[0]) << 8 | Math.round(tot[3] / tot[0])) : null;
    };
    return {mu: vung(0, 0.3, false), da: vung(0, 0.75, true), ao: vung(0.42, 0.78, false), quan: vung(0.76, 1, false)};
  } catch (e) { return null; }
}
// hinh nhan vat goc: game ve 6 khung (0-3 di, 4-5 dung) cua dung nhan vat + trang bi -> 1 tam anh, cat khung bang uv
function datAnh(n, o) {
  if (!o || !o.rgba || !n.sprite) return;
  const khoa = o.w + 'x' + o.h + ':' + o.rgba.length + ':' + o.rgba.slice(0, 64) + o.rgba.slice(-64);
  if (n.khoaAnh === khoa) return;
  n.khoaAnh = khoa;
  const c = document.createElement('canvas');
  c.width = o.w;
  c.height = o.h;
  const g = c.getContext('2d');
  const bin = atob(o.rgba);
  const img = g.createImageData(o.w, o.h);
  const d = img.data;
  for (let i = 0; i < bin.length && i < d.length; i++) d[i] = bin.charCodeAt(i);
  // HD: phong to 4 lan bang xBR (lam tron vien diem anh, giu net ve goc) -> anh min, khong vo hat
  const hd = anhHD(o, d);
  if (hd) {
    c.width = o.w * 4;
    c.height = o.h * 4;
    g.putImageData(hd, 0, 0);
  } else g.putImageData(img, 0, 0);
  if (n.tex) n.tex.dispose();
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.magFilter = THREE.LinearFilter;
  t.minFilter = THREE.LinearMipmapLinearFilter;
  t.anisotropy = 8;
  t.repeat.set(1 / o.k, 1);
  n.tex = t;
  n.khung = o.k;
  n.fw = o.w / o.k;
  const sm = n.sprite.material;
  sm.map = t;
  sm.opacity = 1;
  sm.needsUpdate = true;
  n.sprite.center.set(0.5, (o.cy || 20) / 1000);
  // 1 diem anh = 0.028 o: nhan vat ~1,4 o, thap hon cua (~2 o) nhu nguoi that
  n.cao = o.h * PX;
  n.sprite.scale.set(n.fw * PX, n.cao, 1);
  // tim chieu cao that (bo phan trong suot o tren) de dat ten / thanh mau sat dau
  let tren = o.h;
  for (let y = 0; y < o.h && tren === o.h; y++) for (let x = 0; x < n.fw; x++) if (d[(y * o.w + x) * 4 + 3] > 40) { tren = y; break; }
  n.caoThat = (o.h - tren) * PX - (o.cy || 20) / 1000 * n.cao;
  // dau nong sung: diem anh dac xa nhat ve ben phai (huong mat goc) trong khung dung (4), o khoang giua than
  const fw = Math.round(n.fw), f0 = Math.min(4, o.k - 1) * fw;
  const chanY = o.h - (o.cy || 20) / 1000 * o.h;
  const y0 = Math.floor(tren + (chanY - tren) * 0.15), y1 = Math.floor(tren + (chanY - tren) * 0.8);
  let bx = -1, by = 0;
  for (let y = y0; y <= y1; y++) {
    for (let x = fw - 1; x > bx; x--) {
      if (d[(y * o.w + f0 + x) * 4 + 3] > 100) { bx = x; by = y; break; }
    }
  }
  if (bx > fw / 2) { n.nongX = (bx - fw / 2) * PX; n.nongY = (chanY - by) * PX; } else { n.nongX = 0.5; n.nongY = (n.caoThat || 1.4) * 0.45; }
  // v8h-88n: khung goc cua game 0 = sung chuc xuong, 1 = sung ngang, 2 = cheo len, 3 = thang len -> dau nong cua tung khung
  n.nong = null;
  if (o.k >= 6) {
    n.nong = [];
    const diem = [(x, y) => x + y, (x, y) => x, (x, y) => x - y, (x, y) => -y];
    for (let k = 0; k < 4; k++) {
      let tot = -1e9, mx = fw / 2, my = chanY - 12;
      for (let y = Math.floor(tren); y < chanY; y++) for (let x = 0; x < fw; x++) {
        if (d[(y * o.w + k * fw + x) * 4 + 3] <= 100) continue;
        const v = diem[k](x, y);
        if (v > tot) { tot = v; mx = x; my = y; }
      }
      n.nong.push({x: (mx + 0.5 - fw / 2) * PX, y: (chanY - my - 0.5) * PX});
    }
  }
}

// mat nhin sang trai man hinh khong (hinh goc quay phai) voi goc huong a
function latTheo(a) {
  return -Math.sin(a) * Math.cos(cam.yaw) + Math.cos(a) * Math.sin(cam.yaw) < 0;
}
// dau nong sung (toa do the gioi): ngang man hinh ve phia mat nhin
const TI_SUNG = 0.85;
// bang sung: ngang hong, lech sang ben phai cua huong sung
const NV_3D = false;   // v8h-88n: nguoi choi dung hinh nhan vat GOC cua game (khong dung mo hinh 3D tu dung)
const NV_TO = 1.25;   // nhan vat 3D to hon hinh 2D cu 1 chut cho de nhin
function tuaSung(n, out) {
  const y = n.sY ?? n.gocY;
  return out.set(n.x + Math.sin(y) * 0.12, n.y + (n.caoThat || 1.4) * 0.3, n.z + Math.cos(y) * 0.12);
}
function dauNong(n, lat, out) {
  if (n.linh) { n.goc.rotation.y = n.sY ?? n.gocY; n.goc.updateMatrixWorld(true); return n.linh.dauSung(out); }
  if (n.sung) {
    const y = n.sY ?? n.gocY, p = n.sP || 0, l = DAI_NONG * TI_SUNG, c = Math.cos(p);
    tuaSung(n, out);
    out.x += Math.sin(y) * c * l; out.y += Math.sin(p) * l + 0.03; out.z += Math.cos(y) * c * l;
    return out;
  }
  const sx = -Math.cos(cam.yaw), sz = Math.sin(cam.yaw);
  const q = n.nong ? n.nong[n.kNgam ?? 1] : null;
  const h = lat ? -1 : 1, nx = (q ? q.x : (n.nongX ?? 0.5)) * h;
  return out.set(n.x + sx * nx, n.y + (q ? q.y : (n.nongY ?? 0.65)), n.z + sz * nx);
}
// v8h-88n: nhan vat goc ngam ve diem b: tinh huong tren MAN HINH tu nguoi toi dich -> quay mat trai / phai + chon khung sung
// (ngang / cheo len / thang len / chuc xuong) y nhu game goc, nen nong sung luon chi dung vao dich
const vNg1 = new THREE.Vector3(), vNg2 = new THREE.Vector3();
function ngamTheo(n, b, t) {
  vNg1.set(n.x, n.y + (n.caoThat || 1.4) * 0.5, n.z).project(camera);
  vNg2.copy(b).project(camera);
  const dx = (vNg2.x - vNg1.x) * window.innerWidth, dy = (vNg2.y - vNg1.y) * window.innerHeight;
  if (Math.abs(dx) + Math.abs(dy) < 2) return;
  const g = Math.atan2(dy, Math.abs(dx));
  let k = g > 1.18 ? 3 : g > 0.42 ? 2 : g > -0.35 ? 1 : 0;
  // giu khung cu neu goc chi lech nhe quanh nguong (khong nhay qua lai)
  const cu = n.kNgam;
  if (cu !== undefined && Math.abs(k - cu) === 1) { const ng = [-0.35, 0.42, 1.18][Math.min(k, cu)]; if (Math.abs(g - ng) < 0.09) k = cu; }
  n.kNgam = k;
  if (k !== 3 || n.lat === undefined) { const lat = Math.abs(dx) > 6 ? dx < 0 : (n.lat ?? false); if (n.lat !== lat) { n.lat = lat; n.latLuc = t; } }
}

function xoaNguoi(id) {
  const n = st.ng[id];
  if (!n) return;
  NHAN.remove(n.goc);
  if (n.sung) NHAN.remove(n.sung);
  if (n.sprite) { NHAN.remove(n.sprite); NHAN.remove(n.loe); n.sprite.material.dispose(); n.loe.material.dispose(); if (n.tex) n.tex.dispose(); }
  NHAN.remove(n.bong);
  n.nhan.remove();
  n.chat.remove();
  st.ng[id] = null;
}

// ============================================================ camera dieu khien
const cam = {yaw: Math.PI, pitch: 0.5, kc: 11, muc: new THREE.Vector3()};
const tamCam = new THREE.Vector3();

// ============================================================ di chuyen nhan vat minh
const toi = {vy: 0, dangDi: false, dichX: -1, dichZ: 0, vatToi: -1, lucGui: 0, gx: 0, gz: 0, gy: 0, gh: 0};
const phimGo = {};

function diDuoc(x, z) {
  const m = st.map;
  if (!m || x < 1 || z < 1 || x > m.w - 1 || z > m.h - 1) return false;
  if (caoMin(x, z) < m.nuoc / 4 + 0.15) return false;
  for (const c of vaCham) {
    const dx = x - c.x, dz = z - c.z;
    if (c.nha) {
      const h = c.nha;
      if (dx * dx + dz * dz > 30) continue;
      const lx = (dx * h.cs + dz * h.sn) / h.s, lz = (-dx * h.sn + dz * h.cs) / h.s;
      const r = 0.3 / h.s;
      for (const [x1, z1, x2, z2] of h.nh.doan) {
        const vx = x2 - x1, vz = z2 - z1, l2 = vx * vx + vz * vz;
        const t = Math.max(0, Math.min(1, ((lx - x1) * vx + (lz - z1) * vz) / l2));
        const qx = x1 + vx * t - lx, qz = z1 + vz * t - lz;
        if (qx * qx + qz * qz < r * r) return false;
      }
      for (const [cx2, cz2, hx2, hz2] of h.nh.hopNT) if (Math.abs(lx - cx2) < hx2 + r * 0.5 && Math.abs(lz - cz2) < hz2 + r * 0.5) return false;
      continue;
    }
    if (dx * dx + dz * dz > 16) continue;
    if (c.hx) {
      const lx = dx * c.cs + dz * c.sn, lz = -dx * c.sn + dz * c.cs;
      if (c.cong) { if (Math.abs(lz) < c.hz && Math.abs(lx) > 0.85 && Math.abs(lx) < c.hx) return false; continue; }
      if (Math.abs(lx) < c.hx && Math.abs(lz) < c.hz) return false;
      continue;
    }
    if (dx * dx + dz * dz < c.r * c.r) return false;
  }
  return true;
}

function vatGan() {
  const n = st.ng[st.toi];
  if (!n) return -1;
  let tot = -1, bd = 3.2 * 3.2;
  for (const v of nhan3d) {
    const dx = v.x - n.x, dz = v.z - n.z;
    const d = dx * dx + dz * dz;
    if (d < bd) { bd = d; tot = v.i; }
  }
  return tot;
}

// cua tu mo khi lai gan; vao trong: an mai, ha tuong, bat den lo suoi
let nhaTrong = null;
function capNhatNha(dt, t, n) {
  nhaTrong = null;
  const cp = camera.position;
  for (const h of nhaDs) {
    const dx = n.x - h.x, dz = n.z - h.z;
    const lx = (dx * h.cs + dz * h.sn) / h.s, lz = (-dx * h.sn + dz * h.cs) / h.s;
    const trong = Math.abs(lx) < NHA_W / 2 - 0.05 && Math.abs(lz) < NHA_D / 2 - 0.05;
    const ganCua = Math.hypot(lx, lz - NHA_D / 2) < 2.0;
    h.trong = trong;
    if (trong) nhaTrong = h;
    const muc = trong || ganCua ? 1.7 : 0;
    h.nh.mo += (muc - h.nh.mo) * Math.min(1, dt * 5);
    h.nh.cuaTruc.rotation.y = h.nh.mo;
    // camera (toa do noi bo nha)
    const cx = cp.x - h.x, cz = cp.z - h.z;
    const clx = (cx * h.cs + cz * h.sn) / h.s, clz = (-cx * h.sn + cz * h.cs) / h.s;
    const camTrongKhoi = Math.abs(clx) < NHA_W / 2 + 0.8 && Math.abs(clz) < NHA_D / 2 + 0.9 && cp.y < h.y + 4.3 * h.s;
    // chi ha buc tuong nam giua camera va nguoi choi (khi nguoi trong nha hoac camera lot vao khoi nha);
    // tuong xa giu nguyen -> thay giay dan tuong, cua so, lo suoi
    const ha = h.nh.ha, T = h.nh.tuong;
    const xem = trong || camTrongKhoi || t - (h.chanLuc ?? -9) < 0.6;
    const muon = {
      sau: xem && (clz < -NHA_D / 2 + 0.6) !== (lz < -NHA_D / 2),
      truoc: xem && (clz > NHA_D / 2 - 0.6) !== (lz > NHA_D / 2),
      trai: xem && (clx < -NHA_W / 2 + 0.6) !== (lx < -NHA_W / 2),
      phai: xem && (clx > NHA_W / 2 - 0.6) !== (lx > NHA_W / 2),
    };
    for (const k in T) {
      const dich = muon[k] ? 0.14 : 1;
      if (Math.abs(ha[k] - dich) > 0.002) {
        ha[k] += (dich - ha[k]) * Math.min(1, dt * 8);
        T[k].scale.y = ha[k];
      }
    }
    h.nh.maiNhom.visible = !xem;
    if (trong || Math.hypot(dx, dz) < 12) {
      const k = 0.85 + Math.sin(t * 13 + h.x) * 0.08 + Math.sin(t * 7.3) * 0.07;
      h.nh.lua.scale.set(k, k * 1.1, 1);
    }
  }
  if (nhaTrong) {
    // den am: giua phong, chech ve lo suoi, lap loe theo lua
    const h = nhaTrong, p = h.nh.denViTri;
    const qx = p.x * 0.45, qz = p.z * 0.45, qy = p.y + 1.1;
    denNha.position.set(h.x + (qx * h.cs - qz * h.sn) * h.s, h.y + qy * h.s, h.z + (qx * h.sn + qz * h.cs) * h.s);
    denNha.intensity = 7 + Math.sin(t * 11) * 0.8 + Math.sin(t * 5.7) * 0.6;
  } else denNha.intensity = Math.max(0, denNha.intensity - dt * 30);
}

function capNhat(dt, t) {
  const n = st.ng[st.toi];
  if (!n || !st.map) return;
  // nguoi khac: noi suy giua 2 moc server (ve tre 0,12 giay) -> di deu, khong khung
  const tv = t - 0.12;
  for (const o of st.ng) {
    if (!o || o === n) continue;
    const hs = o.hs;
    if (hs && hs.length) {
      let i = hs.length - 1;
      while (i > 0 && hs[i - 1].t > tv) i--;
      const b = hs[i], a = i > 0 ? hs[i - 1] : null;
      let x, z, y;
      if (a && b.t > a.t && tv <= b.t) {
        const f = Math.max(0, (tv - a.t) / (b.t - a.t));
        x = a.x + (b.x - a.x) * f; z = a.z + (b.z - a.z) * f; y = a.y + (b.y - a.y) * f;
      } else if (a && tv > b.t) {
        // het moc: du doan them toi da 0,15 giay theo van toc cuoi
        const e = Math.min(0.15, tv - b.t), dd = Math.max(0.03, b.t - a.t);
        x = b.x + (b.x - a.x) / dd * e; z = b.z + (b.z - a.z) / dd * e; y = b.y;
      } else { x = b.x; z = b.z; y = b.y; }
      if ((x - o.x) ** 2 + (z - o.z) ** 2 > 36) { o.x = x; o.z = z; o.y = y; }
      const k = Math.min(1, dt * 20);
      o.x += (x - o.x) * k; o.z += (z - o.z) * k; o.y += (y - o.y) * k;
    } else {
      const k = Math.min(1, dt * 9);
      o.x += (o.tx - o.x) * k; o.z += (o.tz - o.z) * k; o.y += (o.ty - o.y) * k;
    }
    o.di = t - o.diLuc < 0.35 ? 1 : 0;
  }
  // phim: tu game (nut ao) + ban phim (thu tren may tinh) + can dieu khien cham
  const p = st.phim;
  let len = (p & 1) || phimGo.ArrowUp || phimGo.KeyW, xuong = (p & 2) || phimGo.ArrowDown || phimGo.KeyS;
  let trai = (p & 4) || phimGo.ArrowLeft || phimGo.KeyA, phai = (p & 8) || phimGo.ArrowRight || phimGo.KeyD;
  let mx = 0, mz = 0;
  const sY = Math.sin(cam.yaw), cY = Math.cos(cam.yaw);
  // phim / nut ao 8 huong: tien / lui / sang trai / sang phai theo man hinh
  if (len) { mx += sY; mz += cY; }
  if (xuong) { mx -= sY; mz -= cY; }
  if (trai) { mx += cY; mz -= sY; }
  if (phai) { mx -= cY; mz += sY; }
  if (can.on) {
    // can: len = huong camera, ngang = sang ben
    const fx = can.dx, fy = can.dy;
    mx += sY * -fy - cY * fx;
    mz += cY * -fy + sY * fx;
  }
  if (len || xuong || trai || phai || can.on) { toi.dichX = -1; toi.vatToi = -1; }
  if (toi.dichX >= 0) {
    const dx = toi.dichX - n.x, dz = toi.dichZ - n.z;
    const d = Math.hypot(dx, dz);
    const dung = toi.vatToi >= 0 ? 2.4 : 0.25;
    if (d < dung) {
      toi.dichX = -1;
      if (toi.vatToi >= 0) { dang({t: 'bam', i: toi.vatToi}); toi.vatToi = -1; }
    } else { mx = dx / d; mz = dz / d; }
  }
  const l = Math.hypot(mx, mz);
  // camera KHONG tu xoay theo huong chay (cam di theo camera nen tu xoay se lam nhan vat chay vong tron, camera xoay mong mong);
  // muon quay thi vuot man hinh
  // van toc muot: tang toc nhanh, tha ra thi truot nhe roi dung
  const tocMax = 5.0 * Math.min(1, l);
  const mvx = l > 0.05 ? mx / l * tocMax : 0, mvz = l > 0.05 ? mz / l * tocMax : 0;
  const ga = Math.min(1, dt * (l > 0.05 ? 11 : 9));
  toi.vx = (toi.vx || 0) + (mvx - (toi.vx || 0)) * ga;
  toi.vz = (toi.vz || 0) + (mvz - (toi.vz || 0)) * ga;
  const vv = Math.hypot(toi.vx, toi.vz);
  toi.dangDi = vv > 0.4;
  toi.tocDo = vv;
  let ox = n.x, oz = n.z;
  if (vv > 0.02) {
    if (l > 0.05 && t - n.banLuc > 0.6) n.h = (Math.round(Math.atan2(mx, mz) / (Math.PI * 2) * 256) % 256 + 256) % 256;
    const soBuoc = Math.max(1, Math.ceil(vv * dt / 0.18));
    const bx = toi.vx * dt / soBuoc, bz = toi.vz * dt / soBuoc;
    for (let b = 0; b < soBuoc; b++) {
      const nx = ox + bx, nz = oz + bz;
      if (diDuoc(nx, nz)) { ox = nx; oz = nz; } else if (diDuoc(nx, oz)) { ox = nx; toi.vz *= 0.5; } else if (diDuoc(ox, nz)) { oz = nz; toi.vx *= 0.5; } else { toi.dichX = -1; toi.vx = toi.vz = 0; break; }
    }
  }
  const dat = nenTai(ox, oz);
  let oy = n.y;
  if (st.nhay && oy <= dat + 0.05) toi.vy = 6.2;
  st.nhay = false;
  toi.vy -= 19 * dt;
  oy += toi.vy * dt;
  if (oy <= dat && toi.vy < -4) n.dapLuc = t;   // vua dap dat -> nen nhun
  if (oy <= dat) {
    // buoc len bac / nen nha: len muot, khong giat
    oy = dat - oy > 0.05 && dat - oy < 0.7 ? Math.min(dat, oy + Math.max(0.05, (dat - oy) * Math.min(1, dt * 16))) : dat;
    if (oy >= dat - 0.001) toi.vy = 0; else toi.vy = Math.max(0, toi.vy);
  }
  n.x = n.tx = ox; n.z = n.tz = oz; n.y = n.ty = oy;
  n.di = toi.dangDi ? 1 : 0;
  if (t - toi.lucGui > 0.12 && (Math.abs(ox - toi.gx) > 0.02 || Math.abs(oz - toi.gz) > 0.02 || Math.abs(oy - toi.gy) > 0.05 || n.h !== toi.gh)) {
    toi.lucGui = t;
    toi.gx = ox; toi.gz = oz; toi.gy = oy; toi.gh = n.h;
    dang({t: 'di', x: Math.round(ox * 16), z: Math.round(oz * 16), y: Math.round(oy * 16), h: n.h, an: n.di});
  }
}

// ============================================================ ve moi khung
const vTam = new THREE.Vector3();
let truoc = performance.now() / 1000;
let fpsDem = 0, fpsLuc = 0, fps = 60;

const vDau = new THREE.Vector3();
let dtKhung = 1 / 60;
function veNguoi(t) {
  const W = window.innerWidth, H = window.innerHeight;
  const chien = st.kieu === 1;
  for (const n of st.ng) {
    if (!n) continue;
    const dat = nenTai(n.x, n.z);
    // huong: xoay muot ve phia dang nhin
    const huong = n.h / 256 * Math.PI * 2;
    let dh = huong - n.gocY;
    dh = Math.atan2(Math.sin(dh), Math.cos(dh));
    n.gocY += dh * Math.min(1, dtKhung * 12);
    n.goc.rotation.y = n.gocY;
    if (n.b3) {
      // boss 3D that: dung tren mat dat, quay mat theo huong di, chan / banh chuyen dong theo quang duong
      const qd3 = Math.hypot(n.x - (n.px ?? n.x), n.z - (n.pz ?? n.z));
      n.px = n.x; n.pz = n.z;
      n.tocDo += (Math.min(8, qd3 / Math.max(0.001, dtKhung)) - n.tocDo) * Math.min(1, dtKhung * 8);
      n.pha = (n.pha || 0) + n.tocDo * dtKhung * 0.5;
      // xoay than cham hon (vat to, nang): 4 rad/s
      n.goc.position.set(n.x, dat, n.z);
      const an3 = n.chet && t - n.chetLuc > 1.6;
      n.goc.visible = !an3;
      if (!an3) {
        const dap = n.b3.capNhat({t, dt: dtKhung, pha: n.pha, toc: n.chet ? 0 : n.tocDo, tBan: n.banLuc, tDau: n.dauLuc, chet: n.chet, tChet: n.chetLuc});
        if (dap && camera.position.distanceToSquared(n.goc.position) < 1600) { HU.bui(new THREE.Vector3(n.x, dat + 0.05, n.z)); if (n.goc.position.distanceTo(camera.position) < 16) HU.rung(0.06); }
      }
      n.bong.position.set(n.x, dat + 0.03, n.z);
      // v8h-88j: boss chen giua camera va nguoi choi -> lam mo di de khong che mat nguoi
      const me3 = st.ng[st.toi];
      let mo3 = 1;
      if (me3 && !an3) {
        const P = camera.position, qx = me3.x - P.x, qy = me3.y + 0.7 - P.y, qz = me3.z - P.z;
        const cx = n.x - P.x, cy = dat + (n.b3.bay || n.b3.h * 0.5) - P.y, cz = n.z - P.z;
        const f3 = Math.max(0, Math.min(1, (cx * qx + cy * qy + cz * qz) / (qx * qx + qy * qy + qz * qz)));
        const d3 = Math.hypot(cx - qx * f3, cy - qy * f3, cz - qz * f3);
        if (f3 < 0.93 && d3 < (n.b3.bay ? 2.8 : 2.2)) mo3 = 0.16;
      }
      n.mo3 = (n.mo3 ?? 1) + (mo3 - (n.mo3 ?? 1)) * Math.min(1, dtKhung * 9);
      if (Math.abs(n.mo3 - (n.mo3Ve ?? 1)) > 0.01) {
        n.mo3Ve = n.mo3;
        if (!n.vl3) { n.vl3 = []; n.goc.traverse((o) => { if (o.isMesh && o.material.blending !== THREE.AdditiveBlending && !n.vl3.includes(o.material)) n.vl3.push(o.material); }); }
        const duc = n.mo3 > 0.98;
        for (const m of n.vl3) { if (m.transparent === duc) { m.transparent = !duc; m.needsUpdate = true; } m.opacity = duc ? 1 : n.mo3; m.depthWrite = duc; }
        n.goc.traverse((o) => { if (o.isMesh) o.castShadow = duc && !o.userData.khongBong; });
      }
      n.bong.scale.setScalar(n.b3.bay ? 1.6 : 0.01);   // boss tren dat da co bong do that
      n.bong.visible = !n.chet;
    } else if (n.quai) {
      // boss goc: di tren dat, hoat hinh di / tan cong / trung don / chet tu sprite sheet
      const qq = n.quai, q = qq.q;
      n.goc.rotation.y = 0;
      // toc do that tu quang duong (noi suy) -> nhip buoc chan; dung thi dung hoat anh
      const qdQ = Math.hypot(n.x - (n.px ?? n.x), n.z - (n.pz ?? n.z));
      n.px = n.x; n.pz = n.z;
      n.tocDo += (Math.min(8, qdQ / Math.max(0.001, dtKhung)) - n.tocDo) * Math.min(1, dtKhung * 8);
      // hinh goc cua boss KHONG co khung di bo (trong game 2D boss dung yen) -> chay kieu phi nuoc dai:
      // moi sai chan ~1,8 o: bat len, nghieng than, dung khung vo moi (neu co), dap dat tung bui
      const phaCuQ = n.pha || 0;
      n.pha = phaCuQ + n.tocDo * dtKhung * 0.55;
      const diQ = n.tocDo > 0.35 && !n.chet;
      const fQ = n.pha - Math.floor(n.pha), lucQ = Math.min(1, n.tocDo / 3);
      qq.sp.position.y = diQ ? Math.sin(fQ * Math.PI) * 0.32 * lucQ : 0;
      qq.nghieng = diQ ? Math.cos(fQ * Math.PI) * 0.09 * lucQ : 0;
      if (diQ && Math.floor(n.pha) !== Math.floor(phaCuQ) && camera.position.distanceToSquared(n.goc.position) < 900) { HU.bui(new THREE.Vector3(n.x, dat + 0.05, n.z)); HU.bui(new THREE.Vector3(n.x, dat + 0.05, n.z)); }
      n.goc.position.set(n.x, dat, n.z);
      let k;
      if (n.chet) {
        const f = (t - n.chetLuc) * 8;
        k = q.chet[Math.min(q.chet.length - 1, Math.floor(f))];
        qq.sp.material.opacity = Math.max(0, 1 - Math.max(0, t - n.chetLuc - 1.4) * 1.5);
        qq.hq.material.opacity = 0;
      } else {
        qq.sp.material.opacity = Math.max(0.18, Math.min(1, (camera.position.distanceTo(n.goc.position) - 2.5) / 4));
        const tb = t - n.banLuc, td = t - n.dauLuc;
        if (tb >= 0 && tb < q.ban.length / 10) k = q.ban[Math.floor(tb * 10)];
        else if (td >= 0 && td < 0.25) k = q.dau[Math.floor(td * 8) % q.dau.length];
        else if (diQ) { const nh = NHAY_QUAI[QUAI.indexOf(q)]; k = nh && fQ > 0.15 && fQ < 0.85 ? nh[fQ < 0.5 ? 0 : 1] : q.di[Math.floor(fQ * 4) % q.di.length]; }
        else k = q.di[Math.floor(t * 5 + n.id * 3) % q.di.length];   // dung yen: tho cham
        qq.hq.material.opacity = 0.28 + Math.sin(t * 3 + n.id) * 0.08;
      }
      if (qq.k !== k) { qq.k = k; khungQuai(qq, k); }
      const trung = t - n.dauLuc < 0.12;
      qq.sp.material.color.copy(qq.mauGoc);
      if (trung) qq.sp.material.color.multiplyScalar(0.6).add(new THREE.Color(0.45, 0, 0));
      // quay mat theo huong (anh goc nhin sang phai): lat khi huong chi sang trai man hinh
      const x1 = -Math.sin(n.gocY) * Math.cos(cam.yaw) + Math.cos(n.gocY) * Math.sin(cam.yaw);
      if (n.latQ === undefined) n.latQ = x1 < 0;
      if (x1 < -0.2) n.latQ = true; else if (x1 > 0.2) n.latQ = false;
      qq.sp.scale.x = (n.latQ ? -1 : 1) * qq.w;
      qq.sp.material.rotation = n.chet ? 0 : (n.latQ ? 1 : -1) * (qq.nghieng || 0);
      n.bong.position.set(n.x, dat + 0.03, n.z);
      n.bong.scale.setScalar(2.4);
      n.bong.visible = !n.chet;
    } else if (n.robot) {
      // robot bay: nhun len xuong, nghieng, chet = an (da no)
      const r = n.robot, u = r.userData;
      n.goc.visible = !n.chet;
      const nhun = Math.sin(t * 2.6 + n.id) * 0.12;
      n.goc.position.set(n.x, Math.max(n.y, dat + 1.0) + nhun, n.z);
      r.rotation.z = Math.sin(t * 1.7 + n.id) * 0.06;
      u.lua.scale.set(1, 0.8 + Math.random() * 0.4, 1);
      const trung = t - n.dauLuc < 0.12;
      u.mat.emissiveIntensity = trung ? 6 : 2.4 + Math.sin(t * 6) * 0.4;
      u.than.material.emissive.setHex(trung ? 0x662200 : 0x000000);
      n.bong.position.set(n.x, dat + 0.03, n.z);
      n.bong.visible = !n.chet;
    } else if (n.linh) {
      // nguoi 3D: than quay ve huong BAN (dang khoa muc tieu / vua ban), con lai quay theo huong chay
      const qd = Math.hypot(n.x - (n.px ?? n.x), n.z - (n.pz ?? n.z));
      const v = n.id === st.toi ? (toi.tocDo || 0) : qd / Math.max(0.001, dtKhung);
      n.px = n.x; n.pz = n.z;
      n.tocDo += (Math.min(6, v) - n.tocDo) * Math.min(1, dtKhung * 12);
      let yM = n.gocY, pM = 0;
      const vuaBan = t - n.banLuc < 1.4;
      if (n.id === st.toi) {
        const o = st.ngam >= 0 ? st.ng[st.ngam] : null;
        if (o && !o.chet) { const b = viTriBan(o); yM = Math.atan2(b.x - n.x, b.z - n.z); pM = Math.atan2(b.y - (n.y + 1.0), Math.hypot(b.x - n.x, b.z - n.z)); }
        else if (vuaBan) yM = st.banGoc ?? cam.yaw;
      } else if (vuaBan) { yM = n.sMucY ?? n.gocY; pM = n.sMucP || 0; }
      if (n.sY === undefined) { n.sY = yM; n.sP = pM; }
      let dy = yM - n.sY;
      dy = Math.atan2(Math.sin(dy), Math.cos(dy));
      const kS = Math.min(1, dtKhung * 14);
      n.sY += dy * kS; n.sP += (pM - n.sP) * kS;
      n.goc.position.set(n.x, n.y, n.z);
      n.goc.rotation.y = n.sY;
      n.linh.gioBan = t - n.banLuc;
      n.linh.chop = t - n.dauLuc;
      n.linh.capNhat(dtKhung, {di: Math.min(1, n.tocDo / 5), bay: n.y - dat > 0.15, ngam: vuaBan || (n.id === st.toi && st.ngam >= 0) || !n.linh.huy, chet: n.chet, cao: n.sP});
      if (n.sprite) n.sprite.visible = false;
      if (n.sung) n.sung.visible = false;
      n.loe.material.opacity = 0;
      n.bong.position.set(n.x, dat + 0.03, n.z);
      n.bong.scale.setScalar(Math.max(0.3, 0.7 - (n.y - dat) * 0.2));
      n.bong.visible = !n.chet;
    } else {
      n.bong.position.set(n.x, dat + 0.03, n.z);
      n.bong.scale.setScalar(Math.max(0.4, 1 - (n.y - dat) * 0.25));
      n.bong.visible = true;
      // toc do that (tu quang duong) -> nhip buoc chan khop voi quang duong (khong truot chan)
      const qd = Math.hypot(n.x - (n.px ?? n.x), n.z - (n.pz ?? n.z));
      const v = n.id === st.toi ? (toi.tocDo || 0) : qd / Math.max(0.001, dtKhung);
      n.px = n.x; n.pz = n.z;
      n.tocDo += (Math.min(6, v) - n.tocDo) * Math.min(1, dtKhung * 12);
      const di = n.tocDo > 0.5 && !n.chet;
      // khung goc cua game: di 0-1-2-3 (1 vong 4 khung ~ 1,15 o), dung 4-5 (tho cham)
      const phaCu = n.pha || 0;
      if (di) n.pha = phaCu + n.tocDo * dtKhung * 2.0;
      // v8h-88n: dang khoa muc tieu / vua ban -> khung NGAM cua game (nong chi vao dich); con lai -> khung dung tho
      const dichN = n.id === st.toi && st.ngam >= 0 && st.ng[st.ngam] && !st.ng[st.ngam].chet ? st.ng[st.ngam] : null;
      if (dichN) ngamTheo(n, viTriBan(dichN), t);
      const dangNgam = !n.chet && n.khung >= 6 && (dichN || t - n.banLuc < 1.5) && n.kNgam !== undefined;
      let k = dangNgam ? n.kNgam : (Math.floor(t / 0.42 + n.id * 0.37) % 2 === 0 ? 4 : 5);
      if (n.khung < 6) k = Math.min(k % 2, n.khung - 1);
      // buoc chan (khung 0 / 2) -> bui nho duoi chan (chi gan camera)
      if (di && Math.floor(n.pha) !== Math.floor(phaCu) && Math.floor(n.pha) % 2 === 0 && n.y - dat < 0.1 && camera.position.distanceToSquared(n.goc.position) < 400) HU.bui(new THREE.Vector3(n.x, dat + 0.05, n.z));
      const gi = Math.max(0, 1 - (t - n.banLuc) / 0.12);
      const sm = n.sprite.material;
      // mat nhin trai / phai theo camera (hinh goc ve quay phai); doi huong thi bop ngang roi lat (khong giat)
      // di thang vao / ra khoi camera (huong gan doc man hinh) thi giu nguyen mat cu -> khong lat qua lat lai
      const x1 = -Math.sin(n.gocY) * Math.cos(cam.yaw) + Math.cos(n.gocY) * Math.sin(cam.yaw);
      if (n.lat === undefined) n.lat = x1 < 0;
      if (!dangNgam && ((x1 < -0.25 && !n.lat) || (x1 > 0.25 && n.lat))) { n.lat = x1 < 0; n.latLuc = t; }
      const lat = n.lat;
      const quay = Math.min(1, (t - (n.latLuc ?? -9)) / 0.12);
      // (sx, sz) = ben phai man hinh; giat lui nguoc huong mat
      const sx = -Math.cos(cam.yaw), sz = Math.sin(cam.yaw);
      const lui = gi * 0.035 * (lat ? 1 : -1);
      // nhun buoc chan (khop nhip khung), co gian nhe theo buoc, tho khi dung, nhun nhe khi vua dung / vua dap dat
      const ty = Math.min(1, n.tocDo / 4);
      const nhun = di ? Math.abs(Math.sin(n.pha * Math.PI)) * 0.05 * ty : 0;
      const gian = di ? Math.cos(n.pha * Math.PI * 2) * 0.03 * ty : Math.sin(t * 2.4 + n.id) * 0.012;
      if (n.tocTruoc !== undefined && n.tocTruoc > 2.5 && n.tocDo < 1.2 && t - (n.dungLuc ?? -9) > 0.5) n.dungLuc = t;
      n.tocTruoc = n.tocDo;
      const dung = Math.max(0, 1 - (t - (n.dungLuc ?? -9)) / 0.22) * 0.06;
      const dap = Math.max(Math.max(0, 1 - (t - (n.dapLuc ?? -9)) / 0.16) * 0.12, dung);
      n.sprite.position.set(n.x + sx * lui, n.y + nhun, n.z + sz * lui);
      n.sprite.scale.set(n.fw * PX * (0.25 + 0.75 * quay) * (1 + dap - gian * 0.5), n.cao * (1 - dap + gian), 1);
      n.goc.position.set(n.x, n.y, n.z);
      if (n.chet) {
        const f = Math.min(1, (t - n.chetLuc) / 0.35);
        sm.rotation = (lat ? 1.45 : -1.45) * f * f;
        sm.opacity = 1 - 0.45 * f;
      } else {
        // nghieng nhe ve phia truoc khi chay
        const nghieng = di ? Math.min(1, n.tocDo / 5) * 0.07 : 0;
        n.nghieng = (n.nghieng || 0) + ((lat ? nghieng : -nghieng) - (n.nghieng || 0)) * Math.min(1, dtKhung * 10);
        sm.rotation = n.nghieng;
        if (n.tex) sm.opacity = 1;
      }
      const trung = t - n.dauLuc < 0.14;
      sm.color.setRGB(1, trung ? 0.4 : 1, trung ? 0.4 : 1);
      if (n.tex) {
        n.tex.repeat.x = (lat ? -1 : 1) / n.khung;
        n.tex.offset.x = lat ? (k + 1) / n.khung : k / n.khung;
      }
      // sung 3D: minh -> nong theo tam ngam (muc tieu dang khoa, khong co thi thang theo camera); nguoi khac -> huong phat ban cuoi
      if (n.sung) {
        let yM, pM = 0;
        if (n.id === st.toi) {
          const o = st.ngam >= 0 ? st.ng[st.ngam] : null;
          yM = cam.yaw;
          if (o && !o.chet) { const b = viTriBan(o), a = tuaSung(n, vTam); yM = Math.atan2(b.x - a.x, b.z - a.z); pM = Math.atan2(b.y - a.y, Math.hypot(b.x - a.x, b.z - a.z)); }
        } else { const lau = t - n.banLuc > 2.5; yM = lau ? n.gocY : (n.sMucY ?? n.gocY); pM = lau ? 0 : (n.sMucP || 0); }
        if (n.sY === undefined) { n.sY = yM; n.sP = pM; }
        let dy = yM - n.sY;
        dy = Math.atan2(Math.sin(dy), Math.cos(dy));
        const kS = Math.min(1, dtKhung * 16);
        n.sY += dy * kS; n.sP += (pM - n.sP) * kS;
        tuaSung(n, n.sung.position);
        n.sung.rotation.set(-n.sP, n.sY, 0);
        const tr = n.sung.userData.trong;
        tr.position.z = -gi * 0.07; tr.rotation.x = -gi * 0.09;
        n.sung.visible = !!n.tex && !n.chet;
      }
      // loe sung: dung dau nong sung
      const lm = n.loe.material;
      lm.opacity = gi;
      if (gi > 0) {
        dauNong(n, lat, n.loe.position);
        n.loe.scale.setScalar(0.45 + gi * 0.8);
      }
    }
    // nhan ten + thanh mau + bong chat (DOM)
    const dinh = n.b3 ? n.goc.position.y + n.b3.h + 0.2 : n.quai ? n.goc.position.y + n.quai.h + 0.15 : n.robot ? n.goc.position.y + 0.85 : n.y + (n.chet ? 0.5 : (n.caoThat || 1.6) + 0.12);
    vTam.set(n.x, dinh, n.z).project(camera);
    const hien = vTam.z < 1 && vTam.x > -1.2 && vTam.x < 1.2 && vTam.y > -1.2 && vTam.y < 1.2;
    const sx = (vTam.x * 0.5 + 0.5) * W, sy = (-vTam.y * 0.5 + 0.5) * H;
    const xa = camera.position.distanceTo(n.goc.position);
    if (hien && xa < 45 && !(n.robot && n.chet)) {
      n.nhan.style.display = 'block';
      n.nhan.style.transform = `translate(${sx | 0}px, ${sy | 0}px) translate(-50%, -100%)`;
      const noi = t - n.noiLuc < 0.5;
      const txt = (noi ? '🎤 ' : '') + n.ten;
      if (n.nhanChu.textContent !== txt) n.nhanChu.textContent = txt;
      n.nhan.classList.toggle('minh', n.id === st.toi);
      n.nhan.classList.toggle('ngam', n.id === st.ngam);
      const coMau = chien && n.id !== st.toi;
      n.thanh.style.display = coMau ? 'block' : 'none';
      if (coMau) {
        const pt = Math.max(0, Math.min(100, n.hp * 100 / (n.max || 1)));
        const w = pt.toFixed(0) + '%';
        if (n.thanhTrong.style.width !== w) {
          n.thanhTrong.style.width = w;
          n.thanhTrong.className = pt < 30 ? 'thap' : '';
        }
      }
      if (n.chatTxt && t - n.chatLuc < 5) {
        n.chat.style.display = 'block';
        n.chat.style.transform = `translate(${sx | 0}px, ${(sy - 30) | 0}px) translate(-50%, -100%)`;
      } else n.chat.style.display = 'none';
    } else {
      n.nhan.style.display = 'none';
      n.chat.style.display = 'none';
    }
  }
}

// ============================================================ loan chien: ngam, ban, mau, chet
const nutBan = document.getElementById('ban');
const nutChieu2 = document.getElementById('chieu2');
const vongNgam = document.getElementById('vongngam');
const tamNgam = document.getElementById('tamngam');
const hitMk = document.getElementById('hitmk');
const mucTen = document.getElementById('mucten');
const mauToi = document.getElementById('mautoi');
const mauToiTrong = document.getElementById('mautoitrong');
const mauToiSo = document.getElementById('mautoiso');
const dsHa = document.getElementById('dsha');
const manChet = document.getElementById('manchet');
const soBay = [];

function viTriBan(n) {
  // dau nong sung / tam ban cua 1 nguoi / robot (toa do the gioi)
  if (n.b3) return new THREE.Vector3(n.x, n.goc.position.y + (n.b3.bay || n.b3.h * 0.5), n.z);
  if (n.quai) return new THREE.Vector3(n.x, n.goc.position.y + n.quai.h * 0.45, n.z);
  if (n.robot) return new THREE.Vector3(n.x, n.goc.position.y, n.z);
  return new THREE.Vector3(n.x, n.y + (n.chet ? 0.3 : (n.caoThat || 1.6) * 0.45), n.z);
}

function timNgam() {
  const n = st.ng[st.toi];
  if (!n || n.chet) return -1;
  const fx = Math.sin(cam.yaw), fz = Math.cos(cam.yaw);
  const cu = st.ngam >= 0 ? st.ng[st.ngam] : null;
  // v8h-88g: ban THANG theo huong camera (tam ngam giua man hinh); chi tu ngam muc tieu nam trong non hep +-18 do phia truoc
  if (cu && !cu.chet && cu !== n) {
    const dx = cu.x - n.x, dz = cu.z - n.z, d = Math.hypot(dx, dz);
    if (d < 28 && d > 0.01 && (dx * fx + dz * fz) / d > 0.92 && chanDan(viTriBan(n), viTriBan(cu)) > 0.97) return cu.id;   // muc cu con trong non, khong bi che -> giu
  }
  let tot = -1, diem = 1e9;
  for (const o of st.ng) {
    if (!o || o === n || o.chet) continue;
    const dx = o.x - n.x, dz = o.z - n.z;
    const d = Math.hypot(dx, dz);
    if (d > 28 || d < 0.01) continue;
    const cos = (dx * fx + dz * fz) / d;
    if (cos < 0.95) continue;
    const s = d * (1 + (1 - cos) * 20);
    if (s < diem && chanDan(viTriBan(n), viTriBan(o)) > 0.97) { diem = s; tot = o.id; }
  }
  return tot;
}

// chieu 1 = dan chinh cua nhan vat (0,32 s), chieu 2 = dan thu 2 (bay vong cung, no to, hoi 1,1 s)
// v8h-88g: dan bay nhu that - gap tuong nha / mai / cay / da / doc nui thi dung lai (tra ve ti le doan duong 0..1, 1 = khong chan)
function chanDan(a, b, boDau = 0.35, cung = 0) {
  const dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
  const L = Math.hypot(dx, dy, dz);
  if (L < 0.05) return 1;
  const ds = [];
  const x0 = Math.min(a.x, b.x) - 6, x1 = Math.max(a.x, b.x) + 6, z0 = Math.min(a.z, b.z) - 6, z1 = Math.max(a.z, b.z) + 6;
  for (const c of vaCham) if (c.x > x0 && c.x < x1 && c.z > z0 && c.z < z1) ds.push(c);
  const N = Math.ceil(L / 0.18);
  for (let i = 1; i <= N; i++) {
    const f = i / N;
    if (f * L < boDau) continue;
    const x = a.x + dx * f, y = a.y + dy * f + 4 * cung * f * (1 - f), z = a.z + dz * f;
    if (y < nenTai(x, z) - 0.08) return f;
    for (const c of ds) {
      const ex = x - c.x, ez = z - c.z;
      if (c.nha) {
        const h = c.nha;
        if (ex * ex + ez * ez > 36) continue;
        const lx = (ex * h.cs + ez * h.sn) / h.s, lz = (-ex * h.sn + ez * h.cs) / h.s, ly = (y - h.y) / h.s;
        if (ly < -0.2 || ly > NHA_H + 2.0) continue;
        if (ly > NHA_H) { if (Math.abs(lx) < NHA_W / 2 + 0.35 && Math.abs(lz) < NHA_D / 2 + 0.35) return f; continue; }
        const r = 0.2;
        for (const [px1, pz1, px2, pz2] of h.nh.doan) {
          const vx = px2 - px1, vz = pz2 - pz1, l2 = vx * vx + vz * vz;
          const tt = Math.max(0, Math.min(1, ((lx - px1) * vx + (lz - pz1) * vz) / l2));
          const qx = px1 + vx * tt - lx, qz = pz1 + vz * tt - lz;
          if (qx * qx + qz * qz < r * r) return f;
        }
        // tuong tren khung cua
        if (Math.abs(lz - NHA_D / 2) < r && Math.abs(lx) < CUA_R / 2 && ly > CUA_C) return f;
        continue;
      }
      if (y - nenTai(c.x, c.z) > 4.5) continue;
      if (c.hx) {
        const qx = ex * c.cs + ez * c.sn, qz = -ex * c.sn + ez * c.cs;
        if (c.cong) { if (Math.abs(qz) < c.hz && Math.abs(qx) > 0.85 && Math.abs(qx) < c.hx) return f; continue; }
        if (Math.abs(qx) < c.hx && Math.abs(qz) < c.hz) return f;
        continue;
      }
      if (ex * ex + ez * ez < c.r * c.r) return f;
    }
  }
  return 1;
}

// dan phu theo cap: bay song song / toa nhe ben canh dan chinh, cung bi vat can chan
function danPhu(a, b, k, chieu, lv) {
  if (chieu !== 1 || lv < 5) return;
  const dx = b.x - a.x, dz = b.z - a.z, L = Math.hypot(dx, dz) || 1;
  const px = -dz / L, pz = dx / L;
  const lech = lv >= 10 ? [-1, 1] : [1];
  for (const s of lech) {
    // v8h-88j: vien phu cung ra tu DAU NONG (khong ra ben hong), toa nhe ~2 do
    const a2 = new THREE.Vector3(a.x, a.y, a.z);
    const toa = 0.035 * s * L;
    const b2 = new THREE.Vector3(b.x + px * toa, b.y, b.z + pz * toa);
    const f = chanDan(a2, b2);
    if (f < 1) b2.lerpVectors(a2, b2, f);
    HU.ban(a2, b2, false, f < 1 ? () => HU.bui(b2) : null, k.nv >= 0 && k.nv < 10 ? k.nv : -1, 1);
  }
}

function ban(chieu = 1) {
  const n = st.ng[st.toi];
  if (!n || n.chet || st.kieu !== 1) return;
  const t = performance.now() / 1000;
  if (chieu === 2) {
    const con2 = hoiChieu2(capCua(n)) - (t - (st.banLuc2 ?? -9));
    if (con2 > 0) {
      // dang hoi chieu: con duoi 0,35 s thi nho lenh, het hoi la ban ngay; con lau thi rung nut bao
      if (con2 < 0.35) st.choBan2 = true;
      else { nutChieu2.classList.remove('lac'); void nutChieu2.offsetWidth; nutChieu2.classList.add('lac'); }
      return;
    }
    if (t - st.banLuc < 0.15) { st.choBan2 = true; return; }
    st.choBan2 = false;
    st.banLuc2 = t;
    nutChieu2.classList.remove('hoi'); void nutChieu2.offsetWidth; nutChieu2.classList.add('hoi');
  } else if (t - st.banLuc < 0.28) { if (!st.banGiu && !(st.phim & 16)) st.choBan1 = true; return; }   // bam som: nho lenh, du nhip la ban ngay
  st.choBan1 = false;
  st.banLuc = t;
  n.banLuc = t;
  let dx, dz, dy, muc = st.ngam;
  const o = muc >= 0 ? st.ng[muc] : null;
  if (o && !o.chet) {
    const a = viTriBan(n), b = viTriBan(o);
    dx = b.x - a.x; dz = b.z - a.z; dy = b.y - a.y;
  } else {
    muc = -1;
    dx = Math.sin(cam.yaw); dz = Math.cos(cam.yaw); dy = 0;
  }
  const l = Math.hypot(dx, dz, dy) || 1;
  dx /= l; dz /= l; dy /= l;
  // quay mat ve huong ban NGAY (khong xoay tu tu) -> dan ra dung nong sung
  const gocBan = Math.atan2(dx, dz);
  n.h = (Math.round(gocBan / (Math.PI * 2) * 256) % 256 + 256) % 256;
  n.gocY = gocBan;
  n.sY = gocBan; n.sP = Math.asin(Math.max(-1, Math.min(1, dy)));   // nong sung chi dung huong ban ngay luc bam
  st.banGoc = gocBan;
  // ve dan ngay tu dau nong (server chi bao trung / truot)
  // ban gan nhu thang vao man hinh -> giu mat cu (khong lat qua lat lai moi phat)
  const x1b = -Math.sin(gocBan) * Math.cos(cam.yaw) + Math.cos(gocBan) * Math.sin(cam.yaw);
  let lat = n.lat;
  if (lat === undefined || Math.abs(x1b) > 0.3) lat = x1b < 0;
  if (n.lat !== lat) { n.lat = lat; n.latLuc = t; }
  if (n.nong) { ngamTheo(n, o && !o.chet ? viTriBan(o) : new THREE.Vector3(n.x + dx * 26, n.y + 0.7 + dy * 26, n.z + dz * 26), t); lat = n.lat; }
  const a = dauNong(n, lat, new THREE.Vector3());
  let b;
  if (o && !o.chet) b = viTriBan(o);
  else b = new THREE.Vector3(n.x + dx * 26, a.y + dy * 26, n.z + dz * 26);   // chum ve dung duong tam ngam
  // gap vat can -> dan dung o vat can, no bui tai cho, khong trung ai
  const fc = chanDan(a, b, 0.35, cungDan(chieu, a.distanceTo(b)));
  const chan = fc < 1;
  if (chan) { b.lerpVectors(a, b, fc); muc = -1; }
  // hang doi dan cua minh (da ve ngay luc bam); server bao trung / truot thi lay ra theo thu tu
  if (!st.danToi) st.danToi = [];
  st.danToi.push({luc: t, het: Math.max(0.05, a.distanceTo(b) / TOC_DAN[chieu === 2 ? 1 : 0]), chan});
  if (st.danToi.length > 8) st.danToi.shift();
  HU.ban(a, b, false, chan ? () => { HU.chop(b, 0xd8c8a8, 0.5, 14); HU.bui(b); HU.bui(b); } : null, n.nv >= 0 && n.nv < 10 ? n.nv : -1, chieu);
  danPhu(a, b, n, chieu, capCua(n));
  HU.rung(chieu === 2 ? 0.18 : 0.04);
  // chieu 2: cong 4000 vao dy (server v8h-88g tach ra)
  dang({t: 'ban', dx: Math.round(dx * 1000), dz: Math.round(dz * 1000), dy: Math.round(dy * 1000) + (chieu === 2 ? 4000 : 0), muc});
}

function soBayLen(p, s, mau) {
  const d = document.createElement('div');
  d.className = 'sobay';
  d.textContent = s;
  d.style.color = mau;
  lop.appendChild(d);
  soBay.push({d, p: p.clone(), t: performance.now() / 1000});
}

function veChien(t, dt) {
  HU.capNhat(dt);
  const W = window.innerWidth, H = window.innerHeight;
  for (let i = soBay.length - 1; i >= 0; i--) {
    const s = soBay[i];
    const f = (t - s.t) / 0.9;
    if (f >= 1) { s.d.remove(); soBay.splice(i, 1); continue; }
    vTam.set(s.p.x, s.p.y + f * 1.1, s.p.z).project(camera);
    if (vTam.z >= 1) { s.d.style.display = 'none'; continue; }
    s.d.style.display = 'block';
    s.d.style.opacity = String(1 - f * f);
    s.d.style.transform = `translate(${((vTam.x * 0.5 + 0.5) * W) | 0}px, ${((-vTam.y * 0.5 + 0.5) * H) | 0}px) translate(-50%, -50%) scale(${1.25 - f * 0.35})`;
  }
  if (st.kieu !== 1) { vongNgam.style.display = 'none'; tamNgam.style.display = 'none'; return; }
  {
    const n0 = st.ng[st.toi];
    if (n0 && !n0.chet) {
      const mtN = st.ngam >= 0 ? st.ng[st.ngam] : null;
      if (mtN && !mtN.chet) vDau.copy(viTriBan(mtN));
      else { const ax = n0.x + Math.sin(cam.yaw) * 7, az = n0.z + Math.cos(cam.yaw) * 7; vDau.set(ax, Math.max(nenTai(ax, az), n0.y - 1.5) + 0.7, az); }
      vDau.project(camera);
      if (vDau.y > 0.72) vDau.y = 0.72;   // khong bao gio len sat mep tren / len troi
      tamNgam.style.display = vDau.z < 1 ? 'block' : 'none';
      tamNgam.style.transform = `translate(${((vDau.x * 0.5 + 0.5) * W) | 0}px, ${((-vDau.y * 0.5 + 0.5) * H) | 0}px) translate(-50%, -50%)`;
      tamNgam.classList.toggle('khoa', st.ngam >= 0);
      // v8h-88g: bang muc tieu dang ngam (ten + mau) ngay duoi thanh mau cua minh
      const mt = st.ngam >= 0 ? st.ng[st.ngam] : null;
      if (mt && !mt.chet) {
        const pt = Math.max(0, Math.min(100, mt.hp * 100 / (mt.max || 1)));
        const chu = '🎯 ' + mt.ten + '  ' + Math.max(0, mt.hp) + ' / ' + mt.max;
        if (mucTen.firstChild.textContent !== chu) mucTen.firstChild.textContent = chu;
        mucTen.lastChild.firstChild.style.width = pt + '%';
        mucTen.style.display = 'block';
      } else mucTen.style.display = 'none';
    } else { tamNgam.style.display = 'none'; mucTen.style.display = 'none'; }
  }
  st.ngam = timNgam();
  const o = st.ngam >= 0 ? st.ng[st.ngam] : null;
  if (o) {
    vDau.copy(viTriBan(o)).project(camera);
    if (vDau.z < 1) {
      vongNgam.style.display = 'block';
      vongNgam.style.transform = `translate(${((vDau.x * 0.5 + 0.5) * W) | 0}px, ${((-vDau.y * 0.5 + 0.5) * H) | 0}px) translate(-50%, -50%) rotate(${(t * 90) % 360}deg)`;
    } else vongNgam.style.display = 'none';
  } else vongNgam.style.display = 'none';
  if (st.banGiu || (st.phim & 16) || st.choBan1) ban();
  if (st.choBan2) ban(2);
  // man chet
  const n = st.ng[st.toi];
  if (n && n.chet) {
    const con = Math.max(0, Math.ceil(4 - (t - n.chetLuc)));
    manChet.style.display = 'flex';
    const s = con > 0 ? 'Hồi sinh sau ' + con + ' giây' : 'Đang hồi sinh...';
    const el = manChet.lastElementChild;
    if (el.textContent !== s) el.textContent = s;
  } else manChet.style.display = 'none';
}

// ---- v8h-88g: cap 1..15 (server gui qua mau toi da = 100 + 10 x (cap - 1))
function capCua(n) { return !n || n.robot ? 0 : Math.max(1, Math.min(15, 1 + Math.round(((n.max || 100) - 100) / 10))); }
function hoiChieu2(lv) { return 6 - (Math.max(1, lv) - 1) * 4 / 14; }
function hienMauToi() {
  const n = st.ng[st.toi];
  if (!n || st.kieu !== 1) { mauToi.style.display = 'none'; return; }
  mauToi.style.display = 'block';
  const pt = Math.max(0, Math.min(100, n.hp * 100 / (n.max || 1)));
  mauToiTrong.style.width = pt + '%';
  mauToiTrong.className = pt < 30 ? 'thap' : '';
  mauToiSo.textContent = 'Cấp ' + capCua(n) + ' · ' + Math.max(0, n.hp) + ' / ' + n.max;
  const lv = capCua(n);
  if (st.capToi && lv > st.capToi) {
    // len cap: no vang quanh nhan vat + thong bao
    HU.noChieu2(new THREE.Vector3(n.x, n.y + 0.8, n.z), 0xffd34a);
    bao('Lên cấp ' + lv + '! Hồi chiêu 2: ' + hoiChieu2(lv).toFixed(1) + ' giây' + (lv >= 5 && st.capToi < 5 ? ' · Chiêu 1 bắn 2 viên' : '') + (lv >= 10 && st.capToi < 10 ? ' · Chiêu 1 bắn 3 viên' : '') + (lv >= 8 && st.capToi < 8 ? ' · Chiêu 2 nổ lan' : ''), 4);
  }
  st.capToi = lv;
  nutChieu2.style.setProperty('--hoi', hoiChieu2(lv).toFixed(2) + 's');
}

function ghiHa(s, cuaToi) {
  const d = document.createElement('div');
  d.textContent = s;
  if (cuaToi) d.className = 'toi';
  dsHa.prepend(d);
  while (dsHa.children.length > 4) dsHa.lastChild.remove();
  setTimeout(() => d.classList.add('mo'), 4200);
  setTimeout(() => d.remove(), 5000);
}

const nhanVatEl = [];
function veNhanVat() {
  const W = window.innerWidth, H = window.innerHeight;
  while (nhanVatEl.length < nhan3d.length) {
    const d = document.createElement('div');
    d.className = 'nhanvat';
    lop.appendChild(d);
    nhanVatEl.push(d);
  }
  nhan3d.forEach((v, k) => {
    const d = nhanVatEl[k];
    vTam.copy(v.pos).project(camera);
    const xa = camera.position.distanceTo(v.pos);
    if (vTam.z < 1 && Math.abs(vTam.x) < 1.1 && Math.abs(vTam.y) < 1.1 && xa < 40) {
      d.style.display = 'block';
      d.style.transform = `translate(${((vTam.x * 0.5 + 0.5) * W) | 0}px, ${((-vTam.y * 0.5 + 0.5) * H) | 0}px) translate(-50%, -100%)`;
      d.textContent = v.ten;
      d.className = 'nhanvat' + (v.loai === 7 ? ' cong' : '');
    } else d.style.display = 'none';
  });
}

function khungHinh() {
  requestAnimationFrame(khungHinh);
  const bay = performance.now() / 1000;
  const dt = Math.min(0.1, bay - truoc);
  truoc = bay;
  GIO.thoi.value = bay;
  if (!st.map) { return; }
  dtKhung = dt;
  capNhat(dt, bay);
  const n = st.ng[st.toi];
  if (n) {
    capNhatNha(dt, bay, n);
    MT.capNhat(bay, dt, n.x, n.y, n.z);
    // v8h-88g: ten khu vuc theo vi tri (hien canh ten khu + bao khi sang vung moi)
    if (st.kieu === 1 && st.map.w >= 150) {
      const rx = n.x - st.map.w / 2, rz = n.z - st.map.h / 2, rr = Math.hypot(rx, rz);
      const vung = rr < 13 ? 'Quảng trường' : Math.hypot(rx - 44, rz + 50) < 24 ? 'Núi Đá' : Math.hypot(rx + 52, rz + 40) < 20 ? 'Đồi Tây' : Math.hypot(rx + 44, rz - 42) < 17 ? 'Hồ Lớn' : Math.hypot(rx - 48, rz - 46) < 14 ? 'Hồ Nhỏ'
        : rr < 42 ? 'Làng' : rr < 62 ? 'Rừng săn' : 'Vùng hoang dã';
      if (vung !== st.vung) {
        if (st.vung) bao('Vào khu: ' + vung + (vung === 'Rừng săn' || vung === 'Vùng hoang dã' ? ' (có boss)' : ''), 2.5);
        st.vung = vung;
        document.getElementById('khu').textContent = st.tenKhu + ' · ' + vung;
      }
    }
    const kcMuc = nhaTrong ? Math.min(cam.kc, 5.4) : cam.kc;
    cam.kcHien = (cam.kcHien || kcMuc) + (kcMuc - (cam.kcHien || kcMuc)) * Math.min(1, dt * 4);
    // quan tinh xoay camera sau khi tha tay
    if (keo.id < 0 && (cam.quanY || cam.quanP)) {
      cam.yaw += (cam.quanY || 0) * dt;
      cam.pitch = Math.max(0.12, Math.min(1.25, cam.pitch + (cam.quanP || 0) * dt));
      const tat = Math.exp(-dt * 5);
      cam.quanY = Math.abs(cam.quanY * tat) < 0.02 ? 0 : cam.quanY * tat;
      cam.quanP = Math.abs(cam.quanP * tat) < 0.02 ? 0 : cam.quanP * tat;
    } else if (keo.id >= 0) { cam.quanY = cam.quanP = 0; }
    // diem nhin theo mem, nhin truoc theo huong chay
    const mx0 = n.x + (toi.vx || 0) * 0.18, mz0 = n.z + (toi.vz || 0) * 0.18;
    if (!cam.mucDat) { cam.muc.set(mx0, n.y + 0.9, mz0); cam.mucDat = true; }
    const km = Math.min(1, dt * 9);
    cam.muc.x += (mx0 - cam.muc.x) * km; cam.muc.z += (mz0 - cam.muc.z) * km; cam.muc.y += (n.y + 0.9 - cam.muc.y) * Math.min(1, dt * 7);
    const cp = Math.cos(cam.pitch), sp = Math.sin(cam.pitch);
    // v8h-88h: nha chan tam nhin -> camera NANG LEN nhin qua mai (khong dí sat vao lung nhan vat, khong cat nha)
    const doChan = (tam) => {
      for (let k = 1; k <= 16; k++) {
        const f = k / 16;
        const px = cam.muc.x + (tam.x - cam.muc.x) * f, py = cam.muc.y + (tam.y - cam.muc.y) * f, pz = cam.muc.z + (tam.z - cam.muc.z) * f;
        for (const h of nhaDs) {
          if (h.trong) continue;
          const dx = px - h.x, dz = pz - h.z;
          if (dx * dx + dz * dz > 90) continue;
          const ox = n.x - h.x, oz = n.z - h.z;
          const nlx = (ox * h.cs + oz * h.sn) / h.s, nlz = (-ox * h.sn + oz * h.cs) / h.s;
          const satNha = Math.abs(nlx) < NHA_W / 2 + 1.1 && Math.abs(nlz) < NHA_D / 2 + 1.15;
          const le = satNha ? 0.2 : 1.0;
          const lx = (dx * h.cs + dz * h.sn) / h.s, lz = (-dx * h.sn + dz * h.cs) / h.s;
          if (Math.abs(lx) < NHA_W / 2 + le && Math.abs(lz) < NHA_D / 2 + le && py < h.y + 4.8 * h.s) return (k - 1) / 16;
        }
      }
      return 1;
    };
    const datCam = (pitch) => {
      const c2 = Math.cos(pitch), s2 = Math.sin(pitch);
      tamCam.set(cam.muc.x - Math.sin(cam.yaw) * c2 * cam.kcHien, cam.muc.y + s2 * cam.kcHien, cam.muc.z - Math.cos(cam.yaw) * c2 * cam.kcHien);
      const d0 = nenTai(tamCam.x, tamCam.z) + 0.6;
      if (tamCam.y < d0) tamCam.y = d0;
    };
    const pitchGoc = nhaTrong ? Math.max(cam.pitch, 0.78) : cam.pitch;
    datCam(pitchGoc);
    const fGoc = nhaTrong ? 1 : doChan(tamCam);
    // bi chan cang gan thi nang cang nhieu; nang nhanh (6/s), ha cham (0,9/s) -> khong giat len xuong
    const nangMuc = fGoc < 1 ? Math.min(1, Math.max(0, 1.15 - fGoc)) : 0;
    cam.nang = (cam.nang || 0) + (nangMuc - (cam.nang || 0)) * Math.min(1, dt * (nangMuc > (cam.nang || 0) ? 6 : 0.9));
    let fTot = 1;
    if (cam.nang > 0.01) { datCam(Math.min(1.32, pitchGoc + cam.nang * 0.95)); fTot = doChan(tamCam); }
    // kc thuc = kcHien * f; f muot: gap vat can thu vao nhanh (12/s), het vat can nha ra cham (2,5/s)
    // khong cat nha de nhin xuyen nua (nhin nhu nha bien mat): camera chi rut lai gan, toi thieu 2,4 o
    const fMuc = Math.max(fTot, Math.min(1, 4.5 / cam.kcHien));
    cam.fHien = cam.fHien === undefined ? fMuc : cam.fHien + (fMuc - cam.fHien) * Math.min(1, dt * (fMuc < cam.fHien ? 12 : 2.5));
    if (cam.fHien < 0.999) tamCam.lerpVectors(cam.muc, tamCam, cam.fHien);
    // khong bao gio de camera thap hon san nha / nen da / mat dat (tranh nhin vao trong nen khi vua ra khoi nha)
    const dat2 = nenTai(tamCam.x, tamCam.z) + 0.6;
    if (tamCam.y < dat2) tamCam.y = dat2;
    camera.position.lerp(tamCam, Math.min(1, dt * 10));
    // rung man hinh khi ban / no / trung don (tat dan nhanh)
    if (rungMH > 0.002) {
      camera.position.x += (Math.random() - 0.5) * rungMH * 0.5;
      camera.position.y += (Math.random() - 0.5) * rungMH * 0.5;
      camera.position.z += (Math.random() - 0.5) * rungMH * 0.5;
      rungMH *= Math.exp(-dt * 12);
    }
    camera.lookAt(cam.muc);
    // bong do theo nguoi choi
    nang.target.position.set(n.x, n.y, n.z);
    nang.position.set(n.x + sun.x * 60, n.y + sun.y * 60, n.z + sun.z * 60);
  }
  for (const mm of mayLop) mm.material.map.offset.set(bay * 0.0018, bay * 0.0011);
  for (const f of dongVat) f(bay);
  veNguoi(bay);
  veChien(bay, dt);
  veNhanVat();
  // nut dung do vat
  const g = vatGan();
  if (g !== st.ganVat) {
    st.ganVat = g;
    const v = nhan3d.find((q) => q.i === g);
    nutDung.style.display = v ? 'block' : 'none';
    if (v) nutDung.textContent = (v.loai === 6 || v.ten === 'Bầu Cua' ? 'Vào ' : 'Đi ') + v.ten;
  }
  composer.render();
  if (++fpsDem >= 30) { fps = fpsDem / (bay - fpsLuc); fpsDem = 0; fpsLuc = bay; doChatLuong(); }
}

// do phan giai dong: HD toi 2x, may khong kip 45 hinh/giay thi ha tung buoc 0,25 (giu muot), du suc thi nang lai
let mucCL = 2, duSuc = 0;
function datDPR(v) {
  DPR = v;
  renderer.setPixelRatio(v);
  composer.setPixelRatio(v);
  datCo();
}
function doChatLuong() {
  if (window.__KHOA_CL) return;
  if (fps < 45 && DPR > 1.001) { datDPR(Math.max(1, DPR - 0.25)); duSuc = 0; return; }
  if (fps > 57 && DPR < DPR_MAX - 0.001) { if (++duSuc >= 4) { datDPR(Math.min(DPR_MAX, DPR + 0.25)); duSuc = 0; } return; }
  duSuc = 0;
  if (fps < 24 && mucCL > 0) {
    mucCL--;
    if (mucCL === 1) { bloom.enabled = false; }
    if (mucCL === 0) { nang.shadow.mapSize.set(1024, 1024); nang.shadow.map && nang.shadow.map.dispose(); nang.shadow.map = null; }
    datCo();
  }
}

// ============================================================ giao dien cham
const can = {on: false, id: -1, x0: 0, y0: 0, dx: 0, dy: 0};
const nutDung = document.getElementById('dung');
const dsChat = document.getElementById('dschat');
const thongBao = document.getElementById('tb');
let tbLuc = 0;

function bao(s, giay = 3.5) {
  thongBao.textContent = s;
  thongBao.style.display = 'block';
  tbLuc = performance.now();
  setTimeout(() => { if (performance.now() - tbLuc >= giay * 1000 - 50) thongBao.style.display = 'none'; }, giay * 1000);
}

function datCo() {
  const w = window.innerWidth, h = window.innerHeight;
  renderer.setSize(w, h);
  composer.setSize(w, h);
  camera.aspect = w / h;
  camera.updateProjectionMatrix();
}
window.addEventListener('resize', datCo);

const vungCan = document.getElementById('can'), nuoCan = document.getElementById('nuocan');
const keo = {id: -1, x: 0, y: 0, tong: 0, haiNgon: null};

khung.addEventListener('pointerdown', (e) => {
  khung.setPointerCapture(e.pointerId);
  if (keo.id >= 0 && keo.id !== e.pointerId) {
    keo.haiNgon = {id: e.pointerId, x: e.clientX, y: e.clientY, d0: Math.hypot(e.clientX - keo.x, e.clientY - keo.y), kc0: cam.kc};
    return;
  }
  keo.id = e.pointerId;
  keo.x = e.clientX;
  keo.y = e.clientY;
  keo.tong = 0;
});
khung.addEventListener('pointermove', (e) => {
  if (keo.haiNgon && (e.pointerId === keo.haiNgon.id || e.pointerId === keo.id)) {
    if (e.pointerId === keo.haiNgon.id) { keo.haiNgon.x = e.clientX; keo.haiNgon.y = e.clientY; } else { keo.x = e.clientX; keo.y = e.clientY; }
    const d = Math.hypot(keo.haiNgon.x - keo.x, keo.haiNgon.y - keo.y);
    cam.kc = Math.max(4, Math.min(18, keo.haiNgon.kc0 * keo.haiNgon.d0 / Math.max(10, d)));
    keo.tong = 99;
    return;
  }
  if (e.pointerId !== keo.id) return;
  const dx = e.clientX - keo.x, dy = e.clientY - keo.y;
  keo.tong += Math.abs(dx) + Math.abs(dy);
  if (keo.tong > 6) {
    cam.yaw -= dx * 0.0065;
    cam.pitch = Math.max(0.12, Math.min(1.25, cam.pitch + dy * 0.004));
    // van toc keo (cho quan tinh khi tha tay)
    const tn = performance.now();
    const dtk = Math.max(8, tn - (keo.luc || tn - 16));
    keo.vy = -dx * 0.0065 / dtk * 1000 * 0.6 + (keo.vy || 0) * 0.4;
    keo.vp = dy * 0.004 / dtk * 1000 * 0.6 + (keo.vp || 0) * 0.4;
    keo.luc = tn;
  }
  keo.x = e.clientX;
  keo.y = e.clientY;
});
function nhaKeo(e) {
  if (keo.haiNgon && e.pointerId === keo.haiNgon.id) { keo.haiNgon = null; return; }
  if (e.pointerId !== keo.id) return;
  if (keo.tong <= 6) chamDat(e.clientX, e.clientY);
  else if (performance.now() - (keo.luc || 0) < 60) { cam.quanY = keo.vy || 0; cam.quanP = keo.vp || 0; }
  keo.vy = keo.vp = 0;
  keo.id = -1;
  keo.haiNgon = null;
}
khung.addEventListener('pointerup', nhaKeo);
khung.addEventListener('pointercancel', nhaKeo);
khung.addEventListener('wheel', (e) => { cam.kc = Math.max(4, Math.min(18, cam.kc + e.deltaY * 0.01)); }, {passive: true});

const ray = new THREE.Raycaster();
function chamDat(x, y) {
  if (!diaHinh) return;
  const v = new THREE.Vector2(x / window.innerWidth * 2 - 1, -(y / window.innerHeight) * 2 + 1);
  ray.setFromCamera(v, camera);
  // bam ten do vat
  let tot = null, bd = 40 * 40;
  for (const q of nhan3d) {
    vTam.copy(q.pos).project(camera);
    const sx = (vTam.x * 0.5 + 0.5) * window.innerWidth, sy = (-vTam.y * 0.5 + 0.5) * window.innerHeight;
    const d = (sx - x) ** 2 + (sy - y) ** 2;
    if (vTam.z < 1 && d < bd) { bd = d; tot = q; }
  }
  if (tot) {
    toi.dichX = tot.x;
    toi.dichZ = tot.z + 2.0;
    toi.vatToi = tot.i;
    return;
  }
  const hit = ray.intersectObject(diaHinh, false)[0];
  if (hit) {
    toi.dichX = hit.point.x;
    toi.dichZ = hit.point.z;
    toi.vatToi = -1;
    // vong cham
    vongCham.position.set(hit.point.x, hit.point.y + 0.05, hit.point.z);
    vongCham.visible = true;
    vongCham.userData.t = performance.now();
  }
}
const vongCham = new THREE.Mesh(new THREE.RingGeometry(0.3, 0.42, 24), new THREE.MeshBasicMaterial({color: 0xffe27a, transparent: true, opacity: 0.8, depthWrite: false}));
vongCham.rotation.x = -Math.PI / 2;
vongCham.visible = false;
scene.add(vongCham);
dongVat.push(() => {});
setInterval(() => { if (vongCham.visible && performance.now() - vongCham.userData.t > 900) vongCham.visible = false; }, 200);

// can dieu khien: cham bat ky dau o goc trai duoi -> can hien ngay duoi ngon tay (can noi), keo tu do, co vung chet nho
function batCan(e, giuaX, giuaY) {
  can.on = true;
  can.id = e.pointerId;
  can.x0 = giuaX;
  can.y0 = giuaY;
  const r = vungCan.getBoundingClientRect();
  vungCan.style.transform = `translate(${giuaX - (r.left + r.width / 2) + (can.lechX || 0)}px, ${giuaY - (r.top + r.height / 2) + (can.lechY || 0)}px)`;
  can.lechX = giuaX - (r.left + r.width / 2) + (can.lechX || 0);
  can.lechY = giuaY - (r.top + r.height / 2) + (can.lechY || 0);
  vungCan.classList.add('dang');
  moveCan(e);
}
vungCan.addEventListener('pointerdown', (e) => {
  e.stopPropagation();
  vungCan.setPointerCapture(e.pointerId);
  const r = vungCan.getBoundingClientRect();
  batCan(e, r.left + r.width / 2, r.top + r.height / 2);
});
// vung trong ben trai duoi (khong trung nut) cung bat can
khung.addEventListener('pointerdown', (e) => {
  if (can.on || e.pointerType === 'mouse') return;
  if (e.clientX < window.innerWidth * 0.42 && e.clientY > window.innerHeight * 0.55) {
    e.stopImmediatePropagation();
    khung.setPointerCapture(e.pointerId);
    batCan(e, e.clientX, e.clientY);
  }
}, true);
khung.addEventListener('pointermove', (e) => { if (can.on && e.pointerId === can.id) { e.stopImmediatePropagation(); moveCan(e); } }, true);
function moveCan(e) {
  if (!can.on || e.pointerId !== can.id) return;
  const R = vungCan.clientWidth / 2;
  let dx = (e.clientX - can.x0) / R, dy = (e.clientY - can.y0) / R;
  let l = Math.hypot(dx, dy);
  if (l > 1) { dx /= l; dy /= l; l = 1; }
  // vung chet 12%, sau do tang deu -> di cham / chay nhanh theo do keo
  const k = l < 0.12 ? 0 : (l - 0.12) / 0.88 / l;
  can.dx = dx * k;
  can.dy = dy * k;
  nuoCan.style.transform = `translate(${dx * R * 0.6}px, ${dy * R * 0.6}px)`;
}
vungCan.addEventListener('pointermove', moveCan);
function nhaCan(e) {
  if (e.pointerId !== can.id) return;
  can.on = false;
  can.id = -1;
  can.dx = can.dy = 0;
  can.lechX = can.lechY = 0;
  nuoCan.style.transform = '';
  vungCan.style.transform = '';
  vungCan.classList.remove('dang');
}
vungCan.addEventListener('pointerup', nhaCan);
vungCan.addEventListener('pointercancel', nhaCan);
khung.addEventListener('pointerup', (e) => { if (e.pointerId === can.id) { e.stopImmediatePropagation(); nhaCan(e); } }, true);
khung.addEventListener('pointercancel', (e) => { if (e.pointerId === can.id) { e.stopImmediatePropagation(); nhaCan(e); } }, true);

function nut(id, fn) {
  const el = document.getElementById(id);
  el.addEventListener('pointerdown', (e) => { e.stopPropagation(); });
  el.addEventListener('click', (e) => { e.stopPropagation(); fn(); });
  return el;
}
nut('nhay', () => { st.nhay = true; });
nut('dung', () => { const g = vatGan(); if (g >= 0) dang({t: 'bam', i: g}); });
nut('chat', () => { dang({t: 'chat'}); });
nut('loa', () => { dang({t: 'loa'}); });
nut('mic', () => { dang({t: 'mic'}); });
nut('roi', () => { dang({t: 'roi'}); });
const nutLoa = document.getElementById('loa'), nutMic = document.getElementById('mic');
window.addEventListener('keydown', (e) => {
  phimGo[e.code] = true;
  if (e.code === 'Space') st.nhay = true;
  if (e.code === 'KeyE') { const g = vatGan(); if (g >= 0) dang({t: 'bam', i: g}); }
  if (e.code === 'KeyF') { st.banGiu = true; nutBan.classList.add('giu'); }
  if (e.code === 'KeyG' || e.code === 'KeyQ') ban(2);
});
window.addEventListener('keyup', (e) => { phimGo[e.code] = false; if (e.code === 'KeyF') { st.banGiu = false; nutBan.classList.remove('giu'); } });
// nut Ban: giu de ban lien
nutChieu2.addEventListener('pointerdown', (e) => { e.stopPropagation(); e.preventDefault(); ban(2); });
nutBan.addEventListener('pointerdown', (e) => { e.stopPropagation(); e.preventDefault(); st.banGiu = true; ban(); nutBan.classList.add('giu'); });
for (const ev of ['pointerup', 'pointercancel', 'pointerleave']) nutBan.addEventListener(ev, () => { st.banGiu = false; nutBan.classList.remove('giu'); });

function hienNut() {
  nutLoa.classList.toggle('tat', !st.loa);
  nutMic.classList.toggle('bat', st.mic);
  nutMic.classList.toggle('khoa', !st.micBat);
  nutMic.style.setProperty('--muc', (st.mic ? Math.min(100, st.mucMic * 2) : 0) + '%');
}

function ghiChat(s) {
  st.chat.push(s);
  while (st.chat.length > 5) st.chat.shift();
  dsChat.innerHTML = '';
  for (const c of st.chat) {
    const d = document.createElement('div');
    d.textContent = c;
    dsChat.appendChild(d);
  }
}

// ============================================================ nhan tu game
function nhan(o) {
  if (typeof o === 'string') o = JSON.parse(o);
  switch (o.t) {
    case 'map': {
      st.map = o;
      st.toi = o.toi;
      st.tenKhu = o.ten;
      st.micBat = o.mic !== 0;
      st.kieu = o.kieu || 0;
      nutBan.style.display = st.kieu === 1 ? 'flex' : 'none';
      nutChieu2.style.display = st.kieu === 1 ? 'flex' : 'none';
      dsHa.textContent = '';
      document.getElementById('khu').textContent = o.ten;
      for (let i = 0; i < MAX; i++) xoaNguoi(i);
      if (diaHinh) { scene.remove(diaHinh); diaHinh.geometry.dispose(); }
      if (nuocMat) { scene.remove(nuocMat); }
      // v8h-88h: rung day phia ngoai lang - sinh o MAY KHACH theo hat giong co dinh (moi may giong het nhau, khong ton goi tin)
      if (o.w >= 150 && !o.daRung) {
        o.daRung = true;
        const W0 = o.w, H0 = o.h, cx = W0 / 2, cz = H0 / 2;
        const chiem = new Uint8Array(W0 * H0);
        for (const v of o.vat) {
          const vx = Math.floor(v[1] / 16), vz = Math.floor(v[2] / 16), bk = v[0] === 3 ? 5 : (v[0] === 7 || v[0] === 6 || v[0] === 8 ? 3 : 1);
          for (let a = -bk; a <= bk; a++) for (let b = -bk; b <= bk; b++) { const x = vx + a, z = vz + b; if (x >= 0 && z >= 0 && x < W0 && z < H0) chiem[z * W0 + x] = 1; }
        }
        let hg = 88160;
        const rd = () => { hg = (hg * 1664525 + 1013904223) >>> 0; return hg / 4294967296; };
        // mat do theo "dam rung" (nhieu tan so thap) -> co bai trong, co loi mon de di san
        const dam = (x, z) => Math.sin(x * 0.11 + 1.3) * Math.cos(z * 0.13 - 0.7) + Math.sin((x + z) * 0.05) * 0.6;
        let them = 0;
        for (let z = 3; z < H0 - 3; z++) for (let x = 3; x < W0 - 3; x++) {
          const r = rd(), r2 = rd(), r3 = rd();
          if (o.loai[z * W0 + x] !== 2 || chiem[z * W0 + x]) continue;
          const d = Math.hypot(x - cx, z - cz);
          if (d < 40) continue;
          const md = dam(x, z) > 0.15 ? 0.2 : 0.025;
          if (r > md) continue;
          o.vat.push([r2 < 0.55 ? 9 : (r2 < 0.85 ? 1 : 4), x * 16 + Math.floor(r3 * 16), z * 16 + Math.floor(r * 400) % 16, Math.floor(r2 * 256), 9 + Math.floor(r3 * 7), '']);
          chiem[z * W0 + x] = 1; if (x + 1 < W0) chiem[z * W0 + x + 1] = 1; if (z + 1 < H0) chiem[(z + 1) * W0 + x] = 1;
          them++;
        }
      }
      taoDiaHinh(o);
      taoDoVat(o);
      MT.datMap(o.w, o.h);
      const n = st.ng[o.toi] = taoNguoi(o.toi);
      hienMauToi();
      n.x = n.tx = o.sx / 16;
      n.z = n.tz = o.sz / 16;
      n.y = n.ty = nenTai(n.x, n.z);
      cam.yaw = Math.PI;
      camera.position.set(n.x, n.y + 6, n.z + 9);
      document.getElementById('tai').style.display = 'none';
      if (st.kieu === 1) bao('Loạn chiến: giữ nút Bắn để bắn (tự ngắm robot / người gần nhất). Hết máu sẽ hồi sinh sau 4 giây.', 6);
      else bao('Kéo màn hình để xoay camera, chạm đất để đi tới, cần trái để chạy. Đi vào nhà thì cửa tự mở.', 6);
      break;
    }
    case 'nguoi': {
      let n = st.ng[o.id];
      const moi = !n;
      if (n && !!n.robot !== !!o.bot) { xoaNguoi(o.id); n = null; }
      if (!n) n = st.ng[o.id] = taoNguoi(o.id, !!o.bot);
      n.ten = o.ten;
      if (o.max) { n.hp = o.hp; n.max = o.max; n.chet = o.hp <= 0; if (n.chet) n.chetLuc = performance.now() / 1000 - 1; }
      if (o.id === st.toi) hienMauToi();
      n.tx = o.x / 16; n.tz = o.z / 16; n.ty = o.y / 16;
      if (moi && o.id !== st.toi) { n.x = n.tx; n.z = n.tz; n.y = n.ty; }
      if (o.id !== st.toi) n.h = o.h;
      if (o.nv !== undefined) {
        n.nv = o.nv;
        napDan(o.nv);
        if (o.id === st.toi && o.nv >= 0 && o.nv < 10) {
          nutBan.style.setProperty('--anh', 'url(' + DAN[o.nv][0].a + ')');
          nutChieu2.style.setProperty('--anh', 'url(' + DAN[o.nv][1].a + ')');
        }
      }
      // v8h-88m: nguoi choi = DUNG hinh nhan vat game goc (kem trang bi) dung thanh khoi 3D; chua co hinh thi tam dung mo hinh chung
      if (NV_3D && !n.robot && n.nv >= 0) {
        let moiL = null, khoaL = n.linhKhoa;
        if (o.anh && o.anh.rgba) {
          khoaL = 'a' + o.anh.w + 'x' + o.anh.h + ':' + o.anh.rgba.length + ':' + o.anh.rgba.slice(0, 64) + o.anh.rgba.slice(-64);
          if (khoaL !== n.linhKhoa) { moiL = taoLinh(n.nv, null, taoVan(), mauTuAnh(o.anh)); moiL.caoThat = 1.7; }
        }
        if (!moiL && !n.linh) { moiL = taoLinh(n.nv, null, taoVan(), o.anh ? mauTuAnh(o.anh) : null); khoaL = 'l' + n.nv; moiL.caoThat = 1.7; }
        if (moiL) {
          if (n.linh) { n.goc.remove(n.linh.g); if (n.linh.huy) n.linh.huy(); }
          n.linh = moiL;
          n.linhKhoa = khoaL;
          n.goc.add(n.linh.g);
          n.caoThat = moiL.caoThat;
          if (n.sprite) n.sprite.visible = false;
          if (n.sung) n.sung.visible = false;
        }
      }
      if (!n.robot && !n.linh && o.anh) datAnh(n, o.anh);
      break;
    }
    case 'roi':
      xoaNguoi(o.id);
      break;
    case 'vt':
      for (const p of o.ds) {
        const [id, x, z, y, h, an] = p;
        const n = st.ng[id];
        if (!n || id === st.toi) continue;
        n.tx = x / 16; n.tz = z / 16; n.ty = y / 16; n.h = h;
        const tn = performance.now() / 1000;
        if (an) n.diLuc = tn;
        if (!n.hs) n.hs = [];
        n.hs.push({t: tn, x: n.tx, z: n.tz, y: n.ty});
        if (n.hs.length > 12) n.hs.shift();
      }
      break;
    case 'chat': {
      const n = o.id >= 0 ? st.ng[o.id] : null;
      if (n) {
        n.chatTxt = o.s;
        n.chat.textContent = o.s;
        n.chatLuc = performance.now() / 1000;
        ghiChat(n.ten + ': ' + o.s);
      } else ghiChat(o.s);
      break;
    }
    case 'noi': {
      const n = st.ng[o.id];
      if (n) n.noiLuc = performance.now() / 1000;
      break;
    }
    case 'am':
      st.loa = !!o.loa;
      st.mic = !!o.mic;
      st.mucMic = o.muc || 0;
      if (o.micBat !== undefined) st.micBat = !!o.micBat;
      hienNut();
      break;
    case 'phim':
      st.phim = o.k;
      if (o.dung || o.nhay) {
        const g = vatGan();
        if (g >= 0) dang({t: 'bam', i: g});
        else if (st.kieu === 1) ban();
        else st.nhay = true;
      }
      break;
    case 'bao':
      bao(o.s);
      break;
    case 'ban': {
      // k = nguoi ban, muc = trung ai (-1 truot), sat = sat thuong
      const k = st.ng[o.k];
      const m = o.muc >= 0 ? st.ng[o.muc] : null;
      const laBot = !!(k && k.robot);
      const tn = performance.now() / 1000;
      let a;
      const b = m ? viTriBan(m) : new THREE.Vector3(o.tx / 16, o.ty / 16 + (laBot ? 0 : 0.8), o.tz / 16);
      if (k && !laBot) {
        // nguoi ban quay mat ngay ve muc tieu, dan ra tu dau nong sung
        const goc = Math.atan2(b.x - k.x, b.z - k.z);
        if (o.k !== st.toi) { k.h = (Math.round(goc / (Math.PI * 2) * 256) % 256 + 256) % 256; k.gocY = goc; k.banLuc = tn; k.sMucY = k.sY = goc; k.sMucP = k.sP = Math.atan2(b.y - (k.y + 0.6), Math.hypot(b.x - k.x, b.z - k.z)); }
        const gL = o.k === st.toi ? (st.banGoc ?? goc) : goc;
        const x1L = -Math.sin(gL) * Math.cos(cam.yaw) + Math.cos(gL) * Math.sin(cam.yaw);
        const latK = k.lat !== undefined && Math.abs(x1L) <= 0.3 ? k.lat : x1L < 0;
        if (o.k !== st.toi && k.lat !== latK) { k.lat = latK; k.latLuc = tn; }
        if (o.k !== st.toi && k.nong) ngamTheo(k, b, tn);
        a = dauNong(k, k.nong ? k.lat : latK, new THREE.Vector3());
      } else a = k ? viTriBan(k) : new THREE.Vector3(o.x / 16, o.y / 16 + 0.8, o.z / 16);
      // dan truot: dung lai o tuong / cay / doc nui dau tien tren duong bay
      const chieuB = !laBot && o.sat % 2 === 1 ? 2 : 1;
      if (!m) { const fc = chanDan(a, b, 0.35, cungDan(chieuB, a.distanceTo(b))); if (fc < 1) b.lerpVectors(a, b, fc); }
      if (k && laBot) { k.banLuc = tn; k.h = (Math.round(Math.atan2(b.x - k.x, b.z - k.z) / (Math.PI * 2) * 256) % 256 + 256) % 256; }
      const trungMuc = () => {
        if (m) {
          m.dauLuc = performance.now() / 1000;
          HU.chop(b, laBot ? 0xff7040 : 0xffe080, 0.5, 14);
          if (o.sat > 0) soBayLen(b, '-' + o.sat, o.muc === st.toi ? '#ff5a4a' : (o.k === st.toi ? '#ffe27a' : '#ffffff'));
          if (o.k === st.toi) { hitMk.classList.remove('hien'); void hitMk.offsetWidth; hitMk.classList.add('hien'); }
          if (o.muc === st.toi) HU.rung(0.25);
        } else HU.chop(b, 0xc8b89a, 0.3, 8);
      };
      if (o.k === st.toi) {
        // dan cua minh: da ve ngay luc bam -> KHONG ve lai (het dan ma / dan tre), chi cho no / tru mau luc cham
        while (st.danToi && st.danToi.length && tn - st.danToi[0].luc > 1.5) st.danToi.shift();
        const d0 = st.danToi && st.danToi.length ? st.danToi.shift() : null;
        const con = d0 ? Math.max(0, d0.luc + d0.het - tn) : 0;
        if (!d0 || !d0.chan || m) setTimeout(trungMuc, con * 1000);
      } else {
        HU.ban(a, b, laBot, trungMuc, k && !laBot && k.nv >= 0 && k.nv < 10 ? k.nv : -1, chieuB, k && k.b3 ? k.b3.mau : k && k.quai ? k.quai.q.mau : 0);
        if (k && !laBot) danPhu(a, b, k, chieuB, capCua(k));
      }
      break;
    }
    case 'hp': {
      const n = st.ng[o.id];
      if (n) { n.hp = o.hp; n.max = o.max; }
      if (o.id === st.toi) hienMauToi();
      break;
    }
    case 'chet': {
      const n = st.ng[o.id];
      const t = performance.now() / 1000;
      if (n) {
        n.chet = true; n.hp = 0; n.chetLuc = t;
        if (n.b3) { HU.noLon(viTriBan(n)); HU.noChieu2(viTriBan(n), n.b3.mau); }
        else if (n.quai) { HU.chop(viTriBan(n), n.quai.q.mau, 1.2, 40); HU.chop(viTriBan(n), 0xffffff, 0.6, 16); }
        else if (n.robot) HU.noLon(viTriBan(n));
        else HU.chop(viTriBan(n), 0xff4a3a, 0.8, 22);
      }
      ghiHa(o.s, o.boi === st.toi || o.id === st.toi);
      if (o.id === st.toi) hienMauToi();
      break;
    }
    case 'song': {
      const n = st.ng[o.id];
      if (n) {
        n.chet = false; n.hp = o.hp;
        n.x = n.tx = o.x / 16; n.z = n.tz = o.z / 16; n.y = n.ty = o.y / 16;
        n.hs = null;
        if (n.robot) HU.chop(viTriBan(n), 0x66e0ff, 0.6, 18);
        if (o.id === st.toi) { toi.vy = 0; toi.dichX = -1; toi.gx = -99; hienMauToi(); bao('Đã hồi sinh!', 2); }
      }
      break;
    }
    default:
      break;
  }
}

window.TG = {nhan, cam, st, toi, nhaDs, diDuoc};
hienNut();
khungHinh();
dang({t: 'san'});
