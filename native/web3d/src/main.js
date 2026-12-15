// v8h-88: THE GIOI 3D (Army2.5.0) - ve bang GPU (Three.js) trong app APK / IPA.
// Du lieu (ban do, nguoi choi, vi tri, chat) do game gui qua cau noi TG.nhan(json); di chuyen gui nguoc lai bang dang().
import * as THREE from 'three';
import {Sky} from 'three/examples/jsm/objects/Sky.js';
import {Water} from 'three/examples/jsm/objects/Water.js';
import {EffectComposer} from 'three/examples/jsm/postprocessing/EffectComposer.js';
import {RenderPass} from 'three/examples/jsm/postprocessing/RenderPass.js';
import {UnrealBloomPass} from 'three/examples/jsm/postprocessing/UnrealBloomPass.js';
import {OutputPass} from 'three/examples/jsm/postprocessing/OutputPass.js';
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js';
import * as V from './vanxu.js';

const MAX = 30;
const O_NUOC = 0, O_CAT = 1, O_CO = 2, O_DUONG = 3, O_DA = 4, O_NUI = 5;

// ============================================================ cau noi voi game
function dang(o) {
  const s = JSON.stringify(o);
  try {
    if (window.TgNat && window.TgNat.post) { window.TgNat.post(s); return; }
    if (window.webkit && window.webkit.messageHandlers && window.webkit.messageHandlers.tg) { window.webkit.messageHandlers.tg.postMessage(s); return; }
    if (window.TG_THU) window.TG_THU(o);
  } catch (e) { /* bo qua */ }
}

// ============================================================ trang thai
const st = {
  map: null, toi: -1, tenKhu: '', mic: false, loa: true, micBat: true, mucMic: 0,
  ng: [], phim: 0, chat: [], ganVat: -1,
};
for (let i = 0; i < MAX; i++) st.ng.push(null);

// ============================================================ renderer, canh
const khung = document.getElementById('khung');
const renderer = new THREE.WebGLRenderer({canvas: khung, antialias: true, powerPreference: 'high-performance'});
const DPR = Math.min(window.devicePixelRatio || 1, 2);
renderer.setPixelRatio(DPR);
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 0.62;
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
scene.environmentIntensity = 0.55;

const hemi = new THREE.HemisphereLight(0xcfe8ff, 0x5a6a3a, 0.55);
scene.add(hemi);
const nang = new THREE.DirectionalLight(0xfff1d6, 3.2);
nang.position.copy(sun).multiplyScalar(60);
nang.castShadow = true;
nang.shadow.mapSize.set(2048, 2048);
const SC = 26;
Object.assign(nang.shadow.camera, {left: -SC, right: SC, top: SC, bottom: -SC, near: 1, far: 160});
nang.shadow.bias = -0.0004;
nang.shadow.normalBias = 0.03;
scene.add(nang);
scene.add(nang.target);

