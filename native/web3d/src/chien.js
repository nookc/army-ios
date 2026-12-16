// v8h-88b: Loan chien - robot bay 3D, dan (vet sang), no, so sat thuong.
import * as THREE from 'three';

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

  ban(a, b, laBot, xong) {
    const m = new THREE.Mesh(this.gDan, laBot ? this.mDanDo : this.mDanVang);
    // dau dan sang (quang tron) o mui truoc
    if (!this.mDauVang) {
      this.mDauVang = new THREE.SpriteMaterial({map: this.hat, color: 0xfff2b0, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false});
      this.mDauDo = new THREE.SpriteMaterial({map: this.hat, color: 0xff7a60, transparent: true, blending: THREE.AdditiveBlending, depthWrite: false});
    }
    const dau = new THREE.Sprite(laBot ? this.mDauDo : this.mDauVang);
    dau.scale.set(0.42, 0.42, 1);
    dau.position.z = 0.5;
    m.add(dau);
    m.position.copy(a);
    m.lookAt(b);
    this.scene.add(m);
    const kc = a.distanceTo(b);
    this.dan.push({m, a: a.clone(), b: b.clone(), t: 0, het: Math.max(0.05, kc / 34), xong});
    // loe nong
    this.chop(a, laBot ? 0xff6a40 : 0xfff0a0, 0.35, 8);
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

  noLon(p) {
    this.chop(p, 0xffb040, 1.4, 50);
    this.chop(p, 0xff5020, 1.0, 30);
    this.chop(p, 0x555555, 0.7, 24);
  }

  capNhat(dt) {
    for (let i = this.dan.length - 1; i >= 0; i--) {
      const d = this.dan[i];
      d.t += dt;
      const f = Math.min(1, d.t / d.het);
      d.m.position.lerpVectors(d.a, d.b, f);
      if (f >= 1) {
        this.scene.remove(d.m);
        this.dan.splice(i, 1);
        if (d.xong) d.xong();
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
