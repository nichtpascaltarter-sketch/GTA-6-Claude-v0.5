import json,math,re,pyproj,collections
from shapely.geometry import shape,LineString,Point,box
from shapely.ops import transform
from shapely.strtree import STRtree
D='<map data>/nyc/'; FT=0.3048006096
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); P=lambda g: transform(lambda x,y,z=None:T.transform(x,y),g)
L=lambda n: json.load(open(D+'raw/'+n+'.geojson'))['features']
LP={}
for f in L('lpc_building_database'):
    p=f['properties']; LP[str(int(float(p['bin'] or 0)))]=p
def year(p):
    b=p['bin']; l=LP.get(b); fy=int(float(p.get('construction_year') or 0))
    if fy>1990: return fy
    if l:
        n=str(l.get('notes') or ''); m=re.search(r'Post-Designation, c\. (\d{4})',n)
        if m: return int(m.group(1))
        m=re.findall(r'(1[6-9]\d\d|20\d\d)',str(l.get('date_combo') or ''))
        if m: return int(m[0])
    return fy
B=[(P(shape(f['geometry'])),f['properties'],year(f['properties'])) for f in L('building_footprints') if f['properties'].get('height_roof')]
S=[P(shape(f['geometry'])) for f in L('plan_transport_structure')]
t=STRtree([b[0] for b in B]); ts=STRtree(S)
C={'Dover x Water':(-74.000775,40.708782),'Dover x Front':(-74.000451,40.708302),'Peck Slip x Water':(-74.001894,40.708288),'Peck Slip x Front':(-74.001371,40.707808),'Peck Slip x South':(-74.001046,40.707396),'Beekman x Front':(-74.002705,40.707245),'Beekman x Water':(-74.003102,40.707684),'Fulton x South':(-74.003138,40.706271)}
print('corner | pre-1931 | 1931-1990 | post-1990 | unknown | elevated structure | open >60 m (deg of 360) | buildings touching the 60 m square, of them post-1990')
for n,(lon,lat) in C.items():
    x,y=T.transform(lon,lat); k=collections.Counter(); post=set()
    for i in range(720):
        a=math.radians(i/2); r=LineString([(x,y),(x+math.sin(a)*60/FT,y+math.cos(a)*60/FT)]); best=(1e9,'open')
        for j in t.query(r):
            q=r.intersection(B[j][0])
            if q.is_empty: continue
            d=Point(x,y).distance(q); yy=B[j][2]; c='pre1931' if 0<yy<1931 else '1931-1990' if 0<yy<=1990 else 'post1990' if yy>1990 else 'unknown'
            if d<best[0]: best=(d,c)
            
        for j in ts.query(r):
            q=r.intersection(S[j])
            if q.is_empty: continue
            d=Point(x,y).distance(q)
            if d<best[0]: best=(d,'structure')
        k[best[1]]+=.5
    sq=box(x-30/FT,y-30/FT,x+30/FT,y+30/FT); bb=[b for b in B if b[0].intersects(sq)]; po=[(b[1]['bin'],b[2]) for b in bb if b[2]>1990]
    print(n,'|',' | '.join('%.0f'%k[c] for c in ('pre1931','1931-1990','post1990','unknown','structure','open')),'|',len(bb),po)
