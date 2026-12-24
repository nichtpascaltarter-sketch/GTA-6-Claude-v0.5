import sys; sys.path.insert(0,'scripts')
from frame import *
for yr in ('2021','2024'):
    d=np.load(f'ept/b1400_{yr}.npz'); a,c=toloc(d['x'],d['y']); z=d['z']-(1.89 if yr=='2021' else 1.94)
    print('==',yr,'box along %.0f..%.0f across %.0f..%.0f'%(a.min(),a.max(),c.min(),c.max()))
    for n,a0,a1,z0,z1 in (('1410',-85,-54,8,22),('1412',-56,-38.6,5.6,12.6),('1418',-38,-25.5,11.4,13.4),('1420',-22.6,-10.4,11.9,13.5),('1424',-7.4,5.0,11.6,13.2),('1430',7.7,20.1,11.6,13.2),('1440',21.6,62,8,14.5)):
        k=(a>a0)&(a<a1)&(z>z0)&(z<z1)&(c>-58)&(c<-8)
        if k.sum()<100: print(n,'few points',k.sum()); continue
        # front edge per 1 m strip along the street
        F=[]; 
        for v in np.arange(np.ceil(a0)+1,a1-1,1.0):
            q=k&(a>=v-0.5)&(a<v+0.5)
            if q.sum()>15: F.append(np.percentile(c[q],99.5))
        BK=np.percentile(c[k],0.3); A=np.percentile(a[k],[0.3,99.7])
        print(n,'along %.2f..%.2f'%tuple(A),'front edge median %.2f (%.2f..%.2f)'%(np.median(F),min(F),max(F)),'back %.2f'%BK,'n',k.sum())
