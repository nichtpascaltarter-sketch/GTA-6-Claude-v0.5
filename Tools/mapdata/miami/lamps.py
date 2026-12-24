import sys; sys.path.insert(0,'scripts')
from prof import stv
from geo import *
import numpy as np
from scipy import ndimage as nd
from scipy.spatial import cKDTree
f,s0,s1,t0,t1=sys.argv[1],*map(float,sys.argv[2:6]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0-3)&(s<s1+3)&(t>t0-3)&(t<t1+3); X,Y,s,t,z,c=d['x'][m],d['y'][m],s[m],t[m],d['z'][m],d['cls'][m]
g=c==2; T=cKDTree(np.column_stack([s[g],t[g]])); _,ix=T.query(np.column_stack([s,t]),k=8); h=z-np.median(z[g][ix],1)
k=(h>2.6)&(c!=6); S=np.column_stack([s[k],t[k]]); hh=h[k]; K=cKDTree(S)
# connected components at 0.6 m in plan
pr=K.query_pairs(0.6,output_type='ndarray'); from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
n=len(S); _,lab=connected_components(coo_matrix((np.ones(len(pr)),(pr[:,0],pr[:,1])),shape=(n,n)),directed=False)
xs,ys=X[k],Y[k]
for l in np.unique(lab):
    q=lab==l
    if q.sum()<6: continue
    ds,dt=np.ptp(S[q,0]),np.ptp(S[q,1]); top=hh[q].max()
    if ds<1.8 and dt<1.8 and 3<top<9.5:
        lon,lat=ll(xs[q].mean(),ys[q].mean()); print('s %.1f t %.1f top %.2f size %.1f x %.1f n %d lat %.6f lon %.6f z-spread p10-p90 %.2f-%.2f'%(S[q,0].mean(),S[q,1].mean(),top,ds,dt,q.sum(),lat,lon,*np.percentile(hh[q],[10,90])))
