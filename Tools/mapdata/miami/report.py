import json,os,re,csv
R=json.load(open('manifest.json')); raw='../raw/'
use={
'mdc_building_footprint_2d':'Outlines; the height field is empty here','mdc_building_footprint_2d_2018':'Outlines of 2018; the height field is empty here','mdc_building_footprint_ubid_folio':'Outlines with height in feet, address, parcel',
'mdc_edge_of_pavement':'Edge of the asphalt','mdc_edge_of_pavement_2019':'Older version','mdc_paved_path':'Two paths','mdc_parcels':'Parcel outlines','mdc_parcels_appraiser':'Parcels with use and size, without owners',
'mdc_addresses':'Address points','mdc_tree_canopy_polygons':'Tree crowns, cut and simplified','mdc_bus_stops':'Stops','mdc_bus_stops_hastus_2026':'Stops, newest','mdc_bus_shelters':'Shelters','mdc_bus_routes':'Routes, cut',
'mdc_beach_polygon':'Beach area, cut','mdc_beach_areas':'Beach area, newer, cut','mdc_beach_sections':'Beach section','mdc_shoreline':'Shoreline','mdc_water_2019':'Sea, cut','mdc_contours':'Contour lines','mdc_street_network':'Street centre lines with names and lanes',
'mdc_bike_lanes':'Old bicycle lanes','mdc_municipal_park_boundary':'Outline of the park','mdc_traffic_signals':'Traffic lights','mdc_stormwater_points':'Drains; none in the block','mdc_stormwater_lines':'Drain pipes; none in the block',
'mdc_municipality_poly':'City limits, cut','mdc_municipality_coastal_poly':'City limits with water, cut','mdc_municipal_zoning':'Zoning, cut','mdc_water_fountains':'Fountain',
'cmb_historic_properties':'Year, architect, style, storeys','cmb_historic_districts':'Historic districts','cmb_parking_spaces_ocean_drive_east_5to11':'Parking spaces of 2016','cmb_parking_poles':'Parking poles of 2016',
'cmb_lidar2007_ground_10ft_lummus':'Ground points of 2007 every 10 ft','cmb_lidar2007_ground_10ft_southpoint':'Same, further south','cmb_coastal_construction_control_line':'Building limit at the beach','cmb_parcel_road_elevations':'Road and parcel heights',
'cmb_garages_and_lots':'Garages','cmb_commercial_loading_zones':'Loading zones','cmb_freight_loading_zones':'Freight zones','cmb_freight_loading_zone_spaces':'Freight spaces','cmb_motorcycle_parking':'Motorcycle parking'}
def tab(pre):
    o=['| File | Layer | Records | KB | Type | Stored in | Last edit | Content |','|---|---|---|---|---|---|---|---|']
    for f,u,i,t,c,n,b,sr,e,mx in R:
        if not f.startswith(pre): continue
        k=f[:-8]; m=re.search(r'services/(.+)/FeatureServer/(\d+)',u); nm=m[1]+('' if m[2]=='0' else '/FeatureServer/'+m[2])
        if k not in use: print('no text for',k)
        o.append(f"| `{k}` | [{nm}](https://www.arcgis.com/home/item.html?id={i}) | {n:,} | {b/1000:,.0f} | {(t or '').replace('esriGeometry','')} | {sr or 3857} | {e or '-'} | {use.get(k,'')} |")
    return '\n'.join(o)
S=list(csv.DictReader(open('../SOURCES.csv'))); done={r[0] for r in R}
oth=['| File | Records or size | KB | Content |','|---|---|---|---|']
txt={'mdc_vertical_control_points.geojson':'Survey marks of the county','fdep_public_beach_access_sites.geojson':'Beach access points of the State of Florida','osm_api06_map.osm':'Original answer of OpenStreetMap; contains user names, do not commit','osm_barriers.geojson':'Walls, fences, bollards','osm_building_parts.geojson':'Building parts','osm_buildings.geojson':'Buildings, with the lifeguard towers','osm_highways.geojson':'Streets, sidewalks, paths, crossings','osm_landcover_leisure.geojson':'Park, beach, dune plants','osm_other.geojson':'Other objects','osm_pois.geojson':'Hotels, restaurants, toilets, showers, bicycle stands','osm_trees.geojson':'Single trees','usgs_naip_20230111_030m_south.jpg':'Aerial photo, south half, with .jgw','usgs_naip_20230111_030m_north.jpg':'Aerial photo, north half, with .jgw','usgs_3dep_dem_1m_utm17n.tif':'Ground heights in metres NAVD88'}
for r in S:
    if r['file'] in done: continue
    if r['file'] not in txt: print('no text',r['file'])
    n=r['records']; n=f"{int(n):,}" if n.isdigit() else n.replace('8048','8,048').replace('1181','1,181')
    oth.append(f"| `{r['file']}` | {n} | {int(r['bytes'])/1000:,.0f} | {txt.get(r['file'],'')} |")
A=open('scripts/report_a.md').read(); B=open('scripts/report_b.md').read()
fs=os.listdir(raw); tot=sum(os.path.getsize(raw+f) for f in fs)
A=A.replace('@@COUNTY@@',tab('mdc_')).replace('@@CITY@@',tab('cmb_')).replace('@@OTHER@@','\n'.join(oth)).replace('@@NRAW@@',str(len(fs))).replace('@@MBRAW@@',f'{tot/1e6:.1f}')
T=A.rstrip()+'\n\n'+B
assert '@@' not in T
out='<scratch>/research/miami-data.md'; open(out,'w').write(T); print(len(T),len(T.split()),'files',len(fs),tot)
