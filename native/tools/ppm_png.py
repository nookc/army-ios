"""ppm_png.py THU_MUC : doi moi tep .ppm (P6) trong thu muc thanh .png, bo tep .ppm (khong can thu vien ngoai)"""
import glob, os, struct, sys, zlib
for p in glob.glob(os.path.join(sys.argv[1], '*.ppm')):
    b = open(p, 'rb').read()
    try:
        dau, co, mx, px = b.split(b'\n', 3)
        w, h = map(int, co.split())
    except Exception:
        continue
    r = b''.join(b'\0' + px[y * w * 3:(y + 1) * w * 3] for y in range(h))
    k = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(p[:-3] + 'png', 'wb').write(b'\x89PNG\r\n\x1a\n' + k(b'IHDR', struct.pack('>2I5B', w, h, 8, 2, 0, 0, 0)) + k(b'IDAT', zlib.compress(r, 6)) + k(b'IEND', b''))
    os.remove(p)
