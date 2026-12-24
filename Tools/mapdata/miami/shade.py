import sys; sys.path.insert(0,'scripts')
from geo import *
import io,contextlib,math,datetime as dt
with contextlib.redirect_stdout(io.StringIO()): import frontage as F
from sun import sun
CL=F.CL; conv=0.378
a=np.load('ept/a2021_d9.npz'); w=np.load('ept/west_d8.npz'); X=np.concatenate([a['x'],w['x']]);Y=np.concatenate([a['y'],w['y']]);Z=np.concatenate([a['z'],w['z']]);C=np.concatenate([a['cls'],w['cls']])
x0,y0,x1,y1=585600,2850886,587488,2853200; px=2.0; W=int((x1-x0)/px);H=int((y1-y0)/px)
ok=(X>x0)&(X<x1)&(Y>y0)&(Y<y1)&(Z<150)&(Z>-3)
def dsm(mask):
    D=np.full(W*H,1.5); k=(((Y-y0)/px).astype(int)*W+((X-x0)/px).astype(int))[mask]; o=np.argsort(Z[mask]); D[k[o]]=Z[mask][o]; return D.reshape(H,W)
allD=dsm(ok); bld=dsm(ok&((C==6)|(C==2)))
def horizon(x,y,z,az,D,skip=0,maxd=1700):
    g=math.radians(az-conv); best=-90; bd=0
    for r in np.arange(max(px,skip),maxd,px):
        i=int((x+r*math.sin(g)-x0)/px); j=int((y+r*math.cos(g)-y0)/px)
        if not(0<=i<W and 0<=j<H): break
        e=math.degrees(math.atan2(D[j,i]-z,r))
        if e>best: best=e;bd=r
    return best,bd
def pt(s,t):
    q=CL.interpolate(s); q2=CL.interpolate(s+1); q1=CL.interpolate(s-1); dx,dy=q2.x-q1.x,q2.y-q1.y; n=math.hypot(dx,dy); return q.x+t*dy/n,q.y-t*dx/n
lat,lon=25.7861,-80.1299
def last_sun(x,y,z,day,off,D):
    t=dt.datetime(day.year,day.month,day.day,12+off); lost=None; res=[]
    end=t+dt.timedelta(hours=9)
    while t<end:
        az,el,ap=sun(t,lat,lon)
        if ap<-0.3: break
        h,_=horizon(x,y,z,az,D); 
        if ap>h: lost=(t,az,ap)
        t+=dt.timedelta(minutes=2)
    return lost
for day,off,nm in ((dt.date(2026,12,23),5,'23 Dec (EST)'),(dt.date(2026,6,21),4,'21 Jun (EDT)')):
    print(nm)
    for lab,t,z in (('road centre, ground',0,1.9),('east sidewalk, eye 1.7 m',7.3,3.6),('lawn 15 m, ground',15,2.4),('lawn 30 m, ground',30,2.2),('promenade 57 m, eye',57,3.6),('wall 61 m, top',61,2.7),('palm crown 8 m up at 12 m',12,10.2),('palm crown 8 m up at 30 m',30,10.2),('palm crown 12 m up at 30 m',30,14.2),('palm crown 8 m up at 50 m',50,10.2)):
        out=[]
        for s in (1432,1447,1462):
            x,y=pt(s,t); r=last_sun(x,y,z,day,off,bld); out.append('none' if r is None else (r[0]-dt.timedelta(hours=off)).strftime('%H:%M')+' el%.0f'%r[2])
        print(f'  {lab:28s} last direct sun over buildings:',' | '.join(out))
