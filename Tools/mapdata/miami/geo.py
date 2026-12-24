import json, numpy as np, warnings
warnings.filterwarnings('ignore')
import pyproj, shapely
from shapely.geometry import shape, mapping, Point, LineString, Polygon
_f=pyproj.Transformer.from_crs(4326,6346,always_xy=True); _b=pyproj.Transformer.from_crs(6346,4326,always_xy=True)
def fwd(g): return shapely.transform(g,lambda a: np.column_stack(_f.transform(a[:,0],a[:,1])))
def back(g): return shapely.transform(g,lambda a: np.column_stack(_b.transform(a[:,0],a[:,1])))
def xy(lon,lat): return _f.transform(lon,lat)
def ll(x,y): return _b.transform(x,y)
def load(n,d='../raw'): return [(fwd(shape(f['geometry'])),f['properties']) for f in json.load(open(f'{d}/{n}.geojson'))['features'] if f.get('geometry')]
