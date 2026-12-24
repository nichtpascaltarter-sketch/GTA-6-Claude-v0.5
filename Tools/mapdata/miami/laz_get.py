"""laz_get.py URL SCAN.npy OUT.npz i,j-k,...   -> decode only those chunks of a remote LAZ (HTTP Range), output EPSG:6346 metres / NAVD88 metres"""
import sys; sys.path.insert(0,'scripts')
from laz_range import rng,head
import numpy as np, io, laspy, subprocess, concurrent.futures as cf, pyproj
u,scan,out,sel=sys.argv[1:5]
a=np.load(scan); H=head(u); size=int(subprocess.run(['curl','-sSI','-m','60',u],capture_output=True,text=True).stdout.lower().split('content-length:')[1].split()[0]); tail=rng(u,H['ct'],size-1)
idx=[]
for p in sel.split(','):
    if '-' in p: x,y=map(int,p.split('-')); idx+=list(range(x,y+1))
    else: idx.append(int(p))
seg={}
def g(i): o,n=int(a[i,0]),int(a[i,1]); return o,rng(u,o,o+n-1)
with cf.ThreadPoolExecutor(6) as ex:
    for o,b in ex.map(g,idx): seg[o]=b
print('chunks',len(idx),'bytes',sum(map(len,seg.values())))
class F(io.RawIOBase):
    def __init__(s): s.p=0
    def readable(s): return True
    def seekable(s): return True
    def seek(s,o,w=0): s.p=o if w==0 else (s.p+o if w==1 else size+o); return s.p
    def tell(s): return s.p
    def readinto(s,b):
        n=len(b); q=s.p; d=b''
        if q<len(H['hdr']): d=H['hdr'][q:q+n]
        elif q>=H['ct']: d=tail[q-H['ct']:q-H['ct']+n]
        else:
            for o,v in seg.items():
                if o<=q<o+len(v): d=v[q-o:q-o+n]; break
            else: d=rng(u,q,min(q+n,size)-1)
        b[:len(d)]=d; s.p+=len(d); return len(d)
r=laspy.open(F(),laz_backend=laspy.LazBackend.Lazrs); parts=[]
for i in idx:
    r.seek(i*50000); p=r.read_points(50000); parts.append({k:np.asarray(v) for k,v in dict(x=p.x,y=p.y,z=p.z,cls=p.classification,inten=p.intensity,rn=p.return_number,nr=p.number_of_returns,src=p.point_source_id,t=p.gps_time,wh=p.withheld).items()})
d={k:np.concatenate([q[k] for q in parts]) for k in parts[0]}
T=pyproj.Transformer.from_crs(6438,6346,always_xy=True); d['x'],d['y']=T.transform(d['x'],d['y']); d['z']=(d['z']*1200/3937).astype('f4')
np.savez_compressed(out,**d); print(len(d['x']),'pts; bbox',d['x'].min(),d['y'].min(),d['x'].max(),d['y'].max()); import collections; print(collections.Counter(d['cls'].tolist()),'withheld',int(d['wh'].sum()))
