# NOTE: the wall file comes from wallout.py and the frame and layout files from layout.py; the versions written here are older.
# builds the small derived files for the proposed block (local frame: origin on the street crown, along = north, across = east)
import sys; sys.path.insert(0,'scripts')
from geo import *
import io,contextlib,math,os
with contextlib.redirect_stdout(io.StringIO()): import frontage as F
from prof import stv
import laspy
OUT='../derived/'; ox,oy=587265.71,2852286.05; b=math.radians(7.61)
def toloc(X,Y): dx,dy=np.asarray(X)-ox,np.asarray(Y)-oy; return dx*math.sin(b)+dy*math.cos(b), dx*math.cos(b)-dy*math.sin(b)
def world(a,c): return ox+a*math.sin(b)+c*math.cos(b), oy+a*math.cos(b)-c*math.sin(b)
def st2loc(s,t):
    q=F.CL.interpolate(s); q2=F.CL.interpolate(s+1); q1=F.CL.interpolate(s-1); dx,dy=q2.x-q1.x,q2.y-q1.y; n=math.hypot(dx,dy); return toloc(q.x+t*dy/n,q.y-t*dx/n)
def feat(a,c,**p):
    x,y=world(a,c); lon,lat=ll(x,y); return dict(type='Feature',geometry=dict(type='Point',coordinates=[round(float(lon),7),round(float(lat),7)]),properties=dict(along_m=round(float(a),2),across_m=round(float(c),2),**p))
def save(n,f,note): json.dump(dict(type='FeatureCollection',note=note,features=f),open(OUT+n,'w'),separators=(',',':')); print(n,len(f),os.path.getsize(OUT+n))
# palms
P=np.load('ept/palms.npy'); f=[]; nin=nin2=0
lamp=[(1415.2,12.2),(1443.3,12.1),(1471.5,12.1),(1427.2,54.0),(1475.7,58.9)]
for s,t,h,r in P:
    if any(math.hypot(s-a,t-c)<1.0 for a,c in lamp) or h<4.0: continue
    a,c=st2loc(s,t); f.append(feat(a,c,height_m=round(float(h),1))); nin+=(-30<=a<=30 and -22<=c<=38); nin2+=(-30<=a<=30 and -22<=c<=64)
save('block1400_palms_2021lidar.geojson',f,'Crown tops found automatically in the 2021 Miami-Dade LiDAR (NOAA copy, id 10338); height above ground. Leaning trunks stand 0-3 m beside the crown. Mostly coconut palms; a few may be other small trees.')
print('palms in 60x60:',nin,'in 60x86:',nin2); hh=np.array([g['properties']['height_m'] for g in f]); print('heights',np.percentile(hh,[5,25,50,75,95]))
W=[g['properties'] for g in f if g['properties']['across_m']<-4]; print('west sidewalk palms',W)
# lamps
L=[]
for s,t,h in ((1403.2,59.0,4.86),(1415.2,12.2,5.01),(1427.2,54.0,4.89),(1443.3,12.1,5.01),(1471.5,12.1,4.98),(1475.7,58.9,4.92),(1497.6,71.4,4.13),(1502.6,48.0,4.12)):
    a,c=st2loc(s,t); L.append(feat(a,c,top_m=h,head_m=1.25 if h>4.5 else 0.7)); print('lamp',L[-1]['properties'])
save('block1400_lamps_2021lidar.geojson',L,'Isolated round lamp heads found in the 2021 LiDAR; top height above ground.')
# wall
wl=[(1406.5,65.58),(1409.5,64.62),(1412.5,63.9),(1415.5,63.13),(1418.5,62.5),(1427.5,61.27),(1430.5,61.03),(1433.5,60.95),(1436.5,60.95),(1439.5,61.01),(1442.5,61.21),(1445.5,61.49),(1448.5,61.86),(1451.5,62.33),(1454.5,62.96),(1457.5,63.65),(1460.5,64.42),(1463.5,65.2),(1466.5,65.78),(1469.5,66.16),(1472.5,66.3),(1475.5,66.17),(1478.5,65.85),(1481.5,65.25),(1484.5,64.37)]
seg=[[],[]]
for s,t in wl:
    a,c=st2loc(s,t); x,y=world(a,c); lon,lat=ll(x,y); seg[0 if s<1420 else 1].append(((round(float(lon),7),round(float(lat),7)),(round(float(a),2),round(float(c),2))))
save('block1400_beach_wall_2021lidar.geojson',[dict(type='Feature',geometry=dict(type='LineString',coordinates=[p[0] for p in q]),properties=dict(local=[p[1] for p in q],top_above_promenade_m=0.75,thickness_m=0.45)) for q in seg],'Centre line of the low wall between promenade and beach; gap (staggered opening) between the two lines.')
print('wall local', [p[1] for p in seg[0]][-1],[p[1] for p in seg[1]][0],[p[1] for p in seg[1]][::4])
# lidar crops
for src,n in (('ept/b1400_2021.npz','block1400_lidar_2021.laz'),('ept/b1400_2024.npz','block1400_lidar_2024.laz')):
    d=np.load(src); a,c=toloc(d['x'],d['y']); m=(a>-45)&(a<45)&(c>-55)&(c<75)
    h=laspy.LasHeader(point_format=6,version='1.4'); h.offsets=[587200,2852200,0]; h.scales=[0.001,0.001,0.001]; h.add_crs(pyproj.CRS.from_epsg(6346))
    q=laspy.LasData(h); q.x,q.y,q.z=d['x'][m],d['y'][m],d['z'][m]; q.classification=d['cls'][m].astype('uint8'); I=d['inten'][m]; q.intensity=np.clip(I,0,65535).astype('uint16'); q.write(OUT+n); print(n,m.sum(),os.path.getsize(OUT+n))
json.dump(dict(name='1400 block of Ocean Drive, proposed scene',origin=dict(lat=25.786114,lon=-80.129611,utm17n_epsg6346=[ox,oy],note='on the crown of the roadway, middle of the fronts 1420-1430'),axis=dict(along='north, bearing 7.99 deg true / 7.61 deg grid (UTM 17N)',across='east, bearing 97.99 deg true'),height_datum='NAVD88 metres (GEOID18); roadway crown 1.86, sidewalk 1.86-1.95'),open(OUT+'block1400_frame.json','w'),indent=1)
