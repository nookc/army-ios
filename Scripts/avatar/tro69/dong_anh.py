#!/usr/bin/env python3
"""dong_anh.py THU_MUC_ANH... --app JAR_APP [--jar JAR_J2ME]
Moi thu muc co cac cap  <ten>.png (1 diem anh / diem, moi ban dung) + <ten>@4x.png (ban net cao, dung 4 lan rong x cao). Dong vao jar:
  tro/<ten>.png (ca 2 jar) + hdx/<crc32 cua tep 1x>.png + ma crc trong hdx/ds (chi jar app).
Chi co <ten>.png: app HD tu phong to (xBRZ). Chay lai nhieu lan duoc."""
import sys, os, io, struct, zlib, zipfile, subprocess, tempfile, shutil, glob
import numpy as np
from PIL import Image
try: import imagequant
except ImportError: imagequant = None

def png(im, sai=0.0):
    """tep PNG nho nhat: bang 256 mau + hat (imagequant) neu lech trung binh <= sai (thang 255, da nhan do trong), khong thi giu du mau"""
    b = io.BytesIO(); im.save(b, 'PNG', optimize=True); r = b.getvalue()
    if sai > 0 and imagequant is not None:
        q = imagequant.quantize_pil_image(im, dithering_level=1.0, max_colors=256, min_quality=0, max_quality=100)
        a = np.asarray(im).astype(np.float32); c = np.asarray(q.convert('RGBA')).astype(np.float32); A = a[..., 3:] / 255; C = c[..., 3:] / 255
        m = A[..., 0] > 0.02; e = float(np.abs(a[..., :3] * A - c[..., :3] * C)[m].mean()) if m.any() else 0.0
        b = io.BytesIO(); q.save(b, 'PNG', optimize=True)
        if e <= sai and len(b.getvalue()) < len(r): r = b.getvalue()
    return r

BANG = ('dx_gamt', 'dx_quangt')          # app doi mau luc chay bang cach sua khuc PLTE (DxMau) -> tep phai la PNG bang mau
def png_bang(im):
    a = np.asarray(im).copy(); a[a[..., 3] == 0] = 0; u, k = np.unique(a.reshape(-1, 4), axis=0, return_inverse=True); assert len(u) <= 256, len(u)
    p = Image.fromarray(k.reshape(a.shape[:2]).astype(np.uint8), 'P'); p.putpalette(u[:, :3].tobytes() + b'\0' * (768 - 3 * len(u))); b = io.BytesIO(); p.save(b, 'PNG', transparency=bytes(u[:, 3].tolist())); return b.getvalue()

def png_hd(im, he_so=4, sai=1.9, bang=False):
    b = png_bang(im) if bang else png(im, sai); sau = 8 + 4 + 4 + 13 + 4; ch = b'apHd' + bytes([he_so])
    return b[:sau] + struct.pack('>I', 1) + ch + struct.pack('>I', zlib.crc32(ch) & 0xFFFFFFFF) + b[sau:]

DOI2 = ('dx_lua1', 'dx_lua2', 'dx_lua3', 'dx_luabanh', 'dx_bung', 'dx_gamt', 'dx_quangt', 'dx_vetlua', 'dx_hat', 'dx_tanlua')      # ban 69: lua doi mau cua xe NGUOI KHAC dung ban 2x (tro/<ten>h.png, chi app)
def png_2x(h, bang):
    x = np.asarray(h).astype(np.float32); al = x[..., 3:] / 255; q = np.concatenate([x[..., :3] * al, x[..., 3:]], -1); H, W = q.shape[:2]; q = q.reshape(H // 2, 2, W // 2, 2, 4).mean((1, 3)); A = q[..., 3:]
    if bang: c = x[..., :3][x[..., 3] > 200].mean(0) if (x[..., 3] > 200).any() else x[..., :3][x[..., 3] == x[..., 3].max()].mean(0); r = np.broadcast_to(c, q[..., :3].shape)
    else: r = np.where(A > 0, q[..., :3] * 255 / np.maximum(A, 1e-3), 0)
    im = Image.fromarray((np.clip(np.concatenate([r, A], -1), 0, 255) + .5).astype(np.uint8), 'RGBA')
    if bang: b = png_bang(im)
    else: t = io.BytesIO(); imagequant.quantize_pil_image(im, dithering_level=1.0, max_colors=256, min_quality=0, max_quality=100).save(t, 'PNG', optimize=True); b = t.getvalue()
    assert b'PLTE' in b[:80]; sau = 33; ch = b'apHd' + bytes([2]); return b[:sau] + struct.pack('>I', 1) + ch + struct.pack('>I', zlib.crc32(ch) & 0xFFFFFFFF) + b[sau:]

a = sys.argv[1:]; app = jar = None
if '--app' in a: i = a.index('--app'); app = a[i + 1]; del a[i:i + 2]
if '--jar' in a: i = a.index('--jar'); jar = a[i + 1]; del a[i:i + 2]
T = tempfile.mkdtemp(); os.makedirs(T + '/tro'); os.makedirs(T + '/hdx'); crcs = []; n = nhd = 0; b1 = b4 = 0; loi = []
for tm in a:
    for p in sorted(glob.glob(tm + '/*.png')):
        ten = os.path.basename(p)[:-4]
        if ten.endswith('@4x'): continue
        im = Image.open(p).convert('RGBA'); d = png_bang(im) if ten in BANG else png(im, 0.6); open(T + '/tro/%s.png' % ten, 'wb').write(d); n += 1; b1 += len(d)
        q = p[:-4] + '@4x.png'
        if os.path.exists(q):
            h = Image.open(q).convert('RGBA')
            if h.size != (im.width * 4, im.height * 4): loi.append('%s: 1x %s, 4x %s (phai dung 4 lan)' % (ten, im.size, h.size)); continue
            if app and ten in DOI2: open(T + '/app_%sh.png' % ten, 'wb').write(png_2x(h, ten in BANG))
            c = zlib.crc32(d) & 0xFFFFFFFF
            if c in crcs: loi.append('%s: trung noi dung voi anh khac' % ten); continue
            e = png_hd(h, bang=ten in BANG); open(T + '/hdx/%08x.png' % c, 'wb').write(e); crcs.append(c); nhd += 1; b4 += len(e)
if loi: print('LOI:\n  ' + '\n  '.join(loi)); sys.exit(1)
if app:
    ds = zipfile.ZipFile(app).read('hdx/ds'); co = [struct.unpack('>I', ds[i:i + 4])[0] for i in range(0, len(ds), 4)]
    for c in crcs:
        if c not in co: co.append(c)
    open(T + '/hdx/ds', 'wb').write(b''.join(struct.pack('>I', c) for c in co))
    os.makedirs(T + '/ap/tro')
    for f in glob.glob(T + '/app_*.png'): shutil.move(f, T + '/ap/tro/' + os.path.basename(f)[4:])
    subprocess.run(['zip', '-q', '-r', os.path.abspath(app), 'tro', 'hdx'], cwd=T, check=True)
    if os.listdir(T + '/ap/tro'): subprocess.run(['zip', '-q', '-r', os.path.abspath(app), 'tro'], cwd=T + '/ap', check=True)
if jar: subprocess.run(['zip', '-q', '-r', os.path.abspath(jar), 'tro'], cwd=T, check=True)
shutil.rmtree(T); print('%d anh (1x %d KB), %d ban 4x (%d KB)' % (n, b1 // 1024, nhd, b4 // 1024))
