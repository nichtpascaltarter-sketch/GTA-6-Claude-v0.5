import re,json,subprocess,os,csv,time,datetime,urllib.parse
src=open('scripts/fetch_all.py').read(); MD='https://services.arcgis.com/8Pc9XBTAsYuxx9Ny/arcgis/rest/services/'; MB='https://services3.arcgis.com/5KQFejGl1FEovEL6/arcgis/rest/services/'
jobs=[(n,(MD if m=='MD' else MB)+p) for n,m,p in re.findall(r"\('([a-z0-9_]+)',(MD|MB)\+'([^']+)'",src)]
def get(u):
    for k in range(4):
        r=subprocess.run(['curl','-sS','-m','40','-A','map-data-check/1.0',u],capture_output=True,text=True)
        try: return json.loads(r.stdout)
        except Exception: time.sleep(1.5)
    return {}
bb=urllib.parse.quote('-80.1335,25.7735,-80.1275,25.7885'); R=[]
for n,u in jobs:
    d=get(u+'?f=json'); c=get(f'{u}/query?where=1%3D1&geometry={bb}&geometryType=esriGeometryEnvelope&inSR=4326&spatialRel=esriSpatialRelIntersects&returnCountOnly=true&f=json').get('count')
    e=(d.get('editingInfo') or {}).get('lastEditDate'); e=str(datetime.datetime.fromtimestamp(e/1000,datetime.timezone.utc))[:10] if e else ''
    sr=((d.get('extent') or {}).get('spatialReference') or {}); sr=sr.get('latestWkid') or sr.get('wkid') or ''
    p=f'../raw/{n}.geojson'; L=json.load(open(p)); R.append([n+'.geojson',u,d.get('serviceItemId',''),d.get('geometryType','').replace('esriGeometry',''),c,len(L['features']),os.path.getsize(p),sr,e,d.get('maxRecordCount')])
    print(*R[-1][0:1],*R[-1][2:],sep=' | ',flush=True)
json.dump(R,open('manifest.json','w'))
