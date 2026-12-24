"""Read only the wanted chunks of a remote LAZ file by HTTP Range.
laz_range.py scan URL OUT.npy        -> one row per chunk: file offset, byte length, first point X Y Z, gps time
laz_range.py get URL OUT.npy minx miny maxx maxy(ftUS) OUT.npz"""
import sys,struct,subprocess,numpy as np,io,concurrent.futures as cf
def rng(u,a,b):
    for _ in range(4):
        r=subprocess.run(['curl','-sS','-f','-m','120','-r',f'{a}-{b}',u],capture_output=True)
        if r.returncode==0 and len(r.stdout)==b-a+1: return r.stdout
    raise RuntimeError(r.stderr.decode()[:200]+f' got {len(r.stdout)}')
def head(u):
    h=rng(u,0,1023); off=struct.unpack('<I',h[96:100])[0]; n=struct.unpack('<I',h[100:104])[0]; hs=struct.unpack('<H',h[94:96])[0]; fmt=h[104]&0x3f; rl=struct.unpack('<H',h[105:107])[0]
    sc=struct.unpack('<3d',h[131:155]); of=struct.unpack('<3d',h[155:179]); npt=struct.unpack('<Q',h[247:255])[0]
    full=rng(u,0,off+7); p=hs; laszip=None
    for i in range(n):
        uid=full[p+2:p+18].split(b'\0')[0].decode(errors='replace'); rid,ln=struct.unpack('<HH',full[p+18:p+22]); 
        if 'laszip' in uid.lower(): laszip=full[p+54:p+54+ln]
        p+=54+ln
    ct=struct.unpack('<q',full[off:off+8])[0]
    return dict(off=off,fmt=fmt,rl=rl,sc=sc,of=of,npt=npt,laszip=laszip,ct=ct,hdr=full)
if __name__=='__main__':
    import lazrs
    u=sys.argv[2]; H=head(u); print({k:v for k,v in H.items() if k not in('hdr','laszip')}, 'laszip vlr',len(H['laszip']))
    vlr=lazrs.LazVlr(H['laszip']); print('chunk size',vlr.chunk_size(),'variable',vlr.uses_variable_size_chunks())
    size=int(subprocess.run(['curl','-sSI','-m','60',u],capture_output=True,text=True).stdout.lower().split('content-length:')[1].split()[0])
    tail=rng(u,H['ct'],size-1); nch=struct.unpack('<I',tail[4:8])[0]; print('file',size,'chunk table at',H['ct'],'chunks',nch)
    if sys.argv[1]=='scan':
        class F(io.RawIOBase):
            def __init__(s): s.p=0
            def readable(s): return True
            def seekable(s): return True
            def seek(s,o,w=0): s.p=o if w==0 else (s.p+o if w==1 else size+o); return s.p
            def tell(s): return s.p
            def readinto(s,b):
                n=len(b); a=s.p
                if a<len(H['hdr']): d=H['hdr'][a:a+n]
                elif a>=H['ct']: d=tail[a-H['ct']:a-H['ct']+n]
                else: d=rng(u,a,min(a+n,size)-1)
                b[:len(d)]=d; s.p+=len(d); return len(d)
        f=F(); f.seek(H['off']); tab=lazrs.read_chunk_table(f,vlr); print('table',len(tab),tab[:3])
        off=H['off']+8; rows=[]
        for c in tab:
            npts,nb=c if isinstance(c,tuple) else (None,c); rows.append([off,nb]); off+=nb
        def g(r):
            b=rng(u,r[0],r[0]+H['rl']-1); x,y,z=struct.unpack('<3i',b[:12]); t=struct.unpack('<d',b[22:30])[0]; return [r[0],r[1],x*H['sc'][0]+H['of'][0],y*H['sc'][1]+H['of'][1],z*H['sc'][2]+H['of'][2],t]
        with cf.ThreadPoolExecutor(8) as ex: a=np.array(list(ex.map(g,rows)))
        np.save(sys.argv[3],a); print(a.shape); print('t',a[:,5].min(),a[:,5].max()); print(a[:8].round(1)); print('sum bytes',a[:,1].sum())
