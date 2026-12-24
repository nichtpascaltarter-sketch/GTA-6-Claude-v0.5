# Line-of-sight test from an eye point: which far buildings rise above the nearer ones, per azimuth.
import json,math,sys,pyproj,collections
from shapely.geometry import shape,LineString,Point,box
from shapely.ops import transform
from shapely.strtree import STRtree
D='<map data>/nyc/'
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); FT=0.3048006096
P=lambda g: transform(lambda x,y,z=None:T.transform(x,y),g)
seen={}
for fn in ('building_footprints','building_footprints_tall_3km'):
    for f in json.load(open(D+f'raw/{fn}.geojson'))['features']:
        p=f['properties']; k=p.get('doitt_id') or p['bin']
        h=float(p['height_roof'] or 0); g=float(p['ground_elevation'] or 0)
        if k not in seen and h>0: seen[k]=(P(shape(f['geometry'])),(g+h)*FT,p['bin'],h*FT,p.get('construction_year'))
B=list(seen.values()); G=[b[0] for b in B]; t=STRtree(G)
lon,lat,eye=float(sys.argv[1]),float(sys.argv[2]),float(sys.argv[3])
x,y=T.transform(lon,lat); res=collections.defaultdict(list); prof=[]
for i in range(0,1440):
    a=i*.25; dx,dy=math.sin(math.radians(a)),math.cos(math.radians(a)); r=LineString([(x,y),(x+dx*3300/FT,y+dy*3300/FT)])
    hits=[]
    for j in t.query(r):
        q=r.intersection(G[j])
        if q.is_empty: continue
        d=Point(x,y).distance(q)*FT
        hits.append((d,B[j]))
    hits.sort(key=lambda h:h[0]); m=-9; first=None
    for d,b in hits:
        e=math.degrees(math.atan2(b[1]-eye,max(d,.1)))
        if e>m+.02:
            res[b[2]].append((a,m if m>-9 else 0,e,d,b)); m=e
            if first is None: first=(d,b[2])
    prof.append((a,m,first,hits[0][0] if hits else None))
out=[]
for k,v in res.items():
    b=v[0][4]; d=min(z[3] for z in v); vis=sum(z[2]-max(z[1],0) for z in v)*.25
    out.append((d,k,b[3],b[4],min(z[0] for z in v),max(z[0] for z in v),len(v)*.25,max(z[2] for z in v),vis))
print('BIN dist_m height_m year az_min az_max width_deg top_elev_deg visible_sq_deg')
for o in sorted(out,key=lambda o:-o[8]):
    if o[0]>float(sys.argv[4]) and o[8]>.4: print(o[1],'%.0f'%o[0],'%.0f'%o[2],o[3],o[4],o[5],o[6],'%.1f'%o[7],'%.1f'%o[8])
print('open azimuths (nearest building further than 150 m or none):')
run=None
for a,m,f,n in prof+[(360,0,None,0)]:
    op= n is None or n>150
    if op and run is None: run=a
    if not op and run is not None: print('  %.1f..%.1f deg'%(run,a)); run=None
