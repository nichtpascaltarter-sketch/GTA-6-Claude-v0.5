# plan of the block in the local frame: laser heights in grey, measured layout on top
import sys,json; sys.path.insert(0,'scripts')
from frame import *
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle
L=json.load(open('../derived/block1400_layout.json')); d=np.load('ept/b1400_2021.npz'); a,c=toloc(d['x'],d['y']); z=d['z']
px=0.25; A0,A1,C0,C1=-45,45,-55,100; m=(a>A0)&(a<A1)&(c>C0)&(c<C1); W=int((C1-C0)/px); H=int((A1-A0)/px); top=np.full((H,W),np.nan)
j=((c[m]-C0)/px).astype(int).clip(0,W-1); i=((A1-a[m])/px).astype(int).clip(0,H-1); o=np.argsort(z[m]); top[i[o],j[o]]=z[m][o]
fig,ax=plt.subplots(figsize=(19.4,11.6),dpi=110); ax.imshow(np.clip((top-1.5)/17,0,1)**0.45,cmap='gray',extent=(C0,C1,A0,A1),interpolation='nearest')
col={'west sidewalk':'#e8b7a8','valet':'#9a9a9a','travel':'#5f6470','buffer':'#d9d9d9','green':'#2f8f5b','east gutter':'#c9c4b5','east sidewalk':'#e39a93','lawn':'#7fae5a','promenade':'#cfcfc4'}
for s in L['strips']:
    if isinstance(s['across'],list):
        for k,v in col.items():
            if s['name'].startswith(k): ax.add_patch(Rectangle((s['across'][0],A0),s['across'][1]-s['across'][0],A1-A0,color=v,alpha=0.42,lw=0))
for b in L['buildings']+L['neighbours']:
    x0,x1=max(b['along'][0],A0),min(b['along'][1],A1)
    if x1<=x0: continue
    ax.add_patch(Rectangle((-49.5,x0),38,x1-x0,fill=False,ec='#ff8c00' if b in L['buildings'] else '#ffd27f',lw=2.2)); ax.text(-30,(x0+x1)/2,b['address'].split()[0]+f"\nparapet {b.get('parapet','-')} m, top {b['top']} m",color='#7a2e00',ha='center',va='center',fontsize=9,weight='bold')
for f in json.load(open('../derived/block1400_palms_2021lidar.geojson'))['features']:
    p=f['properties']; ax.add_patch(plt.Circle((p['across_m'],p['along_m']),0.5,color='#00e05a')); ax.text(p['across_m']+0.7,p['along_m'],f"{p['height_m']:.0f}",color='#b6ffcf',fontsize=7)
for f in json.load(open('../derived/block1400_lamps_2021lidar.geojson'))['features']:
    p=f['properties']; ax.plot(p['across_m'],p['along_m'],'*',color='#ffe600',ms=13,mec='k')
for f in json.load(open('../derived/block1400_beach_wall_2021lidar.geojson'))['features']:
    q=np.array(f['properties']['along_across_m']); ax.plot(q[:,1],q[:,0],color='#ff3bd0',lw=3)
t=L['small_building_in_park']; ax.add_patch(Rectangle((t['across'][0],t['along'][0]),t['across'][1]-t['across'][0],t['along'][1]-t['along'][0],fill=False,ec='cyan',lw=2))
for r,cc,n in (((-27,21,-14,67),'red','48 x 81 m, recommended'),((-30,30,-22,38),'yellow','60 x 60 m')): ax.add_patch(Rectangle((r[2],r[0]),r[3]-r[2],r[1]-r[0],fill=False,ec=cc,lw=2.4,ls='--',label=n))
ax.set_xlim(C0,C1); ax.set_ylim(A0,A1); ax.set_xlabel('across, metres east of the highest line of the road'); ax.set_ylabel('along, metres north'); ax.set_xticks(range(-50,101,10)); ax.set_yticks(range(-40,41,10)); ax.grid(alpha=0.25); ax.legend(loc='upper right')
ax.set_title('Block at 1420 to 1430 Ocean Drive: laser scan 2021 with the measured layout. Green: tree crowns with height in m; stars: lamps; pink: beach wall; cyan: small park building')
fig.tight_layout(); fig.savefig('../derived/block1400_plan.png'); 
import os; print(os.path.getsize('../derived/block1400_plan.png'))
