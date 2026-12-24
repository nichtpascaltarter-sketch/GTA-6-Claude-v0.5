"""Minimal EPT (Entwine Point Tiles) reader: fetch only the nodes that touch a bounding box.
ept.py meta BASE | plan BASE minx miny maxx maxy | get BASE minx miny maxx maxy maxdepth OUT.npz"""
import sys, json, io, subprocess, concurrent.futures as cf, numpy as np
def http(u):
    for _ in range(3):
        r=subprocess.run(['curl','-sS','-f','-m','120',u],capture_output=True)
        if r.returncode==0: return r.stdout
    raise RuntimeError(u+' '+r.stderr.decode())
class EPT:
    def __init__(s,base): s.base=base.rstrip('/'); s.m=json.loads(http(s.base+'/ept.json')); s.h={}; s.loaded=set()
    def nb(s,k):
        d,x,y,z=map(int,k.split('-')); b=s.m['bounds']; w=(b[3]-b[0])/2**d
        return b[0]+x*w,b[1]+y*w,b[2]+z*w,b[0]+(x+1)*w,b[1]+(y+1)*w,b[2]+(z+1)*w
    def hit(s,k,bb):
        n=s.nb(k); return n[0]<bb[2] and n[3]>bb[0] and n[1]<bb[3] and n[4]>bb[1]
    def load(s,k):
        if k in s.loaded: return
        s.loaded.add(k); s.h.update({a:b for a,b in json.loads(http(f'{s.base}/ept-hierarchy/{k}.json')).items()})
    def nodes(s,bb,maxd=99):
        s.load('0-0-0-0'); out=[];st=['0-0-0-0']
        while st:
            k=st.pop()
            if k not in s.h or not s.hit(k,bb): continue
            if s.h[k]==-1:
                s.load(k)
                if s.h.get(k,-1)==-1: continue
            out.append((k,s.h[k]))
            d,x,y,z=map(int,k.split('-'))
            if d<maxd:
                for i in range(8): st.append(f'{d+1}-{2*x+(i&1)}-{2*y+((i>>1)&1)}-{2*z+((i>>2)&1)}')
        return out
    def get(s,bb,maxd,mind=0,workers=6):
        import laspy
        nn=[k for k,c in s.nodes(bb,maxd) if c>0 and int(k.split('-')[0])>=mind]
        tot=0;parts=[]
        def f(k): return k,http(f'{s.base}/ept-data/{k}.laz')
        with cf.ThreadPoolExecutor(workers) as ex:
            for k,b in ex.map(f,nn):
                tot+=len(b); l=laspy.read(io.BytesIO(b))
                x=np.asarray(l.x);y=np.asarray(l.y);z=np.asarray(l.z)
                m=(x>=bb[0])&(x<=bb[2])&(y>=bb[1])&(y<=bb[3])
                if m.any():
                    d={'x':x[m],'y':y[m],'z':z[m],'cls':np.asarray(l.classification)[m],'inten':np.asarray(l.intensity)[m],'rn':np.asarray(l.return_number)[m],'nr':np.asarray(l.number_of_returns)[m],'src':np.asarray(l.point_source_id)[m]}
                    if hasattr(l,'red'): d.update(r=np.asarray(l.red)[m],g=np.asarray(l.green)[m],b=np.asarray(l.blue)[m])
                    try: d['t']=np.asarray(l.gps_time)[m]
                    except Exception: pass
                    parts.append(d)
        print('nodes',len(nn),'bytes',tot)
        return {k:np.concatenate([p[k] for p in parts]) for k in parts[0]} if parts else {}
if __name__=='__main__':
    e=EPT(sys.argv[2])
    if sys.argv[1]=='meta':
        m=e.m; print('points',m['points'],'type',m['dataType'],'span',m.get('span'),'boundsConforming',m['boundsConforming']); s=m['srs']; print('srs',s.get('authority'),s.get('horizontal'),s.get('vertical'),(s.get('wkt') or '')[:1200])
        for d in m['schema']: print('  ',d['name'],d.get('scale'),d.get('minimum'),d.get('maximum'),(d.get('counts') or '')if d['name']=='Classification' else '')
    elif sys.argv[1]=='plan':
        bb=list(map(float,sys.argv[3:7])); import collections; c=collections.Counter();n=collections.Counter()
        for k,p in e.nodes(bb): d=int(k.split('-')[0]); c[d]+=p;n[d]+=1
        t=0
        for d in sorted(c): t+=c[d]; print('depth',d,'nodes',n[d],'points',c[d],'cum',t)
