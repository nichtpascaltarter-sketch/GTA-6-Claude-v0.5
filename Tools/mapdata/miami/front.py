import sys; sys.path.insert(0,'scripts')
from prof import stv
import numpy as np
from PIL import Image,ImageDraw
f,out,s0,s1,t0,t1=sys.argv[1],sys.argv[2],*map(float,sys.argv[3:7]); d=np.load(f); s,t=stv(d['x'],d['y']); m=(s>s0)&(s<s1)&(t>t0)&(t<t1); s,t,z=s[m],t[m],d['z'][m]-1.89
px=0.05; W=int((s1-s0)/px); H=int(21/px); im=np.zeros((H,W,3),'uint8')+18
o=np.argsort(t); ix=((s1-s)/px).astype(int) if False else ((s-s0)/px).astype(int); iy=(H-1-(z+0.5)/px).astype(int); k=(ix>=0)&(ix<W)&(iy>=0)&(iy<H)
c=np.clip((t-t0)/(t1-t0),0,1)
import colorsys
lut=np.array([[int(255*v) for v in colorsys.hsv_to_rgb(0.66*(1-q),0.9,1)] for q in np.linspace(0,1,256)],'uint8')
for i in o:
    if k[i]: im[max(iy[i]-0,0):iy[i]+1,ix[i]:ix[i]+2]=lut[int(c[i]*255)]
I=Image.fromarray(im); D=ImageDraw.Draw(I)
for h in range(0,21,1): y=H-1-(h+0.5)/px; D.line([(0,y),(14 if h%5 else 30,y)],fill=(255,255,255)); 
for h in range(0,21,5): D.text((34,H-1-(h+0.5)/px-6),f'{h} m',fill=(255,255,255))
I.save(out); print(I.size)
