import sys; sys.path.insert(0,'scripts')
from frame import *
import re,subprocess,os
t=subprocess.run(['./venv/bin/python','scripts/wall2.py'],capture_output=True,text=True).stdout
P={int(m[1]):eval(m[2]) for m in re.finditer(r'(-?\d+) (\[[^\]]*\])',t)}
S=[(v,min(q[0] for q in P[v] if q[0]>60)) for v in range(-44,-26) if P.get(v)]
B=[(-27,63.5),(-26,63.4),(-24,63.2),(-23,62.9)]
N=[(v,min(q[0] for q in P[v] if q[0]>60)) for v in range(-23,42) if P.get(v)]
def f(L,part):
    co=[]
    for a,c in L: x,y=world(a,c); lon,lat=ll(x,y); co.append([round(float(lon),7),round(float(lat),7)])
    return dict(type='Feature',geometry=dict(type='LineString',coordinates=co),properties=dict(part=part,along_across_m=[[a,c] for a,c in L],top_above_promenade_m=0.75,thickness_m=0.45))
d=dict(type='FeatureCollection',note='Centre lines of the low stone wall between promenade and beach, from the 2021 LiDAR. The opening (along -26.5 to -23.5) is screened by a short separate piece 1.6-1.8 m further east.',features=[f(S,'south'),f(B,'screen behind the opening'),f(N,'north')])
json.dump(d,open('../derived/block1400_beach_wall_2021lidar.geojson','w'),separators=(',',':')); print([len(x['geometry']['coordinates']) for x in d['features']],os.path.getsize('../derived/block1400_beach_wall_2021lidar.geojson'),S[-2:],N[:2],N[-1])
