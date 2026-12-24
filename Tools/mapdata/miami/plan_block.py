import sys; sys.path.insert(0,'scripts')
from geo import *
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): import frontage as F
import math
def corners(s0,s1,t0,t1):
    P=[]
    for s,t in((s0,t0),(s0,t1),(s1,t1),(s1,t0)):
        q=F.CL.interpolate(s); a=F.CL.interpolate(max(s-1,0)); b=F.CL.interpolate(min(s+1,F.CL.length)); dx,dy=b.x-a.x,b.y-a.y; n=math.hypot(dx,dy); P.append((q.x+t*dy/n,q.y-t*dx/n))
    return P
if __name__=='__main__':
    from ept import EPT
    import collections
    e=EPT(sys.argv[1]); s0,s1,t0,t1=map(float,sys.argv[2:6]); P=corners(s0,s1,t0,t1)
    bb=(min(p[0] for p in P),min(p[1] for p in P),max(p[0] for p in P),max(p[1] for p in P)); print('bbox',[round(v,1) for v in bb])
    c=collections.Counter();n=collections.Counter()
    for k,p in e.nodes(bb): d=int(k.split('-')[0]); c[d]+=p; n[d]+=1
    t=0
    for d in sorted(c): t+=c[d]; print(d,n[d],c[d],t)
