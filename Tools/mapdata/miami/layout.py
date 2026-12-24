# writes block1400_frame.json and block1400_layout.json (measured values, see research/miami-data.md)
import json,os
O='../derived/'
F=dict(name='1400 block of Ocean Drive, proposed scene',
 origin=dict(lat=25.786114,lon=-80.129611,utm17n_epsg6346=[587265.71,2852286.05],note='on the highest line of the roadway, in front of 1424 Ocean Drive'),
 axis=dict(along='north, bearing 7.99 deg true / 7.61 deg grid (UTM 17N)',across='east, bearing 97.99 deg true'),
 unreal='X = along*100, Y = across*100, Z = (height-1.81)*100; left-handed, nothing is mirrored',
 heights='metres NAVD88 (GEOID18), 2021 scan: middle of the road 1.81, gutters 1.71, west sidewalk 1.84-1.92, east sidewalk 1.85-1.89. The 2024 scan reads about 0.04 m higher.',
 areas=dict(recommended_48x81=dict(along=[-27,21],across=[-14,67],centre=[25.786054,-80.129354]),square_60x60_without_wall=dict(along=[-30,30],across=[-22,38],centre=[25.786104,-80.129532]),large_60x90=dict(along=[-30,30],across=[-22,68],centre=[25.786085,-80.129384])))
json.dump(F,open(O+'block1400_frame.json','w'),indent=1)
L=dict(
 note='Measured layout of the 1400 block of Ocean Drive in the local frame of block1400_frame.json. across = metres east of the highest line of the road, z = metres NAVD88 in the 2021 scan. Sources: LiDAR 2021 and 2024, photos of August 2025 and January 2026. Accuracy about 0.1 m, house fronts 0.2 m.',
 strips=[
  dict(name='upper facade plane of the three hotels',across=-11.5),
  dict(name='front of the porch walls',across=-10.3),
  dict(name='west sidewalk, light pinkish-grey concrete, joints about 1.5 m',across=[-10.3,-5.9],z=[1.92,1.84]),
  dict(name='west kerb, top and face painted yellow',across=[-5.9,-5.7],height=0.13),
  dict(name='valet and parking lane including the 0.6 m gutter',across=[-5.7,-3.05],z=[1.71,1.76]),
  dict(name='white line 0.1 m',across=-3.05),
  dict(name='travel lane, one way, southbound',across=[-3.05,1.1],z=[1.76,1.81,1.80]),
  dict(name='white line',across=1.1),
  dict(name='buffer with white diagonal lines and black rubber separators',across=[1.1,2.3],z=[1.80,1.79],separator_across=1.7,separator_spacing=2.8,separator_size=[0.82,0.21,0.13]),
  dict(name='white line',across=2.3),
  dict(name='green two-way bicycle lane with yellow dashed centre line',across=[2.4,5.05],yellow_dashes_across=3.8,z=[1.785,1.73]),
  dict(name='white line',across=5.1),
  dict(name='east gutter, bare concrete',across=[5.2,5.75],z=1.71),
  dict(name='east kerb, grey concrete',across=[5.75,5.9],height=0.14),
  dict(name='east sidewalk, pink-tinted concrete',across=[5.9,8.95],z=[1.85,1.89]),
  dict(name='lawn of the park; low bank with its top between 14 and 20 m',across=[8.95,55.5],z=[1.89,2.36,1.97]),
  dict(name='promenade, plain grey concrete, about 5.5 m wide, follows the wall',across=[55.5,61.0],z=[1.98,2.06]),
  dict(name='low stone wall, see block1400_beach_wall_2021lidar.geojson',across=[60.8,66.5],height=0.75,thickness=0.45,opening_along=[-26.5,-23.5]),
  dict(name='hard sand strip with thin grass',across=[62,90],z=[2.0,1.9]),
  dict(name='dune with bushes, crest between 110 and 118 m',across=[93,130],z=[2.4,4.35,3.0]),
  dict(name='open beach',across=[130,215],z=[3.0,1.8]),dict(name='water line about',across=215)],
 buildings=[dict(address='1420 Ocean Drive',along=[-22.6,-10.3],front_across=-11.5,depth=38,parapet=13.05,top=16.2),dict(address='1424 Ocean Drive',along=[-7.5,5.05],front_across=-11.55,depth=38,parapet=12.85,fin=16.25,top=18.85),dict(address='1430 Ocean Drive',along=[7.7,20.2],front_across=-11.55,depth=38,parapet=12.75,pylon=15.2,top=19.3)],
 neighbours=[dict(address='1400 Ocean Drive',along=[-99.6,-85.9],top=24.1),dict(address='1410 Ocean Drive',along=[-84.1,-56],top=18.7),dict(address='1412 Ocean Drive',along=[-54,-40],top=14.0),dict(address='1418 Ocean Drive',along=[-38.0,-25.4],parapet=12.2,top=14.7),dict(address='1440 Ocean Drive',along=[22.8,58.7],top=19.3)],
 building_heights='metres above the west sidewalk (1.89 NAVD88); positions from the walls in the 2021 scan',
 small_building_in_park=dict(what='public toilet block with hedges on both sides',along=[17,21],across=[41,45],height=2.85),
 lifeguard_tower=dict(along=-27.5,across=211.4,source='OpenStreetMap, only as a rough position'))
json.dump(L,open(O+'block1400_layout.json','w'),indent=1)
print([ (f,os.path.getsize(O+f)) for f in ('block1400_frame.json','block1400_layout.json')])
