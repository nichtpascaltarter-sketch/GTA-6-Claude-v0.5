import json,csv,re,os
R=json.load(open('manifest.json')); src=open('scripts/fetch_all.py').read(); g={}; exec("\n".join(l for l in src.splitlines() if re.match(r"(UB|PA)='",l)),g)
of={}
for m in re.finditer(r"\('([a-z0-9_]+)',(?:MD|MB)\+'[^']+',(None|UB|PA|'[^']*')\)",src): v=m[2]; of[m[1]]='*' if v=='None' else (g[v] if v in g else v.strip("'"))
bb='-80.1335,25.7735,-80.1275,25.7885'; Q='/query?where=1%3D1&geometry='+bb+'&geometryType=esriGeometryEnvelope&inSR=4326&spatialRel=esriSpatialRelIntersects&outFields={}&outSR=4326&f=geojson'
FL=' Florida public records are not under copyright unless the legislature allows it (Microdecisions v. Skinner, 889 So.2d 871)'
CL='county text: provided "as is", not survey accurate; no explicit grant or ban of commercial use.'+FL; KL='no licence stated on the item (licenseInfo empty).'+FL
rows=[]
for f,u,i,t,c,n,b,sr,e,mx in R:
    cty=f.startswith('mdc_'); rows.append([f,n,b,t,'EPSG:4326 (source EPSG:%s)'%(sr or '3857'),e,u+Q.format(of[f[:-8]]),'https://www.arcgis.com/home/item.html?id='+i if i else '',CL if cty else KL,'Miami-Dade County GIS (open data hub)' if cty else 'City of Miami Beach GIS'])
sz=lambda f: os.path.getsize('../raw/'+f)
cnt=lambda f: len(json.load(open('../raw/'+f))['features'])
osm='https://api.openstreetmap.org/api/0.6/map?bbox='+bb
rows.append(['mdc_vertical_control_points.geojson',cnt('mdc_vertical_control_points.geojson'),sz('mdc_vertical_control_points.geojson'),'Point','EPSG:4326','', 'https://gisweb.miamidade.gov/arcgis/rest/services/PW/PWvertical/MapServer/0'+Q.format('*'),'',CL,'Miami-Dade County GIS (open data hub)'])
rows.append(['fdep_public_beach_access_sites.geojson',cnt('fdep_public_beach_access_sites.geojson'),sz('fdep_public_beach_access_sites.geojson'),'Point','EPSG:4326 (source EPSG:6439)','2026-01-15 (item)','https://ca.dep.state.fl.us/arcgis/rest/services/OpenData/AQUATIC_PRESERVES/MapServer/1'+Q.format('*'),'https://www.arcgis.com/home/item.html?id=36cd5e7726d64fafad800abdfb384857','item text: relative location reference only; acknowledge the originator when using the data','FDEP, Florida Coastal Management Program'])
rows.append(['osm_api06_map.osm','8048 nodes / 1181 ways / 37 relations',sz('osm_api06_map.osm'),'OSM XML','EPSG:4326','2026-12-24',osm,'https://www.openstreetmap.org/copyright','ODbL 1.0; contains contributor user names: do not ship or commit this file','(c) OpenStreetMap contributors, ODbL, openstreetmap.org/copyright'])
for f in sorted(os.listdir('../raw')):
    if f.startswith('osm_') and f.endswith('.geojson'): rows.append([f,cnt(f),sz(f),'mixed','EPSG:4326','2026-12-24','made from osm_api06_map.osm with work/scripts/osm2geojson.py (user names removed)','https://www.openstreetmap.org/copyright','ODbL 1.0','(c) OpenStreetMap contributors, ODbL, openstreetmap.org/copyright'])
for h,y0,y1 in (('south',2850886,2851720),('north',2851720,2852554)): rows.append([f'usgs_naip_20230111_030m_{h}.jpg','2040x2780 px',sz(f'usgs_naip_20230111_030m_{h}.jpg'),'image 0.30 m (+.jgw)','EPSG:26917','2023-01-11',f'https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer/exportImage?bbox=586875,{y0},587487,{y1}&bboxSR=26917&imageSR=26917&size=2040,2780&format=jpg&compressionQuality=92&bandIds=0,1,2&interpolation=RSP_BilinearInterpolation&f=image','https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer','public domain according to the service text','USGS, USDA, The National Map: Orthoimagery'])
rows.append(['usgs_3dep_dem_1m_utm17n.tif','604x1664 px',sz('usgs_3dep_dem_1m_utm17n.tif'),'GeoTIFF F32, metres NAVD88','EPSG:26917','2026-12-22','https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer/exportImage?bbox='+bb+'&bboxSR=4326&imageSR=26917&size=604,1664&format=tiff&pixelType=F32&interpolation=RSP_BilinearInterpolation&f=image','https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer','U.S. federal data; acknowledgement of the originating agency appreciated','USGS National Map 3D Elevation Program (3DEP)'])
with open('../SOURCES.csv','w',newline='') as f:
    w=csv.writer(f); w.writerow(['file','records','bytes','type','coordinate_system','last_edit_or_date','request','item_or_licence_page','licence_or_terms','credit']); w.writerows(rows)
print(len(rows),os.path.getsize('../SOURCES.csv')); miss=set(os.listdir('../raw'))-{r[0] for r in rows}; print('not listed:',miss)
