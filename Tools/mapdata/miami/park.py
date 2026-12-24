import json, sys
from shapely.geometry import shape, LineString, Point, mapping
from shapely.ops import transform
import pyproj
T=pyproj.Transformer.from_crs(4326,6346,always_xy=True).transform
def load(n): return json.load(open(f'../raw/{n}.geojson'))['features']
print('BARRIERS')
for f in load('osm_barriers'):
    g=transform(T,shape(f['geometry'])); p=f['properties']
    c=g.centroid; lon,lat=shape(f['geometry']).centroid.coords[0]
    print(g.geom_type, round(g.length,1), round(lat,5), round(lon,5), {k:v for k,v in p.items() if k not in('id',)})
print('LEISURE')
for f in load('osm_landcover_leisure'):
    g=transform(T,shape(f['geometry'])); p=f['properties']
    if g.area>3000 or 'park' in str(p).lower():
        lon,lat=shape(f['geometry']).centroid.coords[0]
        print(g.geom_type, round(g.area), round(lat,5), round(lon,5), {k:v for k,v in p.items()})
