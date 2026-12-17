// v8h-88i: sung 3D that cam tren tay nhan vat. Nong sung chi dung huong ban (xoay that trong khong gian),
// di chuyen thi sung dung yen (khong lac theo buoc chan). Goc sung = bang sung, nong doc theo +Z.
import * as THREE from 'three';

export const DAI_NONG = 0.86;   // tu bang sung toi dau nong
let VLS = null;
export function taoSung() {
  if (!VLS) VLS = {
    thep: new THREE.MeshStandardMaterial({color: 0x23262a, roughness: 0.38, metalness: 0.9, transparent: true}),
    nhua: new THREE.MeshStandardMaterial({color: 0x15171a, roughness: 0.75, metalness: 0.2, transparent: true}),
    go: new THREE.MeshStandardMaterial({color: 0x5a3a20, roughness: 0.6, metalness: 0.05, transparent: true}),
    kinh: new THREE.MeshStandardMaterial({color: 0x081018, roughness: 0.05, metalness: 1, emissive: 0x2060a0, emissiveIntensity: 0.5, transparent: true}),
  };
  const g = new THREE.Group(), t = new THREE.Group();
  g.add(t);
  const them = (geo, m, x, y, z, rx = 0) => { const o = new THREE.Mesh(geo, m); o.position.set(x, y, z); o.rotation.x = rx; o.castShadow = true; t.add(o); return o; };
  const H = Math.PI / 2;
  them(new THREE.BoxGeometry(0.062, 0.1, 0.34), VLS.thep, 0, 0.02, 0.08);                       // hop khoa nong
  them(new THREE.BoxGeometry(0.058, 0.07, 0.26), VLS.nhua, 0, 0.02, 0.38);                      // op lot tay
  them(new THREE.CylinderGeometry(0.017, 0.019, 0.36, 8), VLS.thep, 0, 0.035, 0.62, H);         // nong
  them(new THREE.CylinderGeometry(0.027, 0.027, 0.08, 8), VLS.thep, 0, 0.035, 0.82, H);         // loa che lua
  them(new THREE.CylinderGeometry(0.011, 0.011, 0.3, 6), VLS.thep, 0, 0.075, 0.5, H);           // ong trich khi
  them(new THREE.BoxGeometry(0.012, 0.05, 0.02), VLS.thep, 0, 0.09, 0.66);                      // dau ruoi
  them(new THREE.BoxGeometry(0.05, 0.085, 0.26), VLS.go, 0, -0.012, -0.2, 0.1);                 // bang sung
  them(new THREE.BoxGeometry(0.054, 0.1, 0.03), VLS.nhua, 0, -0.03, -0.335, 0.1);
  them(new THREE.BoxGeometry(0.045, 0.13, 0.055), VLS.nhua, 0, -0.085, -0.02, -0.3);            // tay cam
  them(new THREE.BoxGeometry(0.04, 0.2, 0.07), VLS.thep, 0, -0.12, 0.17, 0.28);                 // hop tiep dan cong
  them(new THREE.CylinderGeometry(0.024, 0.024, 0.2, 10), VLS.thep, 0, 0.115, 0.1, H);          // kinh ngam
  them(new THREE.CylinderGeometry(0.03, 0.024, 0.04, 10), VLS.thep, 0, 0.115, 0.215, H);
  them(new THREE.CylinderGeometry(0.026, 0.026, 0.006, 10), VLS.kinh, 0, 0.115, 0.238, H);
  them(new THREE.BoxGeometry(0.02, 0.03, 0.03), VLS.thep, 0, 0.085, 0.04);
  them(new THREE.BoxGeometry(0.02, 0.03, 0.03), VLS.thep, 0, 0.085, 0.16);
  g.userData.trong = t;
  return g;
}
