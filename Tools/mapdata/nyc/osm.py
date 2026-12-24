import xml.etree.ElementTree as ET, json
from collections import Counter, defaultdict
t=ET.parse('<map data>/nyc/raw/osm_map_api06.osm').getroot()
nodes={};ways={};rels={}
for e in t:
    if e.tag=='node': nodes[e.get('id')]=(float(e.get('lon')),float(e.get('lat')),{x.get('k'):x.get('v') for x in e.findall('tag')})
    elif e.tag=='way': ways[e.get('id')]=([n.get('ref') for n in e.findall('nd')],{x.get('k'):x.get('v') for x in e.findall('tag')})
    elif e.tag=='relation': rels[e.get('id')]=([(m.get('type'),m.get('ref'),m.get('role')) for m in e.findall('member')],{x.get('k'):x.get('v') for x in e.findall('tag')})
