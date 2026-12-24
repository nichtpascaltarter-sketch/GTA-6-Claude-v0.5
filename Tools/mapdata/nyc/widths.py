import json,sys,math,pyproj,statistics as st
from shapely.geometry import shape,LineString,Point
from shapely.ops import transform,unary_union
from shapely.strtree import STRtree
R='<map data>/nyc/raw/'
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); FT=0.3048006096
P=lambda g: transform(lambda x,y,z=None:T.transform(x,y),g)
L=lambda n:[(P(shape(f['geometry'])),f['properties']) for f in json.load(open(R+n))['features'] if f['geometry']]
B=L('building_footprints.geojson'); Bg=[g for g,_ in B]
K=[(g,p) for g,p in L('plan_curb.geojson')]; Kg=[g for g,_ in K]
C=L('centerline_cscl.geojson')
bt=STRtree(Bg); kt=STRtree(Kg)
def ray(o,d,tree,geoms,maxd):
    r=LineString([o,(o[0]+d[0]*maxd,o[1]+d[1]*maxd)]); best=None
    for i in tree.query(r):
        x=r.intersection(geoms[i])
        if x.is_empty: continue
        q=Point(o).distance(x)
        if best is None or q<best[0]: best=(q,i)
    return best
ids=set(sys.argv[1:])
for g,p in C:
    if str(p.get('physicalid')).split('.')[0] not in ids: continue
    ln=g.geoms[0] if hasattr(g,'geoms') else g
    kk=[];ww=[];sl=[];sr=[];n=int(ln.length//10)
    az=math.degrees(math.atan2(ln.coords[-1][0]-ln.coords[0][0],ln.coords[-1][1]-ln.coords[0][1]))%360
    for k in range(1,n):
        a=ln.interpolate(k*10); b=ln.interpolate(k*10+1); dx,dy=b.x-a.x,b.y-a.y; m=math.hypot(dx,dy) or 1; dx/=m;dy/=m
        l=(-dy,dx); r=(dy,-dx); o=(a.x,a.y)
        cl=ray(o,l,kt,Kg,60); cr=ray(o,r,kt,Kg,60); bl=ray(o,l,bt,Bg,140); br=ray(o,r,bt,Bg,140)
        if cl and cr: kk.append(cl[0]+cr[0])
        if bl and br: ww.append(bl[0]+br[0])
        if bl and cl: sl.append(bl[0]-cl[0])
        if br and cr: sr.append(br[0]-cr[0])
    f=lambda v:'-' if not v else f"{st.median(v):.1f} ft = {st.median(v)*FT:.2f} m (min {min(v)*FT:.2f}, max {max(v)*FT:.2f}, n{len(v)})"
    print(f"{p['full_street_name']} id {p['physicalid']} len {ln.length*FT:.1f} m azimuth from->to {az:.1f} dir {p['trafdir']} CSCL width {p['streetwidth']} ft\n   kerb-kerb {f(kk)}\n   wall-wall {f(ww)}\n   sidewalk left {f(sl)}\n   sidewalk right {f(sr)}")
