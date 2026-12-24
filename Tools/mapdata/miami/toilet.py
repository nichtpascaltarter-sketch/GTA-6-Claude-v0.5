import sys; sys.path.insert(0,'scripts')
from frame import *
from PIL import Image,ImageDraw
d=np.load('ept/b1400_2021.npz'); a,c=toloc(d['x'],d['y']); z=d['z']-2.0
m=(a>-5)&(a<40)&(c>20)&(c<62)
px=0.25; W=int(42/px); H=int(45/px); g=np.full((H,W),np.nan); jx=((c[m]-20)/px).astype(int); jy=((40-a[m])/px).astype(int); zz=z[m]
low=np.full((H,W),9.0); hi=np.zeros((H,W)); np.minimum.at(low,(jy.clip(0,H-1),jx.clip(0,W-1)),zz)
# roof-like: many returns between 2 and 4.5 m with little below
cnt=np.zeros((H,W)); np.add.at(cnt,(jy.clip(0,H-1),jx.clip(0,W-1)),(zz>1.8)&(zz<5)); 
im=np.zeros((H,W,3),'uint8'); im[...,0]=np.clip(low*50,0,255); im[...,1]=np.clip(cnt*25,0,255); im[...,2]=np.clip((low<0.4)*120,0,255)
I=Image.fromarray(im).resize((W*5,H*5),Image.NEAREST); D=ImageDraw.Draw(I)
for v in range(20,62,5): D.line([((v-20)/px*5,0),((v-20)/px*5,H*5)],fill=(90,90,90)); D.text(((v-20)/px*5+2,2),f'c{v}',fill=(255,255,255))
for v in range(-5,41,5): D.line([(0,(40-v)/px*5),(W*5,(40-v)/px*5)],fill=(90,90,90)); D.text((2,(40-v)/px*5+2),f'a{v}',fill=(255,255,255))
I.save('img/toilet.png'); print(I.size)
cl=d['cls'][m]; b=cl==6; print('class 6 points',b.sum(), 'along',np.percentile(a[m][b],[1,99]).round(1),'across',np.percentile(c[m][b],[1,99]).round(1),'height',np.percentile(zz[b],[5,50,95]).round(2)) if b.sum() else print('no class 6')
for n in('osm_buildings','mdc_building_footprint_2d'):
    for g_,p in load(n):
        L=tl(g_); q=L.centroid
        if -60<q.x<70 and 12<q.y<240: print(n,'along %.1f..%.1f across %.1f..%.1f'%(L.bounds[0],L.bounds[2],L.bounds[1],L.bounds[3]),{k:v for k,v in p.items() if v and k in('name','building','amenity','HEIGHT','TYPE','height')})
for n in('osm_pois','osm_other','osm_landcover_leisure','osm_barriers'):
    for g_,p in load(n):
        q=tl(g_).centroid
        if -60<q.x<70 and 12<q.y<260: print(n,g_.geom_type,'along %.1f across %.1f'%(q.x,q.y),{k:v for k,v in p.items() if v and k not in('osm_id',)})
