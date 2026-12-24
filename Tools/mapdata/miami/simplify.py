import sys; sys.path.insert(0,'scripts')
from geo import *
import os
n,tol=sys.argv[1],float(sys.argv[2]); p=f'../raw/{n}.geojson'; a=os.path.getsize(p); d=json.load(open(p)); v0=v1=0
def rnd(o): return [rnd(v) for v in o] if isinstance(o,(list,tuple)) else round(o,7)
for f in d['features']:
    g=fwd(shape(f['geometry'])); v0+=shapely.get_num_coordinates(g); h=shapely.make_valid(g.simplify(tol)); v1+=shapely.get_num_coordinates(h); m=mapping(back(h))
    f['geometry']=dict(type=m['type'],coordinates=rnd(m['coordinates'])) if 'coordinates' in m else m
d['note']=(d.get('note','')+f'; outlines simplified to {tol} m').strip('; '); json.dump(d,open(p,'w'),separators=(',',':')); print(n,len(d['features']),v0,'->',v1,'vertices',a,'->',os.path.getsize(p))
