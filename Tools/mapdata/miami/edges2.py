import sys; sys.path.insert(0,'scripts')
from frame import *
def edge(v,side):
    # position where the point density falls to half of the inner density (robust edge)
    b=np.arange(v.min()-0.5,v.max()+0.5,0.05); h,e=np.histogram(v,bins=b); s=np.convolve(h,np.ones(5)/5,'same'); lim=np.median(s[s>0])*0.4; i=np.where(s>lim)[0]
    return e[i[0]] if side<0 else e[i[-1]+1]
for yr in ('2021','2024'):
    d=np.load(f'ept/b1400_{yr}.npz'); a,c=toloc(d['x'],d['y']); z=d['z']-1.89
    print('==',yr,'roof level only (11.4 to 13.6 m above the sidewalk)')
    for n,a0,a1 in (('1418',-40,-24.2),('1420',-24.4,-8.6),('1424',-8.7,6.6),('1430',6.6,22.6)):
        out=[]
        for c0 in (-13.5,-16,-19,-22,-26,-30,-34,-38,-42):
            k=(a>a0)&(a<a1)&(c>c0-1.2)&(c<c0+1.2)&(z>11.3)&(z<13.6)
            if k.sum()<60: out.append((c0,'-')); continue
            q=np.percentile(a[k],[0.5,99.5]); out.append((c0,round(q[0],2),round(q[1],2)))
        print(n,out)
    # ground seen in the passages
    for n,a0,a1 in (('1418-1420',-27,-20),('1420-1424',-11,-4),('1424-1430',3.5,11)):
        k=(a>a0)&(a<a1)&(c>-40)&(c<-14)&(z<2.0); q=np.percentile(a[k],[2,50,98]).round(2) if k.sum()>20 else None; print('passage ground',n,q,int(k.sum()))
