import laspy,numpy as np,pyproj,sys,collections,time
from laspy.copc import CopcReader,Bounds
B='https://noaa-nos-coastal-lidar-pds.s3.us-east-1.amazonaws.com/laz/geoid18/9306/'
D='<map data>/nyc/'
half=float(sys.argv[1]); lon,lat=-74.000775,40.708782; FT=0.3048006096
U=pyproj.Transformer.from_crs(4326,6347,always_xy=True); S=pyproj.Transformer.from_crs(6347,6539,always_xy=True); S0=pyproj.Transformer.from_crs(4326,2263,always_xy=True)
ux,uy=U.transform(lon,lat); cx,cy=S0.transform(lon,lat); m=half*1.03
X=[];Y=[];Z=[];C=[];I=[];R=[];N=[]
for t in ('20170504_982195.copc.laz','20170504_982197.copc.laz'):
    t0=time.time()
    with CopcReader.open(B+t) as r:
        p=r.query(Bounds(mins=np.array([ux-m,uy-m]),maxs=np.array([ux+m,uy+m])))
    print(t,len(p),'points in %.1f s'%(time.time()-t0))
    if not len(p): continue
    x,y=S.transform(np.asarray(p.x),np.asarray(p.y)); X.append((x-cx)*FT);Y.append((y-cy)*FT);Z.append(np.asarray(p.z));C.append(np.asarray(p.classification));I.append(np.asarray(p.intensity));R.append(np.asarray(p.return_number));N.append(np.asarray(p.number_of_returns))
X,Y,Z,C,I,R,N=[np.concatenate(a) for a in (X,Y,Z,C,I,R,N)]
k=(abs(X)<half)&(abs(Y)<half); X,Y,Z,C,I,R,N=[a[k] for a in (X,Y,Z,C,I,R,N)]
print('kept',len(X),'density %.1f per m2'%(len(X)/(2*half)**2),'z',Z.min(),Z.max(),'classes',dict(sorted(collections.Counter(C.tolist()).items())))
h=laspy.LasHeader(point_format=6,version='1.4'); h.offsets=[0,0,0]; h.scales=[.001]*3
o=laspy.LasData(h); o.x,o.y,o.z=X,Y,Z; o.classification=C; o.intensity=I; o.return_number=R; o.number_of_returns=N
o.write(D+f'raw/lidar2017_dover_water_{int(2*half)}m_local.laz')
