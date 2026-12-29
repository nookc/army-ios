# hinh86.py JAR RA : thay / them hinh net (hdx) lan 316 vao jar app ; lg.png moi co ma CRC moi -> them vao hdx/ds
import sys,struct,zlib,zipfile,os,io,subprocess,tempfile,shutil,json
J,RA=sys.argv[1:]; T=tempfile.mkdtemp(); os.makedirs(T+'/hdx'); H=RA+'/hdx/'
def danh(f,k,kieu=None):
    b=open(f,'rb').read(); assert b[:4]==b'\x89PNG'; i=8; o=b[:8]
    while i<len(b):                                                      # bo chunk apHd cu neu co
        l=struct.unpack('>I',b[i:i+4])[0]; t=b[i+4:i+8]
        if t!=b'apHd': o+=b[i:i+12+l]
        i+=12+l
    d=b'apHd'+(bytes([k,kieu]) if kieu else bytes([k])); return o[:33]+struct.pack('>I',len(d)-4)+d+struct.pack('>I',zlib.crc32(d))+o[33:]
z=zipfile.ZipFile(J); ds=z.read('hdx/ds'); co={ds[i:i+4].hex() for i in range(0,len(ds),4)}; ten=set(z.namelist()); lg='%08x'%zlib.crc32(open(RA+'/lg.png','rb').read()); n=0
doi=json.load(open(RA+'/doi.json')); bo=[k for k in doi if k in co]; ds=b''.join(ds[i:i+4] for i in range(0,len(ds),4) if ds[i:i+4].hex() not in doi); co-=set(doi)
if bo: subprocess.run(['zip','-q','-d',J]+['hdx/%s.png'%k for k in bo if 'hdx/%s.png'%k in ten],check=True)
for f in sorted(os.listdir(H)):
    b=f[:-4]
    if b in doi: b=doi[b]; ds+=b'' if b in co else bytes.fromhex(b); co.add(b)                       # hinh thuong trong jar da ve lai: ma CRC moi
    elif b=='lg': b=lg
    elif b.startswith('sv_'):                                            # hinh net 6x cua hinh vat the may chu gui (hd4) : ten = ma CRC cua tep may chu
        b='%08x'%zlib.crc32(open(RA+'/sv/hd4/object/'+b[3:]+'.png','rb').read()); ds+=b'' if b in co else bytes.fromhex(b); co.add(b)
    elif not b.startswith('p_'): assert b in co and 'hdx/%s.png'%b in ten,b
    d=danh(H+f,6,None if b.startswith('p_') else 2); open(T+'/hdx/%s.png'%b,'wb').write(d); n+=1
if lg not in co: ds+=bytes.fromhex(lg)
open(T+'/hdx/ds','wb').write(ds); subprocess.run(['zip','-q','-0','-r',J,'hdx'],cwd=T,check=True); shutil.rmtree(T); print('hinh',n,'ds',len(ds)//4,'lg',lg)
