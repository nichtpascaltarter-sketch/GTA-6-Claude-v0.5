import json,subprocess,sys,os
# 3D polylines/points with Z (feet, NAVD88) in EPSG:2263 -> GeoJSON-like file with a named CRS
def j(url,p):
    c=['curl','-sS','-m','120','-G',url]
    for k,v in p.items(): c+=['--data-urlencode',f'{k}={v}']
    return json.loads(subprocess.run(c,capture_output=True,text=True).stdout)
def get(layer,out):
    fs=[];off=0
    while True:
        d=j(layer+'/query',{'where':'1=1','geometry':'-74.0085,40.7035,-73.9960,40.7130','geometryType':'esriGeometryEnvelope','inSR':4326,'spatialRel':'esriSpatialRelIntersects','outFields':'*','outSR':2263,'returnZ':'true','resultOffset':off,'resultRecordCount':1000,'f':'json'})
        for f in d['features']:
            g=f['geometry']
            geo={'type':'MultiLineString','coordinates':g['paths']} if 'paths' in g else ({'type':'Polygon','coordinates':g['rings']} if 'rings' in g else {'type':'Point','coordinates':[g['x'],g['y'],g.get('z')]})
            fs.append({'type':'Feature','properties':f['attributes'],'geometry':geo})
        if not d.get('exceededTransferLimit'): break
        off+=len(d['features'])
    json.dump({'type':'FeatureCollection','crs':{'type':'name','properties':{'name':'urn:ogc:def:crs:EPSG::2263'}},'features':fs},open(out,'w'))
    zs=[p[2] for f in fs if f['geometry']['type']=='MultiLineString' for l in f['geometry']['coordinates'] for p in l if len(p)>2]
    print(os.path.basename(out),len(fs),os.path.getsize(out),'z',(min(zs),max(zs)) if zs else None, 'zero-z',sum(1 for z in zs if z==0))
get(sys.argv[1],sys.argv[2])
