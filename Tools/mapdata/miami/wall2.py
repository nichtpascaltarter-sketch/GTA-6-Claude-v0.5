import sys; sys.path.insert(0,'scripts')
from frame import *
d=np.load('ept/b1400_2021.npz'); a,c=toloc(d['x'],d['y']); z=d['z']
print('along | wall segments (across centre, top above ground west)')
for v in np.arange(-44,44,1.0):
    k=(a>=v-0.5)&(a<v+0.5)&(c>52)&(c<74)&(z<3.6); cc,zz=c[k],z[k]; R=[]; q=52.5
    while q<73.5:
        m=(cc>q-0.12)&(cc<q+0.12)
        if m.sum()>=3:
            l=(cc>q-1.1)&(cc<q-0.5); r=(cc>q+0.5)&(cc<q+1.1)
            if l.sum()>2 and r.sum()>2:
                h=np.median(zz[m])-max(np.median(zz[l]),np.median(zz[r]))
                if h>0.45: 
                    n=(abs(cc-q)<0.6)&(zz>np.median(zz[l])+0.4); R.append((round(float(np.median(cc[n])),1),round(float(np.percentile(zz[n],90)-np.median(zz[l])),2))); q+=0.9; continue
        q+=0.1
    print(int(v),R,end=' ; ' if int(v)%4 else '\n')
