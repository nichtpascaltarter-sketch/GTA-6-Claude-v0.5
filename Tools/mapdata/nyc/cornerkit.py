# Everything known within 130 m of the corner, in local metres (x east, y north, z NAVD88). Source ids are kept on every item.
import json,math,pyproj,numpy as np
from shapely.geometry import shape,box,mapping
from shapely.ops import transform,unary_union
D='<map data>/nyc/'; FT=0.3048006096
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); LON,LAT=-74.000775,40.708782; CX,CY=T.transform(LON,LAT); H=130
loc=lambda g: transform(lambda x,y,z=None:((T.transform(x,y)[0]-CX)*FT,(T.transform(x,y)[1]-CY)*FT),g)
bb=box(-H,-H,H,H); L=lambda n: [f for f in json.load(open(D+'raw/'+n+'.geojson'))['features'] if f['geometry']]
def geo(g):
    g=g.intersection(bb)
    if g.is_empty: return None
    r=lambda c: [r(k) for k in c] if isinstance(c[0],(list,tuple)) else [round(c[0],3),round(c[1],3)]
    m=mapping(g); return None if 'coordinates' not in m else dict(type=m['type'],coordinates=r(m['coordinates']))
LP={str(int(float(f['properties']['bin'] or 0))):f['properties'] for f in L('lpc_building_database')}
PL={str(p['bbl']).split('.')[0]:p for p in json.load(open(D+'raw/pluto_lots.json'))}
out=dict(about='Dover Street x Water Street, Manhattan. NYC Open Data, downloaded 2026-12-24, clipped and converted to local metres.',crs='x east, y north, metres from the origin; heights NAVD88 metres',origin=dict(lon=LON,lat=LAT,epsg2263_ft=[round(CX,3),round(CY,3)]),layers={})
o=out['layers']['buildings']=[]
for f in L('building_footprints'):
    p=f['properties']; g=geo(loc(shape(f['geometry'])))
    if not g: continue
    l=LP.get(p['bin'],{}); u=PL.get(str(p.get('mappluto_bbl')).split('.')[0]) or PL.get(str(p.get('base_bbl')).split('.')[0]) or {}
    o.append(dict(bin=p['bin'],height_m=round(float(p.get('height_roof') or 0)*FT,2),ground_m=round(float(p.get('ground_elevation') or 0)*FT,2),footprint_year=p.get('construction_year'),lpc_address=l.get('des_addres'),lpc_date=l.get('date_combo'),lpc_architect=l.get('arch_build'),lpc_style=l.get('style_prim'),lpc_materials=[m for m in (l.get('mat_prim'),l.get('mat_sec'),l.get('mat_third')) if m and m!='0'],lpc_notes=l.get('notes'),pluto_floors=u.get('numfloors'),pluto_class=u.get('bldgclass'),geometry=g))
ST=unary_union([loc(shape(f['geometry'])).buffer(0) for f in L('plan_transport_structure')])
for n,keep in (('plan_roadbed',('sub_code','feat_code')),('plan_sidewalk',('sub_code',)),('plan_pavement_edge',('sub_code',)),('plan_median',('sub_code',)),('plan_parking_lot',('sub_code',)),('plan_open_space_parks',('park_name','landuse')),('plan_transport_structure',('name','sub_code')),('plan_misc_structure',('descriptio',)),('centerline_cscl',('physicalid','full_street_name','streetwidth','trafdir','number_travel_lanes','number_park_lanes','rw_type')),('hydrants',('unitid',)),('catch_basins',('unitid',)),('tree_points_forestry',('genusspecies','dbh','tpcondition'))):
    a=out['layers'][n]=[]
    for f in L(n):
        p=f['properties']
        if n=='tree_points_forestry' and (p.get('tpstructure')!='Full' or p.get('tpcondition')=='Dead'): continue   # removed trees and stumps
        s=loc(shape(f['geometry'])); g=geo(s)
        if not g: continue
        e={k:p.get(k) for k in keep}
        if n in('plan_roadbed','plan_pavement_edge'):
            q=s.buffer(0) if n=='plan_roadbed' else s; w=q.area if n=='plan_roadbed' else q.length; i=q.intersection(ST); e['share_on_structure']=round((i.area if n=='plan_roadbed' else i.length)/w,2) if w else None
        a.append({**e,'geometry':g})
a=out['layers']['elevation_points']=[]
for f in L('plan_elevation_points'):
    g=loc(shape(f['geometry'])); 
    if bb.contains(g): a.append(dict(x=round(g.x,2),y=round(g.y,2),z=round(float(f['properties'].get('elevation') or 0)*FT,2),sub_code=f['properties'].get('sub_code')))
import rasterio
ds=rasterio.open(D+'raw/dem/nyc2017_bare_earth_1ft_epsg2263.tif'); A=ds.read(1)
def ground(e,n):
    r,c=ds.index(CX+e/FT,CY+n/FT); v=float(A[r,c]); return v*FT if v>-1000 else None
# kerbs with height; elevated = more than 1 m above the lidar ground (ramps, bridge)
a=out['layers']['kerbs']=[]
for f in json.load(open(D+'raw/oti_curbs_2022_3d_epsg2263.geojson'))['features']:
    for l in f['geometry']['coordinates']:
        q=[((x-CX)*FT,(y-CY)*FT,z*FT if z else None) for x,y,z in l]
        if not any(abs(e)<H and abs(n)<H for e,n,_ in q): continue
        d=sorted(z-ground(e,n) for e,n,z in q if z is not None and abs(e)<H+20 and abs(n)<H+20 and ground(e,n) is not None)
        a.append(dict(elevated=bool(d and d[len(d)//2]>1),points=[[round(e,3),round(n,3),None if z is None else round(z,2)] for e,n,z in q]))
a=out['layers']['signs']=[]; seen=set()
for s in json.load(open(D+'raw/street_signs_current.json')):
    e,n=(float(s['sign_x_coord'])-CX)*FT,(float(s['sign_y_coord'])-CY)*FT; k=(round(e),round(n),s['sign_code'])
    if abs(e)<H and abs(n)<H and k not in seen:
        seen.add(k); a.append(dict(x=round(e,2),y=round(n,2),code=s['sign_code'],text=s.get('sign_description'),size_in=s.get('sign_size'),support=s.get('support'),arrow=s.get('arrow_direction'),street=s.get('on_street'),side=s.get('side_of_street'),corner=s.get('sign_location'),since=(s.get('order_completed_on_date') or '')[:10]))
out['notes']=['kerbs: heights are photogrammetric and up to 0.4 m off; use the ground grid for heights','signs: signs at a crossing carry the position of the crossing, not of the post','pluto_floors counts the whole lot; the corner house BIN 1082487 has 3 storeys','trees: only standing, living trees']
json.dump(out,open(D+'raw/corner_dover_water_local_m.json','w'),separators=(',',':')); print({k:len(v) for k,v in out['layers'].items()})
# bare-earth height grid at 1 m for the same square
N=2*H+1; grid=[]
for j in range(N):
    row=[]
    for i in range(N):
        r,c=ds.index(CX+(i-H)/FT,CY+(j-H)/FT); v=float(A[r,c]); row.append(round(v*FT,3) if v>-1000 else None)
    grid.append(row)
json.dump(dict(origin=out['origin'],note='row j is y = j-130 m, column i is x = i-130 m; bare earth 2017, NAVD88 metres',step_m=1,z=grid),open(D+'raw/corner_dover_water_ground_1m.json','w'),separators=(',',':')); print('grid',N,'x',N,'none',sum(v is None for r in grid for v in r))
