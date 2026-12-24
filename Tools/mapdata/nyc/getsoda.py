#!/usr/bin/env python3
# Bounding-box downloads from Socrata (NYC Open Data / data.ny.gov) as GeoJSON.
import json,subprocess,sys,os,urllib.parse
RAW='<map data>/nyc/raw/'
S,N,W,E=40.7035,40.7130,-74.0085,-73.9960
POLY=f"POLYGON(({W} {S},{E} {S},{E} {N},{W} {N},{W} {S}))"
def curl(url,params,out):
    cmd=['curl','-sS','-m','180','-G',url,'-o',out,'-w','%{http_code}']
    for k,v in params.items(): cmd+=['--data-urlencode',f'{k}={v}']
    return subprocess.run(cmd,capture_output=True,text=True)
log=[]
def get(name,dom,ds,geom=None,where=None,mode='intersects',lat=None,lon=None,fmt='geojson',order=':id'):
    if geom and mode=='intersects': w=f"intersects({geom},'{POLY}')"
    elif geom and mode=='within': w=f"within_box({geom},{N},{W},{S},{E})"
    elif lat: w=f"{lat} between {S} and {N} and {lon} between {W} and {E}"
    else: w=None
    if where: w=f"({w}) and ({where})" if w else where
    out=f"{RAW}{name}.{fmt}"
    p={'$where':w,'$limit':'50000'}
    if order: p['$order']=order
    r=curl(f'https://{dom}/resource/{ds}.{fmt}',p,out)
    try:
        d=json.load(open(out)); n=len(d['features']) if fmt=='geojson' else len(d)
    except Exception as ex:
        n='ERR '+open(out,errors='replace').read()[:300].replace('\n',' ')
    url=f'https://{dom}/resource/{ds}.{fmt}?'+urllib.parse.urlencode({'$where':w,'$limit':'50000'},quote_via=urllib.parse.quote,safe="$(),'")
    log.append(dict(name=name,ds=ds,dom=dom,http=r.stdout.strip(),count=n,bytes=os.path.getsize(out),where=w,url=url))
    print(f"{name:34s} {ds} http={r.stdout.strip()} n={n} bytes={os.path.getsize(out)}",flush=True)
if __name__=='__main__':
    C='data.cityofnewyork.us'
    L=[('building_footprints','5zhs-2jue'),('building_points','u9wf-3gbt'),('building_historic','ipkp-snf6'),
       ('plan_roadbed','i36f-5ih7'),('plan_sidewalk','52n9-sdep'),('plan_curb','5xvt-8cbk'),('plan_pavement_edge','vs44-rznx'),
       ('plan_plaza','ue2e-9jm2'),('plan_parking_lot','7cgt-uhhz'),('plan_hydrography','pjs3-c3z5'),('plan_hydro_structure','6hbv-tek4'),
       ('plan_elevation_points','9uxf-ng6q'),('plan_shoreline','59xk-wagz'),('plan_boardwalk','p9cw-7gsv'),('plan_median','ees7-4ufv'),
       ('plan_open_space_parks','y6ja-fw4f'),('plan_open_space_other','b7j8-z8a7'),('plan_railroad_line','anc7-97cy'),
       ('plan_railroad_structure','dwer-xbgx'),('plan_transport_structure','r9cu-9r7b'),('plan_retaining_wall','s2pi-ccum'),
       ('plan_misc_structure','92m5-3pwp'),('plan_cooling_tower','x748-37q7'),
       ('centerline_cscl','inkn-q76z'),('hydrants','5bgh-vtsn'),('catch_basins','2w2g-fk3i'),('truck_routes','jjja-shxy'),
       ('speed_limits','5mad-ntua'),('historic_districts','skyk-mpzq'),('lpc_building_database','gpmc-yuvp'),
       ('individual_landmark_sites','buis-pvji'),('lpi_signals','xc4v-ntf4'),('accessible_ped_signals','de3m-c5p4'),
       ('bicycle_parking','592z-n7dk'),('citybench','kuxa-tauh'),('pavement_ratings','6yyb-pb25'),('newsstands','w9zq-xm8b'),
       ('address_points','uf93-f8nk'),('common_place','t95h-5fsr'),('bike_routes','mzxg-pwib'),('open_streets','uiay-nctu'),
       ('dot_plazas','k5k6-6jex')]
    for n,d in L: get(n,C,d,'the_geom')
    get('tree_points_forestry',C,'hn5i-inap','location')
    get('tree_planting_spaces',C,'82zj-84is','location')
    get('bus_stop_shelters',C,'t4f2-8md7','location1')
    get('litter_baskets',C,'8znf-7b2c','point')
    get('parking_meters',C,'693u-uax6','location')
    get('fire_alarm_boxes',C,'v57i-gtxb','location_point')
    get('designated_calendared',C,'ncre-qhxs','location')
    get('storefronts',C,'92iy-9c3n','lat_long')
    get('street_trees_2015',C,'uvpi-gqnh',lat='latitude',lon='longitude',fmt='json')
    get('pluto_lots',C,'64uk-42ks',lat='latitude',lon='longitude',fmt='json')
    get('linknyc',C,'s4kf-3yrf',lat='latitude',lon='longitude',fmt='json')
    get('telecom_pole_reservations',C,'tbgj-tdd6',fmt='json',where=f"latitude between '{S}' and '{N}' and longitude between '{E}' and '{-W*-1}'",order=None)
    json.dump(log,open(RAW+'../meta/download_log.json','w'),indent=1)
