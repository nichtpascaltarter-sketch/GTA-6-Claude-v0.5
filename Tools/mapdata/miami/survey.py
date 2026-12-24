import sys; sys.path.insert(0,'scripts')
import agol, json
C='https://services.arcgis.com/8Pc9XBTAsYuxx9Ny/arcgis/rest/services/'
names=sys.argv[1:]
for n in names:
    try:
        d=json.loads(agol.curl(C+n+'/FeatureServer?f=json'))
        if 'error' in d: print(n,'ERR',d['error']); continue
        for l in d.get('layers',[]):
            u=f"{C}{n}/FeatureServer/{l['id']}"
            try: c=agol.count(u)
            except Exception as e: c=repr(e)[:80]
            print(f"{n}/{l['id']} | {l['name']} | {l.get('geometryType')} | count {c} | item {d.get('serviceItemId')}")
    except BaseException as e: print(n,'FAIL',repr(e)[:150])
