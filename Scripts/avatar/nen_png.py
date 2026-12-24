# nen_png.py JAR... : nen lai PNG trong jar KHONG mat net (chi doi bo loc + deflate, giu nguyen kieu mau, bang mau, so bit) ; nho ket qua theo sha1 de lan sau khoi lam lai
import sys, zipfile, hashlib, os, time
from multiprocessing import Pool
import oxipng, struct, zlib
C='/tmp/t284/png_cache'; os.makedirs(C,exist_ok=True)
def mot(d):
    p=C+'/'+hashlib.sha1(d).hexdigest()
    if os.path.exists(p): return open(p,'rb').read()
    try: o=oxipng.optimize_from_memory(d,level=5 if len(d)<400000 else 4,bit_depth_reduction=False,color_type_reduction=False,palette_reduction=False,grayscale_reduction=False,interlace=None,strip=oxipng.StripChunks.none(),optimize_alpha=False)
    except Exception: o=d
    if len(o)>=len(d): o=d
    open(p+'.t%d'%os.getpid(),'wb').write(o); os.replace(p+'.t%d'%os.getpid(),p); return o
if __name__=='__main__':
    for j in sys.argv[1:]:
        t=time.time(); z=zipfile.ZipFile(j); L=z.infolist(); D=[z.read(i.filename) for i in L]
        ds=next((d for i,d in zip(L,D) if i.filename=='hdx/ds'),b''); giu={ds[q:q+4] for q in range(0,len(ds)-3,4)}      # app HD tim ban net theo CRC32 cua BYTE GOC (HdGoi, DxMau) -> anh nao co trong hdx/ds thi giu nguyen tung byte
        k=[n for n,d in enumerate(D) if d[:8]==b'\x89PNG\r\n\x1a\n' and struct.pack('>I',zlib.crc32(d)) not in giu]
        with Pool(2) as p:
            for n,o in zip(k,p.imap(mot,[D[n] for n in k],chunksize=4)): D[n]=o
        r=zipfile.ZipFile(j+'.nen','w',zipfile.ZIP_DEFLATED,compresslevel=9)
        for i,d in zip(L,D):
            q=zipfile.ZipInfo(i.filename,i.date_time); q.external_attr=i.external_attr; q.create_system=i.create_system; q.compress_type=zipfile.ZIP_DEFLATED if not i.is_dir() else zipfile.ZIP_STORED; r.writestr(q,d,compresslevel=9)
        r.close(); a,b=os.path.getsize(j),os.path.getsize(j+'.nen'); print(j,len(k),'png',a,'->',b,round(b/a,4),'giay',round(time.time()-t)); os.replace(j+'.nen',j) if b<a else os.remove(j+'.nen')
