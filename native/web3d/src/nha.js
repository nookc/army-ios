// v8h-88b: nha vao duoc - tuong co lo cua, cua mo dong, san go, giay dan tuong, ban ghe, giuong, ke sach, lo suoi.
// Khi nguoi choi o trong: an mai + tran, chi ha cac buc tuong phia camera (kieu nha bup be), tuong phia xa giu nguyen.
import * as THREE from 'three';
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js';

export const NHA_W = 4.4, NHA_D = 3.8, NHA_H = 2.5, NHA_T = 0.16, CUA_R = 1.05, CUA_C = 2.05, NEN = 0.25;

function hop(x0, y0, z0, x1, y1, z1) {
  const g = new THREE.BoxGeometry(x1 - x0, y1 - y0, z1 - z0);
  g.translate((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2);
  return g;
}

// gop theo vat lieu -> it lenh ve
function gop(ds) {
  const out = [];
  const nhom = new Map();
  for (const [g, m] of ds) {
    if (!nhom.has(m)) nhom.set(m, []);
    nhom.get(m).push(g.index ? g.toNonIndexed() : g);
  }
  for (const [m, gs] of nhom) {
    const mesh = new THREE.Mesh(mergeGeometries(gs), m);
    mesh.castShadow = true;
    mesh.receiveShadow = true;
    out.push(mesh);
  }
  return out;
}

export function taoNhaVao(M, seed) {
  const W = NHA_W, D = NHA_D, H = NHA_H, T = NHA_T, y0 = NEN, yT = NEN + H;
  const g = new THREE.Group();
  const tuongNhom = new THREE.Group();
  const maiNhom = new THREE.Group(); // an khi o trong
  g.add(tuongNhom, maiNhom);
  // 4 buc tuong rieng -> ha rieng buc nao chan camera
  const TG = {sau: new THREE.Group(), truoc: new THREE.Group(), trai: new THREE.Group(), phai: new THREE.Group()};
  for (const k in TG) tuongNhom.add(TG[k]);
  // nen da (keo sau xuong dat, nha dat tren doc khong ho chan) + 2 bac cua
  const nen = [];
  nen.push([hop(-W / 2 - 0.2, -2.5, -D / 2 - 0.2, W / 2 + 0.2, y0, D / 2 + 0.2), M.matDaCot]);
  nen.push([hop(-0.75, -2.5, D / 2 + 0.2, 0.75, y0 * 0.6, D / 2 + 0.6), M.matDaCot]);
  nen.push([hop(-0.75, -2.5, D / 2 + 0.6, 0.75, y0 * 0.2, D / 2 + 0.95), M.matDaCot]);
  for (const m of gop(nen)) g.add(m);
  // san trong nha
  const san = new THREE.Mesh(new THREE.PlaneGeometry(W - 2 * T, D - 2 * T), M.matSan);
  san.rotation.x = -Math.PI / 2;
  san.position.y = y0 + 0.01;
  san.receiveShadow = true;
  g.add(san);
  const tham = new THREE.Mesh(new THREE.PlaneGeometry(1.7, 1.2), M.matTham);
  tham.rotation.x = -Math.PI / 2;
  tham.position.set(0, y0 + 0.02, 0.1);
  tham.receiveShadow = true;
  g.add(tham);
  // tuong: mat ngoai tuong vua, mat trong giay dan
  const vlTuong = [M.matTuong, M.matTuong, M.matTuong, M.matTuong, M.matTuong, M.matTuong];
  const tuong = (nhom, x0, z0, x1, z1, yy0, yy1, trong) => {
    // trong: chi so mat huong vao trong (0 +x,1 -x,4 +z,5 -z)
    const geo = hop(x0, yy0, z0, x1, yy1, z1);
    const vl = vlTuong.slice();
    vl[trong] = M.matGiay;
    const m = new THREE.Mesh(geo, vl);
    m.castShadow = true;
    m.receiveShadow = true;
    nhom.add(m);
  };
  tuong(TG.sau, -W / 2, -D / 2, W / 2, -D / 2 + T, y0, yT, 4);
  tuong(TG.trai, -W / 2, -D / 2 + T, -W / 2 + T, D / 2 - T, y0, yT, 0);
  tuong(TG.phai, W / 2 - T, -D / 2 + T, W / 2, D / 2 - T, y0, yT, 1);
  tuong(TG.truoc, -W / 2, D / 2 - T, -CUA_R / 2, D / 2, y0, yT, 5);
  tuong(TG.truoc, CUA_R / 2, D / 2 - T, W / 2, D / 2, y0, yT, 5);
  tuong(TG.truoc, -CUA_R / 2, D / 2 - T, CUA_R / 2, D / 2, y0 + CUA_C, yT, 5);
  // khung go + cua so (ca 2 mat), chia theo buc tuong
  const go = {sau: [], truoc: [], trai: [], phai: []};
  for (const [x, z] of [[-W / 2, -D / 2], [-W / 2, D / 2]]) go.trai.push([hop(x - 0.09, y0, z - 0.09, x + 0.09, yT, z + 0.09), M.matGoToi]);
  for (const [x, z] of [[W / 2, -D / 2], [W / 2, D / 2]]) go.phai.push([hop(x - 0.09, y0, z - 0.09, x + 0.09, yT, z + 0.09), M.matGoToi]);
  go.sau.push([hop(-W / 2 - 0.08, yT - 0.12, -D / 2 - 0.08, W / 2 + 0.08, yT, -D / 2 + 0.08), M.matGoToi]);
  go.truoc.push([hop(-W / 2 - 0.08, yT - 0.12, D / 2 - 0.08, W / 2 + 0.08, yT, D / 2 + 0.08), M.matGoToi]);
  go.truoc.push([hop(-CUA_R / 2 - 0.08, y0, D / 2 - T - 0.02, -CUA_R / 2, y0 + CUA_C + 0.08, D / 2 + 0.03), M.matGoToi]);
  go.truoc.push([hop(CUA_R / 2, y0, D / 2 - T - 0.02, CUA_R / 2 + 0.08, y0 + CUA_C + 0.08, D / 2 + 0.03), M.matGoToi]);
  go.truoc.push([hop(-CUA_R / 2 - 0.08, y0 + CUA_C, D / 2 - T - 0.02, CUA_R / 2 + 0.08, y0 + CUA_C + 0.1, D / 2 + 0.03), M.matGoToi]);
  const kinh = {sau: [], truoc: [], trai: [], phai: []};
  const cuaSo = (buc, x, z, quay) => {
    const go1 = go[buc], kinh1 = kinh[buc];
    const w = 0.7, h = 0.62, yy = y0 + 1.15;
    if (quay) {
      kinh1.push([hop(x - 0.02, yy, z - w / 2, x + 0.02, yy + h, z + w / 2), M.matKinh]);
      go1.push([hop(x - 0.05, yy - 0.06, z - w / 2 - 0.06, x + 0.05, yy, z + w / 2 + 0.06), M.matGoToi]);
      go1.push([hop(x - 0.05, yy + h, z - w / 2 - 0.06, x + 0.05, yy + h + 0.06, z + w / 2 + 0.06), M.matGoToi]);
    } else {
      kinh1.push([hop(x - w / 2, yy, z - 0.02, x + w / 2, yy + h, z + 0.02), M.matKinh]);
      go1.push([hop(x - w / 2 - 0.06, yy - 0.06, z - 0.05, x + w / 2 + 0.06, yy, z + 0.05), M.matGoToi]);
      go1.push([hop(x - w / 2 - 0.06, yy + h, z - 0.05, x + w / 2 + 0.06, yy + h + 0.06, z + 0.05), M.matGoToi]);
    }
  };
  cuaSo('truoc', -1.4, D / 2 + 0.01, false);
  cuaSo('truoc', 1.4, D / 2 + 0.01, false);
  cuaSo('sau', -1.0, -D / 2 - 0.01, false);
  cuaSo('sau', 1.0, -D / 2 - 0.01, false);
  cuaSo('trai', -W / 2 - 0.01, 0, true);
  cuaSo('phai', W / 2 + 0.01, 0, true);
  for (const k in TG) for (const m of gop(go[k].concat(kinh[k]))) TG[k].add(m);
  // tran (an khi o trong)
  const tran = new THREE.Mesh(new THREE.PlaneGeometry(W, D), M.matGo);
  tran.rotation.x = Math.PI / 2;
  tran.position.y = yT - 0.01;
  maiNhom.add(tran);
  // mai ngoi
  const R = 1.35, L = W / 2 + 0.4, Dz = D / 2 + 0.5, yd = yT + R;
  const mai = new THREE.BufferGeometry();
  mai.setAttribute('position', new THREE.Float32BufferAttribute([
    -L, yT, Dz, L, yT, Dz, L, yd, 0, -L, yT, Dz, L, yd, 0, -L, yd, 0,
    L, yT, -Dz, -L, yT, -Dz, -L, yd, 0, L, yT, -Dz, -L, yd, 0, L, yd, 0], 3));
  mai.setAttribute('uv', new THREE.Float32BufferAttribute([0, 0, 3.5, 0, 3.5, 2, 0, 0, 3.5, 2, 0, 2, 0, 0, 3.5, 0, 3.5, 2, 0, 0, 3.5, 2, 0, 2], 2));
  mai.computeVertexNormals();
  const maiM = new THREE.Mesh(mai, M.matNgoi2);
  maiM.castShadow = true;
  maiNhom.add(maiM);
  const hoi = new THREE.BufferGeometry();
  hoi.setAttribute('position', new THREE.Float32BufferAttribute([
    -W / 2, yT, D / 2, -W / 2, yT, -D / 2, -W / 2, yd - 0.1, 0, W / 2, yT, -D / 2, W / 2, yT, D / 2, W / 2, yd - 0.1, 0], 3));
  hoi.setAttribute('uv', new THREE.Float32BufferAttribute([0, 0, 1, 0, 0.5, 0.5, 0, 0, 1, 0, 0.5, 0.5], 2));
  hoi.computeVertexNormals();
  const hoiM = new THREE.Mesh(hoi, M.matTuong2);
  hoiM.castShadow = true;
  maiNhom.add(hoiM);
  const khoi = new THREE.Mesh(hop(W / 2 - 0.9, yT - 0.2, -0.95, W / 2 - 0.45, yd + 0.45, -0.5), M.matDaCot);
  khoi.castShadow = true;
  maiNhom.add(khoi);
  // cua (ban le ben trai)
  const cuaTruc = new THREE.Group();
  cuaTruc.position.set(-CUA_R / 2 + 0.02, y0, D / 2 - T / 2);
  const cua = new THREE.Mesh(hop(0, 0, -0.04, CUA_R - 0.05, CUA_C - 0.03, 0.04), M.matGo);
  cua.castShadow = true;
  cuaTruc.add(cua);
  const nam = new THREE.Mesh(new THREE.SphereGeometry(0.05, 8, 6), M.matVang);
  nam.position.set(CUA_R - 0.18, 1.0, 0.07);
  cuaTruc.add(nam);
  TG.truoc.add(cuaTruc);
  // noi that
  const nt = [];
  const ban = (x, z) => {
    nt.push([hop(x - 0.55, y0 + 0.72, z - 0.35, x + 0.55, y0 + 0.78, z + 0.35), M.matGo]);
    for (const [dx, dz] of [[-0.48, -0.28], [0.48, -0.28], [-0.48, 0.28], [0.48, 0.28]]) nt.push([hop(x + dx - 0.04, y0, z + dz - 0.04, x + dx + 0.04, y0 + 0.72, z + dz + 0.04), M.matGoToi]);
  };
  const ghe = (x, z, quay) => {
    nt.push([hop(x - 0.2, y0 + 0.42, z - 0.2, x + 0.2, y0 + 0.47, z + 0.2), M.matGo]);
    for (const [dx, dz] of [[-0.17, -0.17], [0.17, -0.17], [-0.17, 0.17], [0.17, 0.17]]) nt.push([hop(x + dx - 0.03, y0, z + dz - 0.03, x + dx + 0.03, y0 + 0.42, z + dz + 0.03), M.matGoToi]);
    const lz = quay > 0 ? z + 0.18 : z - 0.18;
    nt.push([hop(x - 0.2, y0 + 0.47, lz - 0.03, x + 0.2, y0 + 0.95, lz + 0.03), M.matGo]);
  };
  ban(0.2, -0.2);
  ghe(0.2, -0.8, -1);
  ghe(0.2, 0.4, 1);
  // giuong
  nt.push([hop(-W / 2 + T, y0, -D / 2 + T, -W / 2 + T + 1.0, y0 + 0.35, -D / 2 + T + 1.9), M.matGoToi]);
  nt.push([hop(-W / 2 + T + 0.04, y0 + 0.35, -D / 2 + T + 0.04, -W / 2 + T + 0.96, y0 + 0.5, -D / 2 + T + 1.86), M.matNem]);
  nt.push([hop(-W / 2 + T + 0.05, y0 + 0.5, -D / 2 + T + 0.6, -W / 2 + T + 0.95, y0 + 0.55, -D / 2 + T + 1.85), M.matChan]);
  nt.push([hop(-W / 2 + T + 0.15, y0 + 0.5, -D / 2 + T + 0.12, -W / 2 + T + 0.85, y0 + 0.64, -D / 2 + T + 0.45), M.matNem]);
  nt.push([hop(-W / 2 + T, y0, -D / 2 + T, -W / 2 + T + 1.0, y0 + 0.9, -D / 2 + T + 0.06), M.matGoToi]);
  // ke sach
  const kx = W / 2 - T - 0.2;
  nt.push([hop(kx - 0.18, y0, 0.2, kx + 0.18, y0 + 1.7, 1.3), M.matGoToi]);
  const mauSach = [M.matSach1, M.matSach2, M.matSach3];
  for (let t = 0; t < 3; t++) {
    const yy = y0 + 0.35 + t * 0.48;
    nt.push([hop(kx - 0.2, yy - 0.03, 0.2, kx + 0.2, yy, 1.3), M.matGo]);
    let z = 0.26;
    let k = seed + t;
    while (z < 1.22) {
      const w = 0.06 + ((k * 7) % 5) * 0.012, h = 0.26 + ((k * 3) % 4) * 0.03;
      nt.push([hop(kx - 0.15, yy, z, kx + 0.12, yy + h, z + w), mauSach[k % 3]]);
      z += w + 0.01;
      k++;
    }
  }
  // lo suoi (tuong sau, ben phai)
  const lx = 1.0;
  nt.push([hop(lx - 0.6, y0, -D / 2 + T, lx + 0.6, y0 + 1.1, -D / 2 + T + 0.45), M.matDaCot]);
  nt.push([hop(lx - 0.7, y0 + 1.1, -D / 2 + T, lx + 0.7, y0 + 1.2, -D / 2 + T + 0.55), M.matGo]);
  nt.push([hop(lx - 0.35, y0, -D / 2 + T + 0.3, lx + 0.35, y0 + 0.65, -D / 2 + T + 0.46), M.matDen0]);
  nt.push([hop(lx - 0.3, y0 + 1.2, -D / 2 + T, lx + 0.3, yT, -D / 2 + T + 0.3), M.matDaCot]);
  for (const m of gop(nt)) g.add(m);
  // lua
  const lua = new THREE.Mesh(new THREE.PlaneGeometry(0.5, 0.5), M.matLua);
  lua.position.set(lx, y0 + 0.3, -D / 2 + T + 0.38);
  g.add(lua);
  return {
    g, tuongNhom, tuong: TG, maiNhom, cuaTruc, lua, mo: 0, ha: {sau: 1, truoc: 1, trai: 1, phai: 1},
    denViTri: new THREE.Vector3(lx, y0 + 0.6, -D / 2 + T + 0.7),
    // va cham (toa do noi bo): doan tuong + hop noi that
    doan: [[-W / 2, -D / 2, W / 2, -D / 2], [-W / 2, -D / 2, -W / 2, D / 2], [W / 2, -D / 2, W / 2, D / 2], [-W / 2, D / 2, -CUA_R / 2, D / 2], [CUA_R / 2, D / 2, W / 2, D / 2]],
    hopNT: [[0.2, -0.2, 0.6, 0.4], [-W / 2 + T + 0.5, -D / 2 + T + 0.95, 0.55, 0.98], [kx, 0.75, 0.25, 0.6], [lx, -D / 2 + T + 0.25, 0.65, 0.3]],
  };
}
