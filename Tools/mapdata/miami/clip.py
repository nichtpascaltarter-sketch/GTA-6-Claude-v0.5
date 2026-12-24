import sys; sys.path.insert(0,'scripts')
import json,shapely,os,warnings; warnings.filterwarnings('ignore')
from shapely.geometry import shape,mapping,box
B=box(-80.1335,25.7735,-80.1275,25.7885)
def rnd(o): return [rnd(v) for v in o] if isinstance(o,(list,tuple)) else round(o,7)
for n in sys.argv[1:]:
    p=f'../raw/{n}.geojson'; a=os.path.getsize(p); d=json.load(open(p)); out=[]
    for f in d['features']:
        g=shapely.make_valid(shape(f['geometry'])).intersection(B)
        if g.is_empty: continue
        m=mapping(g); 
        if 'coordinates' in m: m=dict(type=m['type'],coordinates=rnd(m['coordinates']))
        f['geometry']=m; out.append(f)
    d['features']=out; d['note']='clipped to -80.1335,25.7735,-80.1275,25.7885 and rounded to 7 decimals after download'; json.dump(d,open(p,'w'),separators=(',',':')); print(n,len(out),a,'->',os.path.getsize(p))