// hau ky: bloom nhe
const composer = new EffectComposer(renderer);
composer.addPass(new RenderPass(scene, camera));
const bloom = new UnrealBloomPass(new THREE.Vector2(window.innerWidth, window.innerHeight), 0.32, 0.55, 0.92);
composer.addPass(bloom);
composer.addPass(new OutputPass());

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
      .replace('#include <common>', '#include <common>\nattribute vec4 aW1; attribute float aW2; varying vec4 vW1; varying float vW2; varying vec2 vXZ;')
      .replace('#include <uv_vertex>', '#include <uv_vertex>\nvW1 = aW1; vW2 = aW2; vXZ = position.xz;');
    sh.fragmentShader = sh.fragmentShader
      .replace('#include <common>', '#include <common>\nuniform sampler2D tDat, tCat, tDa, tLat, nDat, nLat, nDa; varying vec4 vW1; varying float vW2; varying vec2 vXZ;')
      .replace('#include <map_fragment>', `
        vec2 uvA = vXZ * 0.45; vec2 uvB = vXZ * 0.13;
        vec3 cCo = mix(texture2D(map, uvA).rgb, texture2D(map, uvB).rgb, 0.45);
        vec3 cDat = texture2D(tDat, uvA).rgb;
        vec3 cCat = texture2D(tCat, uvA * 0.8).rgb;
        vec3 cDa = mix(texture2D(tDa, uvA * 0.6).rgb, texture2D(tDa, uvB).rgb, 0.4);
        vec3 cLat = texture2D(tLat, vXZ * 0.33).rgb;
        float tong = vW1.x + vW1.y + vW1.z + vW1.w + vW2 + 1e-4;
        vec3 mau = (cCo * vW1.x + cDat * vW1.y + cCat * vW1.z + cDa * vW1.w + cLat * vW2) / tong;
        diffuseColor.rgb *= mau;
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

  // nuoc bien / ho
  const wg = new THREE.PlaneGeometry(500, 500);
  nuocMat = new Water(wg, {
    textureWidth: 512, textureHeight: 512, waterNormals: vx.nuoc,
    sunDirection: sun.clone().normalize(), sunColor: 0xfff4e0, waterColor: 0x1b5f78, distortionScale: 2.2, fog: true,
  });
  nuocMat.material.uniforms.size.value = 6;
  nuocMat.rotation.x = -Math.PI / 2;
  nuocMat.position.set(m.w / 2, nuoc, m.h / 2);
  scene.add(nuocMat);
}

// ============================================================ do vat 3D
const NHOM = new THREE.Group();
scene.add(NHOM);
const nhan3d = []; // {pos, ten, loai, i}
const dongVat = []; // vat co hoat canh
const vaCham = []; // {x, z, r} hoac {x, z, hx, hz, cs, sn}

function vatLieu(o) {
  return new THREE.MeshStandardMaterial(Object.assign({roughness: 0.85, metalness: 0}, o));
}

// la cay dung dua theo gio
function gioCho(mat, manh = 0.08) {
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
        transformed.z += cos(uGio * 1.3 + pha * 1.3) * ${(manh * 0.7).toFixed(3)} * hs;`);
  };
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
  MAU.matVo = vatLieu({map: vx.vo.map, normalMap: vx.vo.normal, roughness: 0.95});
  MAU.matLa = gioCho(vatLieu({map: vx.la, alphaTest: 0.45, side: THREE.DoubleSide, roughness: 0.8}), 0.05);
  MAU.matLa2 = gioCho(vatLieu({map: vx.la2, alphaTest: 0.45, side: THREE.DoubleSide, roughness: 0.8}), 0.05);
  // thong: tang la hinh non
  {
    const vo = geoVo(2.4, 0.14, 0.06);
    const geos = [];
    for (let t = 0; t < 5; t++) {
      const y = 0.9 + t * 0.55, r = 1.25 - t * 0.22;
      geos.push(tanLa(0, y, 0, r, 22 - t * 2, 41 + t, 0.75));
    }
    MAU.thong = {vo, la: mergeGeometries(geos)};
    MAU.matKim = gioCho(vatLieu({map: vx.kim, alphaTest: 0.4, side: THREE.DoubleSide, roughness: 0.85}), 0.035);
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
    MAU.matCo = gioCho(vatLieu({map: vx.coLa, alphaTest: 0.5, side: THREE.DoubleSide, roughness: 0.9}), 0.22);
  }
  MAU.matTuong = vatLieu({map: vx.tuong.map, normalMap: vx.tuong.normal, roughness: 0.92});
  MAU.matNgoi = vatLieu({map: vx.ngoi.map, normalMap: vx.ngoi.normal, roughness: 0.8});
  MAU.matGo = vatLieu({map: vx.go.map, normalMap: vx.go.normal, roughness: 0.8});
  MAU.matGoToi = vatLieu({color: 0x3a2618, roughness: 0.8});
  MAU.matDaCot = vatLieu({map: vx.daCot.map, normalMap: vx.daCot.normal, roughness: 0.88});
  MAU.matKinh = vatLieu({color: 0x9fd0ef, roughness: 0.08, metalness: 0.2, emissive: 0x1a2a38, emissiveIntensity: 0.4});
  MAU.matSat = vatLieu({color: 0x2a2a2c, roughness: 0.45, metalness: 0.8});
  MAU.matDen = vatLieu({color: 0xfff0b0, emissive: 0xffd27a, emissiveIntensity: 2.2});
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
  const mai = new THREE.Mesh(new THREE.ConeGeometry(1.9, 0.7, 8, 1, true), vatLieu({map: tSoc, side: THREE.DoubleSide, roughness: 0.9}));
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
  const den = new THREE.PointLight(mau, 6, 7, 1.8);
  den.position.set(0, 1.7, 0.6);
  g.add(den);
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
  const buc = {cay: [[], [], []], thong: [], da: [[], [], []], bui: []};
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
      if (l === 3) { o = taoNha(); vaCham.push({x, z, hx: 1.65 * s, hz: 1.45 * s, cs: Math.cos(goc), sn: Math.sin(goc)}); }
      else if (l === 5) { o = taoDen(); vaCham.push({x, z, r: 0.15}); }
      else if (l === 6) { o = taoBan(); vaCham.push({x, z, r: 1.1}); }
      else if (l === 7) { o = taoCong(MAU_CONG[nhan] || 0x8a5cf5); vaCham.push({x, z, hx: 1.45, hz: 0.35, cs: Math.cos(goc), sn: Math.sin(goc), cong: 1}); }
      else if (l === 8) { o = taoDai(); vaCham.push({x, z, r: 1.95}); }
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
  // co moc tren o co
  const rd = V.rng(77);
  const coMt = [];
  const tam = new THREE.Vector3(), q = new THREE.Quaternion(), sc = new THREE.Vector3();
  for (let k = 0; k < 14000 && coMt.length < 7000; k++) {
    const x = 1 + rd() * (m.w - 2), z = 1 + rd() * (m.h - 2);
    const t = loaiO(m, Math.floor(x), Math.floor(z));
    if (t !== O_CO) continue;
    const y = caoMin(x, z);
    if (y < m.nuoc / 4 + 0.3) continue;
    let gan = false;
    for (const c of vaCham) if (c.hx && Math.abs(x - c.x) < 2.2 && Math.abs(z - c.z) < 2.2) { gan = true; break; }
    if (gan) continue;
    tam.set(x, y - 0.02, z);
    q.setFromAxisAngle(new THREE.Vector3(0, 1, 0), rd() * Math.PI);
    const s = 0.7 + rd() * 0.8;
    sc.set(s, s * (0.8 + rd() * 0.6), s);
    coMt.push(new THREE.Matrix4().compose(tam, q, sc));
  }
  datInst(M.co, M.matCo, coMt, false);
}

