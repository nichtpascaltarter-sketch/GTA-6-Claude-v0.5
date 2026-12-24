#!/usr/bin/env python3
"""agol.py info URL            -> layer list / fields / srs / licence text
   agol.py get LAYERURL OUT [WHERE] [BBOX lon0,lat0,lon1,lat1]
   agol.py count LAYERURL [WHERE] [BBOX]"""
import sys, json, subprocess, urllib.parse, os, time
BB='-80.1335,25.7735,-80.1275,25.7885'
def curl(url, data=None):
    cmd=['curl','-sS','-L','-m','120','--compressed',url]
    if data is not None:
        cmd=['curl','-sS','-L','-m','180','--compressed','-X','POST']+sum([['--data-urlencode',f'{k}={v}'] for k,v in data.items()],[])+[url]
    for i in range(3):
        r=subprocess.run(cmd,capture_output=True)
        if r.returncode==0 and r.stdout: return r.stdout
        time.sleep(2)
    raise SystemExit('curl failed: '+r.stderr.decode()[:300])
def q(layer, **kw):
    d=dict(where='1=1',geometry=BB,geometryType='esriGeometryEnvelope',inSR='4326',spatialRel='esriSpatialRelIntersects',outFields='*',outSR='4326',f='geojson')
    d.update(kw); return json.loads(curl(layer.rstrip('/')+'/query',d))
def count(layer, where='1=1', bb=BB):
    return q(layer,where=where,geometry=bb,returnCountOnly='true',f='json').get('count')
def get(layer,out,where='1=1',bb=BB,extra=None):
    info=json.loads(curl(layer+'?f=json'))
    oid=info.get('objectIdField') or next((f['name'] for f in info.get('fields',[]) if f['type']=='esriFieldTypeOID'),'OBJECTID')
    feats=[];off=0;page=min(info.get('maxRecordCount',1000),2000)
    while True:
        kw=dict(where=where,geometry=bb,resultOffset=off,resultRecordCount=page,orderByFields=oid)
        kw.update(extra or {})
        r=q(layer,**kw)
        if 'error' in r: print('ERR',r['error']); break
        fs=r.get('features',[]); feats+=fs; off+=len(fs)
        if len(fs)<page and not (r.get('exceededTransferLimit') or r.get('properties',{}).get('exceededTransferLimit')): break
        if not fs: break
    fc={'type':'FeatureCollection','crs':{'type':'name','properties':{'name':'EPSG:4326'}},'features':feats}
    json.dump(fc,open(out,'w'),separators=(',',':'))
    gt={}
    for f in feats:
        g=(f.get('geometry') or {}).get('type'); gt[g]=gt.get(g,0)+1
    print(f"{os.path.basename(out)}: {len(feats)} records, {os.path.getsize(out)} bytes, {gt}")
    return feats
def info(url):
    d=json.loads(curl(url+'?f=json'))
    if 'layers' in d or 'tables' in d:
        print('SERVICE',url); print(' desc:',(d.get('serviceDescription') or '')[:400]); print(' copyright:',d.get('copyrightText')); print(' sr:',d.get('spatialReference')); print(' itemId:',d.get('serviceItemId')); print(' caps:',d.get('capabilities'))
        for l in d.get('layers',[])+d.get('tables',[]): print('  layer',l['id'],l['name'],l.get('geometryType'))
    else:
        print('LAYER',d.get('id'),d.get('name'),d.get('geometryType'),'max',d.get('maxRecordCount')); print(' desc:',(d.get('description') or '')[:600]); print(' copyright:',d.get('copyrightText')); print(' sourceSR:',(d.get('extent') or {}).get('spatialReference'), d.get('sourceSpatialReference'))
        e=d.get('editingInfo') or {}
        for k,v in e.items():
            if isinstance(v,int): print(' ',k,time.strftime('%Y-%m-%d',time.gmtime(v/1000)))
        print(' fields:',', '.join(f"{f['name']}:{f['type'].replace('esriFieldType','')}" for f in d.get('fields',[])))
if __name__=='__main__':
    c=sys.argv[1]
    if c=='info':
        for u in sys.argv[2:]: info(u)
    elif c=='count':
        print(count(sys.argv[2],*(sys.argv[3:])))
    elif c=='get':
        get(*sys.argv[2:])
