import json,math,sys,pyproj
from shapely.geometry import shape,LineString,Point
from shapely.ops import transform
from shapely.strtree import STRtree
D='<map data>/nyc/'
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); FT=0.3048006096
P=lambda g: transform(lambda x,y,z=None:T.transform(x,y),g)
seen={}
for fn in ('building_footprints','building_footprints_tall_3km'):
    for f in json.load(open(D+f'raw/{fn}.geojson'))['features']:
        p=f['properties']; k=p.get('doitt_id') or p['bin']; h=float(p['height_roof'] or 0); g=float(p['ground_elevation'] or 0)
        if k not in seen and h>0: seen[k]=(P(shape(f['geometry'])),(g+h)*FT,p['bin'])
B=list(seen.values()); G=[b[0] for b in B]; t=STRtree(G)
want={'1088469':'One WTC','1088797':'3 WTC','1087485':'8 Spruce','1087167':'Woolworth','1001007':'70 Pine','1001021':'28 Liberty','1089771':'One Manhattan Sq','1001389':'375 Pearl','1001394':'Municipal Bldg','1001162':'199 Water','1001163':'127 John','3000370':'9 DeKalb','1090832':'125 Greenwich/900ft'}
def run(lon,lat,dx,dy,ground):
    x,y=T.transform(lon,lat); x+=dx/FT; y+=dy/FT; eye=ground+1.7; o=[]
    if any(g.contains(Point(x,y)) for g in G): return None
    for b in B:
        if b[2] not in want: continue
        best=0;top=0
        c=b[0]; rng=[math.degrees(math.atan2(q[0]-x,q[1]-y))%360 for q in (c.geoms[0] if hasattr(c,'geoms') else c).exterior.coords]
        lo,hi=min(rng),max(rng)
        if hi-lo>180: continue
        for k in range(13):
            a=math.radians(lo+(hi-lo)*(k+.5)/13); r=LineString([(x,y),(x+math.sin(a)*3300/FT,y+math.cos(a)*3300/FT)]); q=r.intersection(c)
            if q.is_empty: continue
            d=Point(x,y).distance(q)*FT; e=math.degrees(math.atan2(b[1]-eye,d)); m=0
            for j in t.query(r):
                if G[j] is c: continue
                z=r.intersection(G[j])
                if z.is_empty: continue
                dd=Point(x,y).distance(z)*FT
                if dd<d: m=max(m,math.degrees(math.atan2(B[j][1]-eye,max(dd,.1))))
            best=max(best,e-m); top=max(top,e)
        if best>0: o.append(f"{want[b[2]]} az {lo:.0f}-{hi:.0f} top {top:.0f} shows {best:.1f} deg")
    return o
for name,lon,lat,gr in (('Dover/Water',-74.000775,40.708782,3.0),('Peck/Water',-74.001894,40.708288,2.0),('Beekman/Front',-74.002705,40.707245,1.4)):
    print('==',name)
    for dx,dy in ((0,0),(-25,-14),(-12,12),(8,-16),(-50,-32),(-25,30)):
        r=run(lon,lat,dx,dy,gr); print((dx,dy),'inside building' if r is None else ' | '.join(r))