// ============================================================ nhan vat (sprite Army 2D trong canh 3D)
const NHAN = new THREE.Group();
scene.add(NHAN);
const lop = document.getElementById('lop');
let bongTex = null;

function taoNguoi(id) {
  if (!bongTex) bongTex = taoVan().bong;
  const n = {
    id, ten: '', x: 0, z: 0, y: 0, tx: 0, tz: 0, ty: 0, h: 128, an: 0, di: 0, diLuc: 0,
    sprite: null, tex: null, khung: 6, fw: 1, bong: null, nhan: null, chat: null, chatLuc: 0, noiLuc: 0,
  };
  const sm = new THREE.SpriteMaterial({transparent: true, alphaTest: 0.08, fog: true});
  n.sprite = new THREE.Sprite(sm);
  n.sprite.center.set(0.5, 0.02);
  n.sprite.scale.set(1.25, 1.45, 1);
  NHAN.add(n.sprite);
  n.bong = new THREE.Mesh(new THREE.PlaneGeometry(1.0, 0.7), new THREE.MeshBasicMaterial({map: bongTex, transparent: true, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2}));
  n.bong.rotation.x = -Math.PI / 2;
  NHAN.add(n.bong);
  n.nhan = document.createElement('div');
  n.nhan.className = 'ten';
  lop.appendChild(n.nhan);
  n.chat = document.createElement('div');
  n.chat.className = 'bongchat';
  lop.appendChild(n.chat);
  return n;
}

function xoaNguoi(id) {
  const n = st.ng[id];
  if (!n) return;
  NHAN.remove(n.sprite);
  NHAN.remove(n.bong);
  n.nhan.remove();
  n.chat.remove();
  if (n.tex) n.tex.dispose();
  st.ng[id] = null;
}

