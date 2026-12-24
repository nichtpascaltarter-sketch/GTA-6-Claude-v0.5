import sys; sys.path.insert(0,'scripts')
from frame import *
import csv
W={}
for y in ('2021','2024'):
    d=np.load(f'ept/b1400_{y}.npz'); a,c=toloc(d['x'],d['y']); m=(a>-30)&(a<30)&(c>-11.5)&(c<16)&(d['z']<2.7)&(d['z']>1.6); W[y]=(c[m],d['z'][m],d['inten'][m].astype(float))
w=0.1; E=np.arange(-11.5,16.0001,w); R=[]
def med(y,k,j,mn=4):
    c,z,I=W[y]; q=(c>=E[k])&(c<E[k]+w); v=(z,I)[j][q]; return round(float(np.median(v)),3 if j==0 else 0) if q.sum()>=mn else ''
for k in range(len(E)-1): R.append([round(E[k]+w/2,2),med('2021',k,0),med('2024',k,0),med('2024',k,1)])
with open('../derived/block1400_street_profile.csv','w',newline='') as f:
    q=csv.writer(f); q.writerow(['across_m','z_navd88_2021_m','z_navd88_2024_m','intensity_2024']); q.writerows(R)
for r in R: 
    if -7.2<r[0]<10.2: print(*r,sep='\t')
