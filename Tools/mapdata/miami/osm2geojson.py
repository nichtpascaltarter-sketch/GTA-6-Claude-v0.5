"""Convert an OSM XML file to GeoJSON layers without user names. Usage: osm2geojson.py in.osm outdir"""
import sys, json, collections, xml.etree.ElementTree as ET
src,out=sys.argv[1],sys.argv[2]
r=ET.parse(src).getroot()
nodes={};ntags={};ways={};wtags={};rels={}
for e in r:
    tags={t.get('k'):t.get('v') for t in e.findall('tag')}
    if e.tag=='node':
        nodes[e.get('id')]=(float(e.get('lon')),float(e.get('lat')))
        if tags: ntags[e.get('id')]=tags
    elif e.tag=='way':
        ways[e.get('id')]=[n.get('ref') for n in e.findall('nd')]; wtags[e.get('id')]=tags
    elif e.tag=='relation':
        rels[e.get('id')]=([(m.get('type'),m.get('ref'),m.get('role')) for m in e.findall('member')],tags)
def feat(g,t,i): return {'type':'Feature','id':i,'geometry':g,'properties':{'osm_id':i,**t}}
AREA={'building','building:part','leisure','landuse','natural','amenity','man_made','area:highway','swimming_pool','parking'}
def isarea(t,ids):
    if ids[0]!=ids[-1] or len(ids)<4: return False
    if t.get('area')=='yes': return True
    if t.get('area')=='no' or 'highway' in t or 'barrier' in t: return False
    return any(k in t for k in AREA)
L=collections.defaultdict(list)
def cls(t,geom):
    if 'building' in t: return 'buildings'
    if 'building:part' in t: return 'building_parts'
    if t.get('natural') in('tree','tree_row'): return 'trees'
    if t.get('highway')=='street_lamp': return 'street_lamps'
    if 'highway' in t or t.get('area:highway'): return 'highways'
    if 'barrier' in t: return 'barriers'
    if t.get('natural') or t.get('landuse') or t.get('leisure') or t.get('surface'): return 'landcover_leisure'
    if any(k in t for k in('amenity','tourism','shop','emergency','man_made','historic','public_transport','traffic_sign','advertising','office')): return 'pois'
    return 'other'
used=set()
for i,(mem,t) in rels.items():
    if t.get('type') in('multipolygon','building') and t:
        def rings(role):
            segs=[list(ways[m[1]]) for m in mem if m[0]=='way' and m[1] in ways and (m[2] or 'outer')==role]
            res=[]
            while segs:
                cur=segs.pop(0)
                ch=True
                while cur[0]!=cur[-1] and ch:
                    ch=False
                    for k,s in enumerate(segs):
                        if s[0]==cur[-1]: cur+=s[1:]
                        elif s[-1]==cur[-1]: cur+=s[::-1][1:]
                        elif s[-1]==cur[0]: cur=s[:-1]+cur
                        elif s[0]==cur[0]: cur=s[::-1][:-1]+cur
                        else: continue
                        segs.pop(k); ch=True; break
                if cur[0]==cur[-1] and all(n in nodes for n in cur): res.append([nodes[n] for n in cur])
            return res
        o=rings('outer') or rings('outline'); inn=rings('inner')
        if o:
            polys=[[x]+(inn if k==0 else []) for k,x in enumerate(o)]
            L[cls(t,'a')].append(feat({'type':'MultiPolygon','coordinates':polys},t,'relation/'+i))
for i,ids in ways.items():
    t=wtags[i]
    if not t: continue
    c=[nodes[n] for n in ids if n in nodes]
    if len(c)<2: continue
    g={'type':'Polygon','coordinates':[c]} if isarea(t,ids) else {'type':'LineString','coordinates':c}
    L[cls(t,'w')].append(feat(g,t,'way/'+i))
for i,t in ntags.items():
    L[cls(t,'n')].append(feat({'type':'Point','coordinates':nodes[i]},t,'node/'+i))
import os
for k,v in sorted(L.items()):
    p=f'{out}/osm_{k}.geojson'
    json.dump({'type':'FeatureCollection','features':v},open(p,'w'),separators=(',',':'))
    print(p,len(v),os.path.getsize(p),dict(collections.Counter(f['geometry']['type'] for f in v)))