// tam anh khung (RGBA base64 hoac data URL) -> texture
function datAnh(n, o) {
  const c = document.createElement('canvas');
  c.width = o.w;
  c.height = o.h;
  const g = c.getContext('2d');
  if (o.rgba) {
    const bin = atob(o.rgba);
    const img = g.createImageData(o.w, o.h);
    for (let i = 0; i < bin.length && i < img.data.length; i++) img.data[i] = bin.charCodeAt(i);
    g.putImageData(img, 0, 0);
    apply();
  } else if (o.url) {
    const im = new Image();
    im.onload = () => { g.drawImage(im, 0, 0); apply(); };
    im.src = o.url;
  }
  function apply() {
    if (n.tex) n.tex.dispose();
    const t = new THREE.CanvasTexture(c);
    t.colorSpace = THREE.SRGBColorSpace;
    t.magFilter = THREE.NearestFilter;
    t.minFilter = THREE.LinearMipmapLinearFilter;
    t.repeat.set(1 / o.k, 1);
    n.tex = t;
    n.khung = o.k;
    n.fw = o.w / o.k;
    n.sprite.material.map = t;
    n.sprite.center.set(0.5, (o.cy || 20) / 1000);
    n.sprite.material.needsUpdate = true;
    // kich thuoc that theo anh (1 diem anh ~ 0.04 o)
    const cao = o.h * 0.036, rong = n.fw * 0.036;
    n.sprite.scale.set(rong, cao, 1);
  }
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

function capNhat(dt, t) {
  const n = st.ng[st.toi];
  if (!n || !st.map) return;
  // nguoi khac: noi suy
  for (const o of st.ng) {
    if (!o || o === n) continue;
    const k = Math.min(1, dt * 9);
    o.x += (o.tx - o.x) * k;
    o.z += (o.tz - o.z) * k;
    o.y += (o.ty - o.y) * k;
    if ((o.tx - o.x) ** 2 + (o.tz - o.z) ** 2 > 36) { o.x = o.tx; o.z = o.tz; }
    o.di = t - o.diLuc < 0.35 ? 1 : 0;
  }
  // phim: tu game (nut ao) + ban phim (thu tren may tinh) + can dieu khien cham
  const p = st.phim;
  let len = (p & 1) || phimGo.ArrowUp || phimGo.KeyW, xuong = (p & 2) || phimGo.ArrowDown || phimGo.KeyS;
  let trai = (p & 4) || phimGo.ArrowLeft || phimGo.KeyA, phai = (p & 8) || phimGo.ArrowRight || phimGo.KeyD;
  let mx = 0, mz = 0;
  const sY = Math.sin(cam.yaw), cY = Math.cos(cam.yaw);
  if (trai && !cam.canTrai) cam.yaw += 2.0 * dt;
  if (phai && !cam.canTrai) cam.yaw -= 2.0 * dt;
  if (len) { mx += sY; mz += cY; }
  if (xuong) { mx -= sY; mz -= cY; }
  if (can.on) {
    // can: len = huong camera, ngang = sang ben
    const fx = can.dx, fy = can.dy;
    mx += sY * -fy - cY * fx;
    mz += cY * -fy + sY * fx;
  }
  if (len || xuong || can.on) { toi.dichX = -1; toi.vatToi = -1; }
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
  toi.dangDi = l > 0.05;
  let ox = n.x, oz = n.z;
  if (toi.dangDi) {
    const tocDo = 4.6 * Math.min(1, l);
    mx /= l; mz /= l;
    n.h = (Math.round(Math.atan2(mx, mz) / (Math.PI * 2) * 256) % 256 + 256) % 256;
    const nx = ox + mx * tocDo * dt, nz = oz + mz * tocDo * dt;
    if (diDuoc(nx, nz)) { ox = nx; oz = nz; } else if (diDuoc(nx, oz)) ox = nx; else if (diDuoc(ox, nz)) oz = nz; else toi.dichX = -1;
  }
  const dat = caoMin(ox, oz);
  let oy = n.y;
  if (st.nhay && oy <= dat + 0.05) toi.vy = 6.2;
  st.nhay = false;
  toi.vy -= 19 * dt;
  oy += toi.vy * dt;
  if (oy <= dat) { oy = dat; toi.vy = 0; }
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

function veNguoi(t) {
  const W = window.innerWidth, H = window.innerHeight;
  for (const n of st.ng) {
    if (!n) continue;
    // khung: dung 4/5 cham, di 4/5 nhanh + nhun
    const nhanh = n.di ? 0.11 : 0.45;
    const fr = Math.floor(t / nhanh) % 2 === 0 ? 4 : 5;
    const bob = n.di ? Math.abs(Math.sin(t * 13)) * 0.08 : 0;
    n.sprite.position.set(n.x, n.y + bob, n.z);
    n.bong.position.set(n.x, caoMin(n.x, n.z) + 0.03, n.z);
    if (n.tex) {
      // huong: tren man nhin trai / phai
      const a = n.h / 256 * Math.PI * 2;
      const hx = Math.sin(a), hz = Math.cos(a);
      const x1 = -hx * Math.cos(cam.yaw) + hz * Math.sin(cam.yaw);
      const lat = x1 < 0;
      const k = n.khung >= 6 ? fr : (fr === 4 ? 0 : Math.min(1, n.khung - 1));
      n.tex.repeat.x = (lat ? -1 : 1) / n.khung;
      n.tex.offset.x = lat ? (k + 1) / n.khung : k / n.khung;
    }
    // nhan ten + bong chat (DOM)
    vTam.set(n.x, n.y + n.sprite.scale.y + 0.15, n.z).project(camera);
    const hien = vTam.z < 1 && vTam.x > -1.2 && vTam.x < 1.2 && vTam.y > -1.2 && vTam.y < 1.2;
    const sx = (vTam.x * 0.5 + 0.5) * W, sy = (-vTam.y * 0.5 + 0.5) * H;
    const xa = camera.position.distanceTo(n.sprite.position);
    if (hien && xa < 45) {
      n.nhan.style.display = 'block';
      n.nhan.style.transform = `translate(${sx | 0}px, ${sy | 0}px) translate(-50%, -100%)`;
      const noi = t - n.noiLuc < 0.5;
      const txt = (noi ? '🎤 ' : '') + n.ten;
      if (n.nhan.textContent !== txt) n.nhan.textContent = txt;
      n.nhan.classList.toggle('minh', n.id === st.toi);
      if (n.chatTxt && t - n.chatLuc < 5) {
        n.chat.style.display = 'block';
        n.chat.style.transform = `translate(${sx | 0}px, ${(sy - 22) | 0}px) translate(-50%, -100%)`;
      } else n.chat.style.display = 'none';
    } else {
      n.nhan.style.display = 'none';
      n.chat.style.display = 'none';
    }
  }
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
  capNhat(dt, bay);
  const n = st.ng[st.toi];
  if (n) {
    cam.muc.set(n.x, n.y + 0.9, n.z);
    const cp = Math.cos(cam.pitch), sp = Math.sin(cam.pitch);
    tamCam.set(cam.muc.x - Math.sin(cam.yaw) * cp * cam.kc, cam.muc.y + sp * cam.kc, cam.muc.z - Math.cos(cam.yaw) * cp * cam.kc);
    const dat = caoMin(tamCam.x, tamCam.z) + 0.6;
    if (tamCam.y < dat) tamCam.y = dat;
    // camera khong chui vao nha: dò tu nguoi choi ra, gap nha thi dung truoc
    for (let k = 1; k <= 12; k++) {
      const f = k / 12;
      const px = cam.muc.x + (tamCam.x - cam.muc.x) * f, py = cam.muc.y + (tamCam.y - cam.muc.y) * f, pz = cam.muc.z + (tamCam.z - cam.muc.z) * f;
      let chan = false;
      for (const c of vaCham) {
        if (!c.hx || c.cong) continue;
        const dx = px - c.x, dz = pz - c.z;
        if (dx * dx + dz * dz > 25) continue;
        const lx = dx * c.cs + dz * c.sn, lz = -dx * c.sn + dz * c.cs;
        if (Math.abs(lx) < c.hx + 0.3 && Math.abs(lz) < c.hz + 0.3 && py < caoMin(c.x, c.z) + 4.2) { chan = true; break; }
      }
      if (chan) {
        // bi nha che: nang camera len tren mai (giu khoang cach)
        tamCam.y = Math.max(tamCam.y, cam.muc.y + 4.8);
        break;
      }
    }
    camera.position.lerp(tamCam, Math.min(1, dt * 10));
    camera.lookAt(cam.muc);
    // bong do theo nguoi choi
    nang.target.position.set(n.x, n.y, n.z);
    nang.position.set(n.x + sun.x * 60, n.y + sun.y * 60, n.z + sun.z * 60);
  }
  if (nuocMat) nuocMat.material.uniforms.time.value = bay * 0.6;
  for (const f of dongVat) f(bay);
  veNguoi(bay);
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

// tu ha chat luong khi may yeu (giu muot)
let mucCL = 2;
function doChatLuong() {
  if (fps < 24 && mucCL > 0) {
    mucCL--;
    if (mucCL === 1) { renderer.setPixelRatio(Math.min(DPR, 1.25)); bloom.enabled = false; }
    if (mucCL === 0) { renderer.setPixelRatio(1); nang.shadow.mapSize.set(1024, 1024); nang.shadow.map && nang.shadow.map.dispose(); nang.shadow.map = null; }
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
  }
  keo.x = e.clientX;
  keo.y = e.clientY;
});
function nhaKeo(e) {
  if (keo.haiNgon && e.pointerId === keo.haiNgon.id) { keo.haiNgon = null; return; }
  if (e.pointerId !== keo.id) return;
  if (keo.tong <= 6) chamDat(e.clientX, e.clientY);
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

// can dieu khien (goc trai duoi)
vungCan.addEventListener('pointerdown', (e) => {
  e.stopPropagation();
  vungCan.setPointerCapture(e.pointerId);
  const r = vungCan.getBoundingClientRect();
  can.on = true;
  can.id = e.pointerId;
  can.x0 = r.left + r.width / 2;
  can.y0 = r.top + r.height / 2;
  moveCan(e);
});
function moveCan(e) {
  if (!can.on || e.pointerId !== can.id) return;
  const R = vungCan.clientWidth / 2;
  let dx = (e.clientX - can.x0) / R, dy = (e.clientY - can.y0) / R;
  const l = Math.hypot(dx, dy);
  if (l > 1) { dx /= l; dy /= l; }
  can.dx = dx;
  can.dy = dy;
  nuoCan.style.transform = `translate(${dx * R * 0.55}px, ${dy * R * 0.55}px)`;
}
vungCan.addEventListener('pointermove', moveCan);
function nhaCan(e) {
  if (e.pointerId !== can.id) return;
  can.on = false;
  can.dx = can.dy = 0;
  nuoCan.style.transform = '';
}
vungCan.addEventListener('pointerup', nhaCan);
vungCan.addEventListener('pointercancel', nhaCan);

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
});
window.addEventListener('keyup', (e) => { phimGo[e.code] = false; });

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
      document.getElementById('khu').textContent = o.ten;
      for (let i = 0; i < MAX; i++) xoaNguoi(i);
      if (diaHinh) { scene.remove(diaHinh); diaHinh.geometry.dispose(); }
      if (nuocMat) { scene.remove(nuocMat); }
      taoDiaHinh(o);
      taoDoVat(o);
      const n = st.ng[o.toi] = taoNguoi(o.toi);
      n.x = n.tx = o.sx / 16;
      n.z = n.tz = o.sz / 16;
      n.y = n.ty = caoMin(n.x, n.z);
      cam.yaw = Math.PI;
      camera.position.set(n.x, n.y + 6, n.z + 9);
      document.getElementById('tai').style.display = 'none';
      bao('Kéo màn hình để xoay camera, chạm đất để đi tới, cần trái để chạy. Hai ngón để phóng to / thu nhỏ.', 6);
      break;
    }
    case 'nguoi': {
      let n = st.ng[o.id];
      const moi = !n;
      if (!n) n = st.ng[o.id] = taoNguoi(o.id);
      n.ten = o.ten;
      n.tx = o.x / 16; n.tz = o.z / 16; n.ty = o.y / 16;
      if (moi && o.id !== st.toi) { n.x = n.tx; n.z = n.tz; n.y = n.ty; }
      if (o.id !== st.toi) n.h = o.h;
      if (o.anh) datAnh(n, o.anh);
      break;
    }
    case 'anh': {
      const n = st.ng[o.id];
      if (n) datAnh(n, o);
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
        if (an) n.diLuc = performance.now() / 1000;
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
      if (o.dung || o.nhay) { const g = vatGan(); if (g >= 0) dang({t: 'bam', i: g}); else st.nhay = true; }
      break;
    case 'bao':
      bao(o.s);
      break;
    default:
      break;
  }
}

window.TG = {nhan, cam, st};
hienNut();
khungHinh();
dang({t: 'san'});
