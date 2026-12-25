#!/usr/bin/env python3
"""Reads the blocks out of a Minecraft Bedrock world (.mcworld) for convert.py.

    python3 -I tools/minecraft/world.py WORLD.mcworld WORKDIR

Writes WORKDIR/mm.npy, the overworld as one number for each block (x, z, y), and WORKDIR/mm.json, the names of those numbers. A world is a zip archive around a
LevelDB database; the database is unpacked to a temporary folder and only read. Needs numpy.
"""
import glob, json, os, struct, sys, tempfile, zipfile, zlib
import numpy as np


# ---- the database: the latest value of every key ----
def varint(b,p):
    r=s=0
    while True:
        c=b[p]; p+=1; r|=(c&127)<<s; s+=7
        if c<128: return r,p
def inflate(b,t):
    if t==0: return b
    if t==2: return zlib.decompress(b)
    if t==4: return zlib.decompress(b,-15)
    raise ValueError('compression %d'%t)
def block(f,off,size):
    d=inflate(f[off:off+size],f[off+size]); n=struct.unpack('<I',d[-4:])[0]; end=len(d)-4-4*n; p=0; k=b''
    while p<end:
        sh,p=varint(d,p); ns,p=varint(d,p); vl,p=varint(d,p)
        k=k[:sh]+d[p:p+ns]; p+=ns; yield k,d[p:p+vl]; p+=vl
def table(path):
    f=open(path,'rb').read(); ft=f[-48:]; p=0
    _,p=varint(ft,p); _,p=varint(ft,p); o,p=varint(ft,p); s,p=varint(ft,p)
    for _,h in block(f,o,s):
        bo,q=varint(h,0); bs,q=varint(h,q)
        yield from block(f,bo,bs)
def log(path):
    f=open(path,'rb').read(); p=0; buf=b''
    while p+7<=len(f):
        if 32768-p%32768<7: p+=32768-p%32768; continue
        _,l,t=struct.unpack('<IHB',f[p:p+7]); d=f[p+7:p+7+l]; p+=7+l
        if t==0: break
        buf=d if t in(1,2) else buf+d
        if t in(1,4):
            seq,n=struct.unpack('<QI',buf[:12]); q=12
            for i in range(n):
                op=buf[q]; q+=1; kl,q=varint(buf,q); k=buf[q:q+kl]; q+=kl; v=None
                if op: vl,q=varint(buf,q); v=buf[q:q+vl]; q+=vl
                yield k,seq+i,v
def load(db):
    best={}
    def put(k,s,v):
        if k not in best or best[k][0]<s: best[k]=(s,v)
    for t in sorted(glob.glob(os.path.join(db,'*.ldb'))):
        for k,v in table(t):
            tr=struct.unpack('<Q',k[-8:])[0]; put(k[:-8],tr>>8,v if tr&255 else None)
    for l in glob.glob(os.path.join(db,'*.log')):
        for k,s,v in log(l): put(k,s,v)
    return {k:v for k,(s,v) in best.items() if v is not None}


# ---- the blocks ----
def nbt(b,p):
    def s(p): n=struct.unpack_from('<H',b,p)[0]; return b[p+2:p+2+n].decode('utf8','replace'),p+2+n
    def val(t,p):
        if t==1: return b[p],p+1
        if t==2: return struct.unpack_from('<h',b,p)[0],p+2
        if t==3: return struct.unpack_from('<i',b,p)[0],p+4
        if t==4: return struct.unpack_from('<q',b,p)[0],p+8
        if t==5: return struct.unpack_from('<f',b,p)[0],p+4
        if t==6: return struct.unpack_from('<d',b,p)[0],p+8
        if t==7: n=struct.unpack_from('<i',b,p)[0]; return list(b[p+4:p+4+n]),p+4+n
        if t==8: return s(p)
        if t==9:
            e=b[p]; n=struct.unpack_from('<i',b,p+1)[0]; p+=5; o=[]
            for _ in range(n): v,p=val(e,p); o.append(v)
            return o,p
        if t==10:
            o={}
            while b[p]:
                e=b[p]; k,p=s(p+1); o[k],p=val(e,p)
            return o,p+1
        raise ValueError(t)
    t=b[p]; _,p=s(p+1); return val(t,p)
with tempfile.TemporaryDirectory() as tmp:
    with zipfile.ZipFile(sys.argv[1]) as z:
        for n in z.namelist():  # only the tables and the log, by their plain names, wherever the archive says they belong
            if n.endswith(('.ldb', '.log')) and '/db/' in '/' + n: open(os.path.join(tmp, os.path.basename(n)), 'wb').write(z.read(n))
    d = load(tmp)
names={'minecraft:air':0}; lst=['minecraft:air']
subs={}
for k,v in d.items():
    if len(k)==10 and k[8]==47:
        x,z=struct.unpack('<ii',k[:8]); y=k[9]
        n=v[1]; p=2
        if n==0: continue
        h=v[p]; bits=h>>1; p+=1
        if bits:
            per=32//bits; nw=(4096+per-1)//per
            w=np.frombuffer(v,'<u4',nw,p); p+=4*nw
            idx=((w[:,None]>>(np.arange(per,dtype=np.uint32)*bits))&((1<<bits)-1)).reshape(-1)[:4096]
        else: idx=np.zeros(4096,int)
        cnt=struct.unpack_from('<i',v,p)[0]; p+=4; pal=[]
        for _ in range(cnt):
            e,p=nbt(v,p); st=e.get('states',{}); nm=e['name']
            if nm!='minecraft:air': nm+='|'+','.join('%s=%s'%(a,c) for a,c in sorted(st.items()) if 'color' in a or 'type' in a or a=='top_slot_bit')
            if nm not in names: names[nm]=len(lst); lst.append(nm)
            pal.append(names[nm])
        a=np.array(pal,np.uint16)[idx]
        if a.any(): subs[(x,y,z)]=a.reshape(16,16,16) # x,z,y
xs=[k[0] for k in subs]; zs=[k[2] for k in subs]
x0,x1,z0,z1=min(xs),max(xs),min(zs),max(zs); print('chunks', x0, x1, z0, z1, 'kinds of block', len(lst)); os.makedirs(sys.argv[2], exist_ok=True)
V=np.zeros(((x1-x0+1)*16,(z1-z0+1)*16,256),np.uint16)
for (x,y,z),a in subs.items(): V[(x-x0)*16:(x-x0)*16+16,(z-z0)*16:(z-z0)*16+16,y*16:y*16+16]=a
np.save(sys.argv[2]+'/mm.npy',V); json.dump(dict(names=lst,x0=x0*16,z0=z0*16),open(sys.argv[2]+'/mm.json','w'),default=str)
