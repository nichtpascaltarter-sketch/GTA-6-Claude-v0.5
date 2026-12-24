import sys; sys.path.insert(0,'scripts')
from geo import *
import io,contextlib,math
with contextlib.redirect_stdout(io.StringIO()): import frontage as F
def stv(X,Y,CL=F.CL):
    # vectorised station/offset using local segment
    c=np.array(CL.coords); S=np.concatenate([[0],np.cumsum(np.hypot(*np.diff(c,axis=0).T))]); best=np.full(len(X),1e9); s=np.zeros(len(X)); t=np.zeros(len(X))
    for i in range(len(c)-1):
        d=c[i+1]-c[i]; L=np.hypot(*d); u=d/L; rx=X-c[i][0]; ry=Y-c[i][1]; a=rx*u[0]+ry*u[1]; ac=np.clip(a,0,L); dist=np.hypot(rx-ac*u[0],ry-ac*u[1]); off=rx*u[1]-ry*u[0]; m=dist<best
        best[m]=dist[m]; s[m]=S[i]+ac[m]; t[m]=off[m]
    return s,t
if __name__=='__main__':
    f,s0,s1=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>=s0)&(s<=s1); t=t[m];z=d['z'][m];c=d['cls'][m];I=d['inten'][m]; s=s[m]
    print('n',m.sum(),'intensity',np.percentile(I,[1,50,99]))
    print('  t | n | ground p10 p50 | all p2 p50 | low(<2.5m) p95 above ground | mean intensity of ground')
    for a in np.arange(-14,110,float(sys.argv[4]) if len(sys.argv)>4 else 1.0):
        w=float(sys.argv[4]) if len(sys.argv)>4 else 1.0
        k=(t>=a)&(t<a+w); g=k&(c==2)
        if g.sum()<5: print(round(a,2),k.sum(),'no ground', np.round(np.percentile(z[k],[5,50,95]),2) if k.sum()>5 else ''); continue
        gz=np.percentile(z[g],[10,50]); lo=k&(z<gz[1]+2.5); print(round(a,2),k.sum(),np.round(gz,2),np.round(np.percentile(z[k],[2,50]),2),round(np.percentile(z[lo],95)-gz[1],2),int(I[g].mean()), round(I[g].std()))
