import sys; sys.path.insert(0,'scripts')
from geo import *
import math
segs=[]
for g,p in load('mdc_street_network'):
    if p.get('SNAME')=='OCEAN DR':
        g2=g.geoms[0] if g.geom_type.startswith('Multi') else g
        c=list(g2.coords)
        if c[0][1]>c[-1][1]: c=c[::-1]
        segs.append((c[0][1],p['L_ADD_FROM'],c))
segs.sort()
pts=[]
for y,a,c in segs:
    b=math.degrees(math.atan2(c[-1][0]-c[0][0],c[-1][1]-c[0][1])); print('block',a,'len',round(math.dist(c[0],c[-1]),1),'grid bearing',round(b,2))
    pts+= c if not pts else c[1:]
CL=LineString(pts)
def st(x,y):
    p=Point(x,y); s=CL.project(p); q=CL.interpolate(s); q2=CL.interpolate(min(s+1,CL.length)); q1=CL.interpolate(max(s-1,0))
    dx,dy=q2.x-q1.x,q2.y-q1.y; sg=np.sign(dx*(q.y-y)-dy*(q.x-x))
    # positive = east
    t=((x-q.x)*dy-(y-q.y)*dx)/math.hypot(dx,dy)
    return s,t
if __name__=='__main__':
    lon,lat=back(CL).coords[0]; conv=pyproj.Proj(6346).get_factors(-80.13,25.78).meridian_convergence; print('grid convergence at area',round(conv,3),'deg (true bearing = grid + this)')
    d=np.load('ept/a2021_d9.npz'); X,Y,Z,C=d['x'],d['y'],d['z'],d['cls']
    from shapely import STRtree
    P=shapely.points(X,Y); tree=STRtree(P)
    ub=load('mdc_building_footprint_ubid_folio'); fp=load('mdc_building_footprint_2d'); hp=load('cmb_historic_properties')
    osm=load('osm_buildings')
    rows=[]
    for g,p in hp:
        if 'OCEAN DR' not in str(p['Street']): continue
        c=g.centroid; s,t=st(c.x,c.y); mb=[st(*q) for q in (g.convex_hull.exterior.coords)]
        ss=[a for a,b in mb]; tt=[b for a,b in mb]
        idx=tree.query(g.buffer(-0.5),predicate='contains'); z=Z[idx]; cl=C[idx]
        ring=g.buffer(4).difference(g.buffer(1)); gi=tree.query(ring,predicate='contains'); gz=Z[gi][C[gi]==2]
        zg=np.median(gz) if len(gz) else np.nan; r=z[cl==6]
        # county footprint match
        best=max(ub,key=lambda u:u[0].intersection(g).area); bp=best[1]; b2=max(fp,key=lambda u:u[0].intersection(g).area)
        on=max(osm,key=lambda u:u[0].intersection(g).area); op=on[1] if on[0].intersection(g).area>20 else {}
        lon,lat=ll(c.x,c.y)
        rows.append((s,p['Number'],p['Year'],p['Stories'],p['Style'],p['Architect'],round(min(ss),1),round(max(ss),1),round(max(tt),1),round(min(tt),1),len(r),round(float(zg),2), *(round(float(np.percentile(r,q))-float(zg),1) if len(r)>20 else None for q in (50,90,99)), bp.get('BLDG_HEIGHT'),bp.get('FLOORS'),bp.get('YEAR_BUILT'),b2[1].get('HEIGHT'),op.get('height'),op.get('building:levels'),op.get('name'),round(lat,6),round(lon,6)))
    rows.sort()
    print('num|year|stories|style|architect|s0-s1 (m from 4th)|front t|rear t|n|ground NAVD88|roof p50|p90|p99|county BLDG_HEIGHT|FLOORS|YEAR_BUILT|footprint HEIGHT|osm h|osm levels|osm name|lat|lon')
    for r in rows: print('|'.join(str(v) for v in r[1:]))
