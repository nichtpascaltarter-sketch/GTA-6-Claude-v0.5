# side walls and fronts of the houses in the 2021 scan: where does the roof level start and stop?
import sys; sys.path.insert(0,'scripts')
from frame import *
for yr in ('2021','2024'):
    d=np.load(f'ept/b1400_{yr}.npz'); a,c=toloc(d['x'],d['y']); z=d['z']-1.89
    print(yr)
    for lab,c0,c1 in (('front zone',-16,-12.2),('middle',-30,-18)):
        k=(c>c0)&(c<c1)&(z>9)&(z<14.5); aa=np.arange(-56,44,0.1); h,_=np.histogram(a[k],bins=np.append(aa,aa[-1]+0.1)); 
        s=np.convolve(h,np.ones(3)/3,'same'); lim=np.median(s[s>0])*0.25; on=s>lim; seg=[]; st=None
        for i,v in enumerate(on):
            if v and st is None: st=aa[i]
            if not v and st is not None:
                if aa[i]-st>3: seg.append((round(st,1),round(aa[i],1)))
                st=None
        print('  ',lab,seg)
    # fronts: densest vertical plane between 4.8 and 11 m height
    for n,a0,a1 in (('1418',-36,-25),('1420',-20.8,-9.6),('1424',-5.5,5.6),('1430',9.8,20.8)):
        k=(a>a0)&(a<a1)&(z>4.9)&(z<11.5)&(c>-14)&(c<-9); h,e=np.histogram(c[k],bins=np.arange(-14,-9,0.1)); j=h.argsort()[::-1][:4]; print('  front',n,[(round(e[i]+0.05,2),int(h[i])) for i in sorted(j)],'median of the wall points %.2f'%np.median(c[k][(c[k]>-12.4)&(c[k]<-10.9)]))
