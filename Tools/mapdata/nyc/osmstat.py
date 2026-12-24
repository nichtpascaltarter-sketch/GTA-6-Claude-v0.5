exec(open('<map data>/nyc/scripts/osm.py').read())
W,S,E,N=-74.0085,40.7035,-73.9960,40.7130
inb=lambda n: W<=nodes[n][0]<=E and S<=nodes[n][1]<=N
print('nodes',len(nodes),'ways',len(ways),'rels',len(rels))
nt=[v[2] for k,v in nodes.items() if inb(k)]
for key in ('highway','natural','amenity','emergency','barrier','man_made','street_furniture','traffic_calming','power','tourism','historic'):
    print(key,Counter(x[key] for x in nt if key in x).most_common(25))
hw=[(w,x) for w,(r,x) in ways.items() if 'highway' in x]
print('highway ways',Counter(x['highway'] for w,x in hw).most_common(30))
print('surface',Counter(x.get('surface') for w,x in hw).most_common(20))
b=[x for w,(r,x) in ways.items() if 'building' in x or 'building:part' in x]+[x for r,(m,x) in rels.items() if 'building' in x or 'building:part' in x]
print('buildings',sum('building' in x for x in b),'parts',sum('building:part' in x for x in b))
for k in ('height','building:levels','roof:shape','building:material','building:colour','roof:height','nycdoitt:bin','start_date','roof:material'): print('  ',k,sum(k in x for x in b))
print('roof shapes',Counter(x.get('roof:shape') for x in b).most_common(12))
print('street lamps attrs',Counter(k for x in nt if x.get('highway')=='street_lamp' for k in x).most_common(20))
print('sett streets:')
for w,x in hw:
    if x.get('surface') in ('sett','cobblestone','paving_stones','unhewn_cobblestone','brick','bricks','cobblestone:flattened') and x['highway'] not in ('footway','steps'):
        print('  ',w,x.get('name'),x['highway'],x.get('surface'),x.get('lanes'),x.get('oneway'),x.get('width'),x.get('maxspeed'))
