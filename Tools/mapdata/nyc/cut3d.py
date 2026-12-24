# Cut the city's 2014 multipatch buildings to the study box and to the corner; compare with footprints.
import fiona,json,pyproj,statistics,sys,math
from shapely.geometry import shape,box,mapping,Polygon,MultiPolygon
from shapely.ops import transform
D='<map data>/nyc/'
G=D+'raw/3dmodel/DA_WISE_Multipatch/DA12_3D_Buildings_Multipatch.gdb'
T=pyproj.Transformer.from_crs(4326,2263,always_xy=True); FT=0.3048006096
x0,y0=T.transform(-74.0085,40.7035); x1,y1=T.transform(-73.9960,40.7130)
FP={f['properties']['doitt_id']:f for f in json.load(open(D+'raw/building_footprints.geojson'))['features']}
FB={}
for f in FP.values(): FB.setdefault(f['properties']['bin'],[]).append(f['properties'])
sel=[]; tri=0; dif=[]
with fiona.open(G,layer='Buildings_3D_Multipatch') as s:
    print('schema',s.schema['geometry'],dict(s.schema['properties']),'crs',s.crs.to_string()[:60],'count',len(s))
    for f in s.filter(bbox=(x0,y0,x1,y1)):
        g=f['geometry']; P=g['coordinates']; zs=[q[2] for p in P for r in p for q in r]; xs=[q[0] for p in P for r in p for q in r]; ys=[q[1] for p in P for r in p for q in r]
        cx,cy=(min(xs)+max(xs))/2,(min(ys)+max(ys))/2
        if not(x0<=cx<=x1 and y0<=cy<=y1): continue
        b=str(int(float(f['properties'].get('BIN') or 0))); sel.append(dict(bin=b,doitt=str(int(float(f['properties'].get('DOITT_ID') or 0))),faces=len(P),zmin=min(zs),zmax=max(zs),polys=P,c=(cx,cy)))
print('in box',len(sel),'faces',sum(s['faces'] for s in sel),'median faces',statistics.median(s['faces'] for s in sel),'max faces',max((s['faces'],s['bin']) for s in sel))
for s in sel:
    p=FB.get(s['bin'])
    if p and p[0].get('height_roof'): dif.append((s['zmax']-s['zmin']-float(p[0]['height_roof']),s['bin'],s['zmin'],s['zmax'],p[0]['height_roof'],p[0]['ground_elevation']))
d=sorted(x[0] for x in dif); n=len(d); print('matched by BIN',n,'median height diff ft',statistics.median(d),'p10',d[n//10],'p90',d[9*n//10])
near=[]
cx,cy=T.transform(-74.000775,40.708782)
for s in sel:
    if math.hypot(s['c'][0]-cx,s['c'][1]-cy)*FT<75: near.append(s)
for s in sorted(near,key=lambda s:math.hypot(s['c'][0]-cx,s['c'][1]-cy)): print(s['bin'],'faces',s['faces'],'z %.1f..%.1f ft'%(s['zmin'],s['zmax']),'h %.1f ft'%(s['zmax']-s['zmin']),'footprint',[ (p['height_roof'],p['ground_elevation']) for p in FB.get(s['bin'],[])])
# write compact JSON: feet EPSG:2263 -> local metres around the corner
out=dict(source='NYC 3-D Building Model (tnru-abg2) DA12 multipatch, 2014 capture',crs='local metres, x east, y north, z NAVD88 metres',origin_lonlat=[-74.000775,40.708782],origin_epsg2263_ft=[cx,cy],buildings=[])
for s in sel: out['buildings'].append(dict(bin=s['bin'],doitt_id=s['doitt'],faces=[[[[round((q[0]-cx)*FT,3),round((q[1]-cy)*FT,3),round(q[2]*FT,3)] for q in r] for r in p] for p in s['polys']]))
json.dump(out,open(D+'raw/nyc3d_2014_box_local_m.json','w'),separators=(',',':'))
have={s['bin'] for s in sel}; print('footprint BINs without a 2014 model:',len([b for b in FB if b not in have]),[ (b,FB[b][0]['construction_year'],FB[b][0]['height_roof']) for b in FB if b not in have][:25])
