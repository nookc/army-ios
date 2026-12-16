// v8h-88g: hieu ung moi truong - phan hoa / bui nang bay lo lung quanh nguoi choi, dan chim (hinh chim goc cua game) luon tren troi
import * as THREE from 'three';

const CHIM = 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAkAAAAMCAYAAACwXJejAAAAM0lEQVR42mPQ0DD5z4AHwOVxKcQQRxdA5jPikrhx4wwjYTcMHCDN4TAF6DRBHxEMbWSFALHkHS2H4C7hAAAAAElFTkSuQmCC';

export class MoiTruong {
  constructor(scene, hat) {
    this.scene = scene;
    // ---- phan hoa: 320 hat, hop 28 x 6 x 28 quanh nguoi choi, troi theo gio + lac lu
    const N = 320;
    this.N = N;
    this.p = new Float32Array(N * 3);
    this.s = new Float32Array(N * 4);
    for (let i = 0; i < N; i++) {
      this.p[i * 3] = (Math.random() - 0.5) * 28;
      this.p[i * 3 + 1] = 0.3 + Math.random() * 5.5;
      this.p[i * 3 + 2] = (Math.random() - 0.5) * 28;
      this.s[i * 4] = Math.random() * 6.28; this.s[i * 4 + 1] = 0.4 + Math.random() * 0.8;
      this.s[i * 4 + 2] = Math.random(); this.s[i * 4 + 3] = Math.random();
    }
    const g = new THREE.BufferGeometry();
    this.thuc = new Float32Array(N * 3);
    g.setAttribute('position', new THREE.BufferAttribute(this.thuc, 3));
    this.bui = new THREE.Points(g, new THREE.PointsMaterial({map: hat, color: 0xfff0c8, size: 0.11, transparent: true, opacity: 0.8,
      blending: THREE.AdditiveBlending, depthWrite: false, sizeAttenuation: true}));
    this.bui.frustumCulled = false;
    scene.add(this.bui);
    this.goc = null;
    // ---- chim: anh goc 9 x 12 (2 khung vo canh 9 x 6)
    const tA = new THREE.TextureLoader().load(CHIM);
    tA.magFilter = THREE.NearestFilter; tA.minFilter = THREE.NearestFilter; tA.colorSpace = THREE.SRGBColorSpace;
    tA.repeat.set(1, 0.5); tA.offset.set(0, 0.5);
    const tB = tA.clone(); tB.repeat.set(1, 0.5); tB.offset.set(0, 0);
    tA.onUpdate = () => { tB.needsUpdate = true; };
    this.tex = [tA, tB];
    this.chim = [];
    for (let d = 0; d < 4; d++) {
      const dan = {cx: 0, cz: 0, r: 18 + d * 9, cao: 20 + d * 4, toc: (0.10 + d * 0.025) * (d % 2 ? -1 : 1), pha: d * 1.7, con: []};
      for (let k = 0; k < 6; k++) {
        const sp = new THREE.Sprite(new THREE.SpriteMaterial({map: tA, transparent: true, alphaTest: 0.3, fog: false}));
        sp.scale.set(0.9, 0.6, 1);
        scene.add(sp);
        dan.con.push({sp, lx: (k % 3) * 1.4 - (k > 2 ? 0.7 : 0), lz: -Math.floor(k / 3) * 1.2 - Math.abs(k % 3 - 1) * 0.6, vo: Math.random() * 6});
      }
      this.chim.push(dan);
    }
  }

  datMap(w, h) { for (const d of this.chim) { d.cx = w / 2 + (Math.random() - 0.5) * w * 0.3; d.cz = h / 2 + (Math.random() - 0.5) * h * 0.3; } }

  capNhat(t, dt, cx, cy, cz) {
    // phan hoa: toa do tuong doi trong hop quanh nguoi choi, quan lai khi ra khoi hop
    const p = this.p, s = this.s, th = this.thuc;
    for (let i = 0; i < this.N; i++) {
      const j = i * 3;
      p[j] += (0.35 + Math.sin(t * 0.7 + s[i * 4]) * 0.3) * dt;
      p[j + 1] += Math.sin(t * s[i * 4 + 1] + s[i * 4]) * 0.12 * dt;
      p[j + 2] += (0.15 + Math.cos(t * 0.5 + s[i * 4] * 2) * 0.3) * dt;
      let x = cx + p[j], z = cz + p[j + 2];
      // giu hat trong hop khi nguoi choi chay
      x = cx + ((((x - cx) + 14) % 28 + 28) % 28) - 14;
      z = cz + ((((z - cz) + 14) % 28 + 28) % 28) - 14;
      p[j] = x - cx; p[j + 2] = z - cz;
      if (p[j + 1] > 6) p[j + 1] = 0.3; else if (p[j + 1] < 0.2) p[j + 1] = 5.8;
      th[j] = x; th[j + 1] = cy + p[j + 1]; th[j + 2] = z;
    }
    this.bui.geometry.attributes.position.needsUpdate = true;
    this.bui.material.opacity = 0.55 + Math.sin(t * 1.3) * 0.15;
    // chim: dan bay vong tron theo doi hinh chu V, vo canh
    for (const d of this.chim) {
      const a = t * d.toc + d.pha;
      const hx = Math.cos(a), hz = Math.sin(a);
      const fx = -hz * Math.sign(d.toc), fz = hx * Math.sign(d.toc);   // huong bay
      const bx = d.cx + hx * d.r, bz = d.cz + hz * d.r, by = d.cao + Math.sin(t * 0.4 + d.pha) * 1.5;
      for (const c of d.con) {
        const px = bx + fx * c.lz + -fz * c.lx, pz = bz + fz * c.lz + fx * c.lx;
        c.sp.position.set(px, by + Math.sin(t * 2 + c.vo) * 0.2, pz);
        c.sp.material.map = this.tex[Math.floor(t * 6 + c.vo) % 2];
      }
    }
  }
}
