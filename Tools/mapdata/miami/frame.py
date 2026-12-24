import sys; sys.path.insert(0,'scripts')
from geo import *
import math
ox,oy=587265.71,2852286.05; b=math.radians(7.61)
def toloc(X,Y): dx,dy=np.asarray(X)-ox,np.asarray(Y)-oy; return dx*math.sin(b)+dy*math.cos(b), dx*math.cos(b)-dy*math.sin(b)
def world(a,c): return ox+a*math.sin(b)+c*math.cos(b), oy+a*math.cos(b)-c*math.sin(b)
def tl(g): return shapely.transform(g,lambda A: np.column_stack(toloc(A[:,0],A[:,1])))
if __name__=='__main__':
    def out(n,a,c):
        x,y=world(a,c); lon,lat=ll(x,y); print(f'{n:26s} along {a:6.1f} across {c:6.1f}  lat {lat:.6f} lon {lon:.6f}  UTM17N {x:.2f} {y:.2f}')
    out('origin',0,0)
    for n,c in (('west edge',-22),('east edge 60',38),('east edge 90',68)): out(n+' S',-30,c); out(n+' N',30,c)
    out('centre 60x60',0,8); out('centre 60x90',0,23)
    for g,p in load('cmb_historic_properties'):
        if p['Number'] in('1410','1412','1418','1420','1424','1430','1440') and 'OCEAN' in p['Street']:
            L=tl(g); x0,y0,x1,y1=L.bounds; c=g.centroid; lon,lat=ll(c.x,c.y); print('city',p['Number'],'along %.1f..%.1f across %.1f..%.1f width %.1f depth %.1f area %.0f centroid %.6f %.6f'%(x0,x1,y0,y1,x1-x0,y1-y0,g.area,lat,lon))
    for n in ('mdc_building_footprint_2d','osm_buildings','mdc_building_footprint_ubid_folio'):
        for g,p in load(n):
            L=tl(g); x0,y0,x1,y1=L.bounds
            if -52<L.centroid.x<40 and -52<L.centroid.y<-5 and g.area>80: print(n,'along %.1f..%.1f across %.1f..%.1f area %.0f'%(x0,x1,y0,y1,g.area),{k:p.get(k) for k in('HEIGHT','SOURCE','YEARUPDATE','name','ADDRESS','BLDG_HEIGHT','FLOORS','YEAR_BUILT') if p.get(k)})
    for g,p in load('mdc_parcels'):
        L=tl(g); x0,y0,x1,y1=L.bounds
        if -52<L.centroid.x<35 and -52<L.centroid.y<-5: print('parcel along %.1f..%.1f across %.1f..%.1f'%(x0,x1,y0,y1),p.get('FOLIO'))
    for n in ('osm_pois','osm_other','osm_leisure','osm_landcover_leisure','osm_barriers','mdc_stormwater_points','mdc_traffic_signals','mdc_bus_stops','osm_highways'):
        try: R=load(n)
        except Exception as e: continue
        for g,p in R:
            c=tl(g).centroid
            if -45<c.x<45 and -20<c.y<80: print(n,g.geom_type,'along %.1f across %.1f'%(c.x,c.y),{k:v for k,v in p.items() if v and k not in('id','type','timestamp','version','changeset') and not str(k).startswith('tiger')} if len(p)<30 else list(p.items())[:8])
