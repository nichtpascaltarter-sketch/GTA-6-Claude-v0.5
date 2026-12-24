import json,pyproj
from shapely.geometry import shape,box
from shapely.ops import unary_union
D='<map data>/nyc/'; FT=0.3048006096
d=json.load(open(D+'raw/corner_dover_water_local_m.json'))['layers']
T=pyproj.Transformer.from_crs(2263,4326,always_xy=True); F=pyproj.Transformer.from_crs(4326,2263,always_xy=True); CX,CY=F.transform(-74.000775,40.708782)
S=lambda n: unary_union([shape(f['geometry']).buffer(0) for f in d[n]])
road,walk,el=S('plan_roadbed'),S('plan_sidewalk'),S('plan_transport_structure'); B=[(b,shape(b['geometry']).buffer(0)) for b in d['buildings']]
for ox,oy in ((0,0),(-6,-4),(-12,-8),(-15,-10),(-18,-12)):
    w=box(ox-30,oy-30,ox+30,oy+30); lon,lat=T.transform(CX+ox/FT,CY+oy/FT)
    bs=[(b['bin'],round(g.intersection(w).area),b['lpc_address']) for b,g in B if g.intersects(w)]
    ba=sum(g.intersection(w).area for b,g in B)
    print('centre E%+d N%+d = %.6f, %.6f | buildings %.0f m2 (%d) | roadbed at grade (outside structure) %.0f | sidewalk %.0f | under/on elevated structure %.0f of 3600'%(ox,oy,lat,lon,ba,len(bs),road.difference(el).intersection(w).area,walk.intersection(w).area,el.intersection(w).area)); print('   ',bs)
