# OpenStreetMap objects within 130 m of the corner, in local metres. Output is a derivative database under the ODbL.
import json,pyproj,collections
import xml.etree.ElementTree as ET
D='<map data>/nyc/'; FT=0.3048006096; H=130
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); CX,CY=T.transform(-74.000775,40.708782)
def loc(lon,lat):
    x,y=T.transform(lon,lat); return round((x-CX)*FT,2),round((y-CY)*FT,2)
root=ET.parse(D+'raw/osm_map_api06.osm').getroot(); N={}; pts=[]; lines=[]
tags=lambda e:{t.get('k'):t.get('v') for t in e.findall('tag')}
DROP=('source','note','fixme','created_by','check_date','survey:date','name:','addr:','contact:','website','phone','opening_hours','wikidata','wikipedia','operator','brand')
clean=lambda t:{k:v for k,v in t.items() if not k.startswith(DROP) and not ('name' in k and not (k=='name' and t.get('highway') in ('residential','unclassified','tertiary','secondary','primary','pedestrian'))) and k not in ('cuisine','email','facebook','instagram','menu','branch','network','ref:nyct')}   # only ordinary streets keep their name
KEY=('highway','surface','barrier','man_made','amenity','emergency','kerb','natural','traffic_sign','railway','bridge','building:part','building','leisure','landuse','historic','tourism','advertising','power','waterway')
for e in root.findall('node'):
    p=loc(float(e.get('lon')),float(e.get('lat'))); N[e.get('id')]=p; t=tags(e)
    if t and abs(p[0])<=H and abs(p[1])<=H and any(k in t for k in KEY) and not ({'shop','office'}&set(t)): pts.append(dict(osm='node/'+e.get('id'),x=p[0],y=p[1],tags=clean(t)))
for e in root.findall('way'):
    t=tags(e); q=[N[n.get('ref')] for n in e.findall('nd') if n.get('ref') in N]
    if any(k in t for k in KEY) and any(abs(a)<=H and abs(b)<=H for a,b in q): lines.append(dict(osm='way/'+e.get('id'),tags=clean(t),points=q))
out=dict(attribution='© OpenStreetMap contributors',license='Open Database License (ODbL) 1.0, https://www.openstreetmap.org/copyright',about='Extract of 2026-12-24, clipped and converted to local metres; addresses, shops and all names except street names removed. Keep this file separate from city data.',crs='x east, y north, metres from the origin',origin=dict(lon=-74.000775,lat=40.708782),points=pts,ways=lines)
json.dump(out,open(D+'raw/corner_dover_water_osm_local_m.json','w',encoding='utf8'),ensure_ascii=False,separators=(',',':'))
c=collections.Counter()
for p in pts:
    for k in KEY:
        if k in p['tags']: c[k+'='+p['tags'][k]]+=1; break
print(len(pts),c.most_common(14)); print(len(lines),collections.Counter(l['tags'].get('surface') for l in lines if 'highway' in l['tags']).most_common(8))
