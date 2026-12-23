#!/usr/bin/env python3
"""chu_hoa.py <jar app> : them chu HOA co dau (Ô Ấ Ư Ế ...) vao 4 bo chu cua ban app (normal, border, arial, black).
Truoc day bang chu chi co chu thuong co dau nen "Ông Đồ" hien "ông Đồ".
 - normal/font/<ten>  : noi them ky tu + be rong
 - normal/font.av     : dai anh goc (do hoa thuong) noi them hang = hang chu thuong nhu cu (nhin nhu truoc)
 - hdx/<crc>.png + ds : dai anh HD x4 noi them hang chu hoa ve tu Baloo 2
"""
import io, struct, sys, zipfile, zlib, shutil, os
sys.path.insert(0, '/tmp/hd/Scripts/avatar/hd')
import mkhdfont as M
from PIL import Image, ImageFont

HOA = "ÁÀẢÃẠĂẮẰẲẴẶÂẤẦẨẪẬÉÈẺẼẸÊẾỀỂỄỆÍÌỈĨỊÓÒỎÕỌÔỐỒỔỖỘƠỚỜỞỠỢÚÙỦŨỤƯỨỪỬỮỰÝỲỶỸỴ"
import unicodedata


def goc(ch):
    b = unicodedata.normalize('NFD', ch)[0]
    return b


def enc(b):
    return M.dec(b)


def dong_goi(ents):
    """nguoc cua M.doc_goi"""
    out = bytearray([len(ents)])
    blob = b''
    for n, d in ents:
        e = enc(n.encode('latin1'))
        out += bytes([len(e)]) + e + struct.pack('>H', len(d))
        blob += d
    return bytes(out) + enc(blob)


def png(im):
    b = io.BytesIO(); im.save(b, 'PNG'); return b.getvalue()


def lam(jar):
    z = zipfile.ZipFile(jar)
    if z.testzip():
        raise SystemExit('jar hong')
    fav = z.read('normal/font.av')
    goi = M.doc_goi(fav)
    # giu dung thu tu
    n = fav[0]; p = 1; ten = []
    for _ in range(n):
        ln = fav[p]; p += 1; ten.append(M.dec(fav[p:p + ln]).decode('latin1')); p += ln + 2
    assert dong_goi([(t, goi[t]) for t in ten]) == fav, 'goi font khong khop'
    ds = z.read('hdx/ds'); ma = [struct.unpack('>I', ds[i:i + 4])[0] for i in range(0, len(ds), 4)]
    moi = {}; bo = set()
    for i, nm in enumerate(M.NAMES[:4]):
        d = z.read('normal/font/' + nm)
        ln = struct.unpack('>H', d[:2])[0]
        ch = d[2:2 + ln].decode('utf8'); ws = list(d[2 + ln:2 + ln + len(ch)]); cao = d[2 + ln + len(ch)]
        duoi = d[2 + ln + len(ch) + 1:]
        cu = goi['%d.png' % i]
        im = Image.open(io.BytesIO(cu)); im.load(); im = im.convert('RGBA'); W = im.width
        crc = zlib.crc32(cu) & 0xFFFFFFFF
        hd = Image.open(io.BytesIO(z.read('hdx/%08x.png' % crc))).convert('RGBA'); S = hd.width // W
        assert S == 4 and hd.height == len(ch) * cao * S, (nm, hd.size, len(ch), cao)
        them = [c for c in HOA if c not in ch]
        im2 = Image.new('RGBA', (W, (len(ch) + len(them)) * cao), (0, 0, 0, 0)); im2.paste(im, (0, 0))
        hd2 = Image.new('RGBA', (W * S, (len(ch) + len(them)) * cao * S), (0, 0, 0, 0)); hd2.paste(hd, (0, 0))
        k = dict(M.KIEU[nm])
        ws2 = list(ws); ch2 = ch
        for t, c in enumerate(them):
            r = len(ch) + t
            w = ws[ch.index(goc(c))] + (1 if c in 'ƠỚỜỞỠỢƯỨỪỬỮỰ' else 0)
            th = c.lower(); q = ch.index(th)
            dx = max(0, (w - ws[q]) // 2)
            im2.paste(im.crop((0, q * cao, W, (q + 1) * cao)), (dx, r * cao))
            kk = dict(k)
            # chu hai tang dau (Ấ Ế Ổ ...): neu dinh dau vuot o thi ha co chu
            f = M.font(kk['size'], kk['wght']); top = f.getbbox(c, anchor='ls')[1]; v = kk.get('vien', (0,))[0]
            while kk['base'] * S + top - v < -0.5 and kk['size'] > 34:
                kk['size'] -= 1
                f = M.font(kk['size'], kk['wght']); top = f.getbbox(c, anchor='ls')[1]
            hd2.alpha_composite(M.ve_chu(c, kk, w, W, cao), (0, r * cao * S))
            ws2.append(w); ch2 += c
        u = ch2.encode('utf8')
        moi['normal/font/' + nm] = struct.pack('>H', len(u)) + u + bytes(ws2) + bytes([cao]) + duoi
        b = png(im2); goi['%d.png' % i] = b
        c2 = zlib.crc32(b) & 0xFFFFFFFF
        bo.add('hdx/%08x.png' % crc); ma[ma.index(crc)] = c2
        moi['hdx/%08x.png' % c2] = M.png_hd(hd2, S)
        print('%-7s +%d chu, dai HD %s, %d KB' % (nm, len(them), hd2.size, len(moi['hdx/%08x.png' % c2]) // 1024))
    for t in ten:
        assert len(goi[t]) < 65536
    moi['normal/font.av'] = dong_goi([(t, goi[t]) for t in ten])
    moi['hdx/ds'] = b''.join(struct.pack('>I', x) for x in ma)
    tam = jar + '.tam'
    with zipfile.ZipFile(tam, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as o:
        for i in z.infolist():
            if i.filename in moi or i.filename in bo:
                continue
            o.writestr(i, z.read(i.filename), compress_type=i.compress_type)
        for a, b in moi.items():
            o.writestr(a, b, compress_type=zipfile.ZIP_STORED if a.endswith('.png') else zipfile.ZIP_DEFLATED)
    z.close(); os.replace(tam, jar)


if __name__ == '__main__':
    lam(sys.argv[1])
