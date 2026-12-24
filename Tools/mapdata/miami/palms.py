import sys; sys.path.insert(0,'scripts')
from prof import stv
from geo import *
import numpy as np
from scipy import ndimage as nd
from scipy.spatial import cKDTree
f,s0,s1,t0,t1=sys.argv[1],*map(float,sys.argv[2:6]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0-6)&(s<s1+6)&(t>t0-6)&(t<t1+6); X,Y,s,t,z,c=d['x'][m],d['y'][m],s[m],t[m],d['z'][m],d['cls'][m]
g=c==2; T=cKDTree(np.column_stack([s[g],t[g]])); gz=z[g]; dist,ix=T.query(np.column_stack([s,t]),k=8); h=z-np.median(gz[ix],1)
px=0.25; W=int((t1-t0+12)/px); H=int((s1-s0+12)/px); jx=((t-t0+6)/px).astype(int).clip(0,W-1); jy=((s-s0+6)/px).astype(int).clip(0,H-1)
ch=np.zeros((H,W)); np.maximum.at(ch,(jy,jx),np.where((c!=6)&(h<25),h,0)); ch=nd.grey_closing(ch,3); sm=nd.gaussian_filter(ch,1.6)
mx=(sm==nd.maximum_filter(sm,size=int(3.0/px)|1))&(sm>2.2); P=np.argwhere(mx)
tr=(h>0.6)&(h<2.4)&(c!=6)&(c!=2); TT=np.column_stack([s[tr],t[tr]])
out=[]
for a,b in P:
    ss=a*px+s0-6+px/2; tt=b*px+t0-6+px/2
    if not(s0<=ss<=s1 and t0<=tt<=t1): continue
    k=np.hypot(s-ss,t-tt)<1.6; top=np.percentile(h[k&(h>1.5)],97) if (k&(h>1.5)).sum()>5 else np.nan
    # crown radius: 85 % of returns above 55 % of the top height
    q=(np.hypot(s-ss,t-tt)<5)&(h>0.5*top); cr=np.percentile(np.hypot(s-ss,t-tt)[q],80)
    out.append((ss,tt,top,cr))
out=np.array(out); print(len(out),'crowns; height m min/median/max',out[:,2].min().round(1),np.median(out[:,2]).round(1),out[:,2].max().round(1),'crown radius median',np.median(out[:,3]).round(1))
np.save('ept/palms.npy',out)
for r in out[np.argsort(out[:,1])]: print('s %.1f t %.1f h %.1f r %.1f'%tuple(r),end=' ; ')
