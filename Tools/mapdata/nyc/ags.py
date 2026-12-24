#!/usr/bin/env python3
# ags.py info|get  — ArcGIS REST FeatureServer helper (bounding-box GeoJSON download with paging)
import sys,json,subprocess,urllib.parse,os
W,S,E,N=-74.0085,40.7035,-73.9960,40.7130
def j(url,params):
    cmd=['curl','-sS','-m','120','-G',url]
    for k,v in params.items(): cmd+=['--data-urlencode',f'{k}={v}']
    r=subprocess.run(cmd,capture_output=True,text=True)
    return json.loads(r.stdout)
def info(base):
    d=j(base,{'f':'json'})
    for l in d.get('layers',[]):
        q=j(f"{base}/{l['id']}",{'f':'json'})
        c=j(f"{base}/{l['id']}/query",{'where':'1=1','geometry':f'{W},{S},{E},{N}','geometryType':'esriGeometryEnvelope','inSR':4326,'spatialRel':'esriSpatialRelIntersects','returnCountOnly':'true','f':'json'})
        t=j(f"{base}/{l['id']}/query",{'where':'1=1','returnCountOnly':'true','f':'json'})
        print(base.split('/')[-2],'layer',l['id'],q.get('name'),q.get('geometryType'),'SR',(q.get('extent') or {}).get('spatialReference'),'maxRec',q.get('maxRecordCount'),'box',c.get('count'),'total',t.get('count'),'fmt',q.get('supportedQueryFormats'),'edited',(q.get('editingInfo') or {}).get('dataLastEditDate'))
        print('   copyright:',q.get('copyrightText'),'| fields:',[f['name'] for f in q.get('fields',[])][:45])
        if '--domains' in sys.argv:
            for f in q.get('fields',[]):
                if f.get('domain') and f['domain'].get('codedValues'): print('   dom',f['name'],{x['code']:x['name'] for x in f['domain']['codedValues']})
            for ty in q.get('types',[])[:60]: print('   type',ty.get('id'),ty.get('name'))
            dr=(q.get('drawingInfo') or {}).get('renderer') or {}
            if dr.get('uniqueValueInfos'): print('   renderer',dr.get('field1'),{u['value']:u['label'] for u in dr['uniqueValueInfos']})
def get(layer,out,where='1=1',extra=None):
    feats=[];off=0
    while True:
        p={'where':where,'geometry':f'{W},{S},{E},{N}','geometryType':'esriGeometryEnvelope','inSR':4326,'spatialRel':'esriSpatialRelIntersects','outFields':'*','outSR':4326,'resultOffset':off,'resultRecordCount':1000,'f':'geojson'}
        if extra: p.update(extra)
        d=j(layer+'/query',p)
        if 'features' not in d: print('ERR',str(d)[:300]); return
        feats+=d['features']
        if len(d['features'])<1000 and not d.get('exceededTransferLimit') and not (d.get('properties') or {}).get('exceededTransferLimit'): break
        off+=len(d['features'])
    json.dump({'type':'FeatureCollection','features':feats},open(out,'w'))
    print(os.path.basename(out),len(feats),os.path.getsize(out))
if __name__=='__main__':
    if sys.argv[1]=='info':
        for b in [a for a in sys.argv[2:] if not a.startswith('--')]:
            try: info(b)
            except Exception as ex: print(b,'ERR',ex)
    else: get(sys.argv[2],sys.argv[3])
