# facade elements in metres from near-frontal photos: homography from four wall corners whose size (city polygon width, LiDAR heights) is known
import numpy as np
def H(src,dst):
    A=[]
    for (x,y),(u,v) in zip(src,dst): A+=[[x,y,1,0,0,0,-u*x,-u*y,-u],[0,0,0,x,y,1,-v*x,-v*y,-v]]
    return np.linalg.svd(np.array(A,float))[2][-1].reshape(3,3)
def mp(h,p): q=h@np.array([p[0],p[1],1.0]); return q[0]/q[2],q[1]/q[2]
def run(name,crops,corn,dst,items):
    f=lambda c,x,y:(x/crops[c][0]+crops[c][1],y/crops[c][0]+crops[c][2]); h=H([f(*c) for c in corn],dst); print('##',name)
    for n,c0,x0,y0,c1,x1,y1 in items:
        a=mp(h,f(c0,x0,y0)); b=mp(h,f(c1,x1,y1)); print(f'{n:34s} x {min(a[0],b[0]):6.2f}..{max(a[0],b[0]):6.2f} (w {abs(a[0]-b[0]):5.2f})   z {min(a[1],b[1]):6.2f}..{max(a[1],b[1]):6.2f} (h {abs(a[1]-b[1]):5.2f})')
r=lambda n,c,x0,y0,x1,y1:(n,c,x0,y0,c,x1,y1)
C={'t':(2,290,140),'l':(2,290,470)}
run('1420',C,[('t',160,87),('t',1226,107),('l',107,243),('l',1285,235)],[(0,13.12),(12.3,12.95),(0,3.75),(12.3,3.75)],[
 r('3F left window pair A','t',174,320,335,448),r('3F window B','t',489,321,646,451),r('3F stair window','t',861,319,917,399),r('3F right window','t',1056,318,1216,450),
 r('3F yellow panel','t',134,315,709,498),r('2F yellow panel','l',117,-80,711,110),('2F window A','t',160,584,'l',326,64),('2F window B','t',484,584,'l',650,63),('2F stair window','t',868,584,'t',925,664),('2F right window','t',1072,584,'l',1243,60),
 r('disc 1 (small ring)','t',240,189,284,233),r('disc 6 (small ring)','t',622,191,666,235),r('large yellow disc','t',735,165,827,257),
 r('ribbed yellow band','t',920,300,970,310),r('blue strip with track relief','t',858,300,917,310),r('horizontal blue strip','t',160,87,745,146),('crest top','t',745,45,'t',860,95),
 r('speed lines right top','t',968,180,1232,215),r('lines under 3F right window','t',980,458,1258,531),r('blue line above sign band','l',107,150,1285,157),r('yellow sign band','l',107,157,1285,243),
 ('eyebrow 3F left (edge, nearer)','t',80,277,'t',706,318),('eyebrow 3F right (edge, nearer)','t',995,280,'t',1302,318),r('pier left','l',95,265,195,518),r('pier right','l',1205,262,1310,515),r('sign letters (to be replaced)','l',489,184,883,250)])
C={'t':(2.5,365,130),'l':(1505/645,365,470)}
run('1424',C,[('t',88,440),('t',1378,434),('l',88,435),('l',1288,418)],[(0,12.6),(12.3,12.6),(0,4.05),(12.3,4.05)],[
 r('3F left window (4 lights)','t',120,690,385,842),r('3F centre window L','t',604,684,697,834),r('3F centre window R','t',785,684,880,834),r('3F right window','t',1092,682,1348,830),
 r('2F left window','l',118,150,357,286),r('2F centre window','l',573,142,815,279),r('2F right window','l',1026,137,1261,274),
 r('left wing / centre field step','t',88,440,407,650),r('centre field','t',407,398,1074,650),r('turquoise strip left','t',511,550,551,700),r('turquoise strip right','t',932,550,972,700),
 r('central fin','t',711,440,777,700),('fin top (nearer than wall)','t',711,37,'t',777,60),r('coral lines group (7 rows)','t',596,448,887,655),r('three short lines left','t',511,478,551,535),
 r('disc left','t',198,504,298,602),r('disc right','t',1177,499,1274,596),('eyebrow 3F left (edge)','t',20,650,'t',407,690),('eyebrow 2F left (edge)','l',20,113,'l',380,145),('eyebrow 2F centre (edge)','l',540,108,'l',846,140),
 ('rooftop canopy (set back or flush?)','t',463,180,'t',1015,240),r('stepped name panel','l',455,380,930,440)])
C={'t':(2.5,390,140),'l':(2.5,390,470)}
run('1430',C,[('t',132,278),('t',1293,262),('l',107,270),('l',1355,250)],[(0,12.75),(12.2,12.75),(0,4.05),(12.2,4.05)],[
 r('3F ribbon window','t',118,535,1318,618),r('2F ribbon window','l',108,-20,1350,95),r('one bay 3F','t',560,530,660,632),r('stone panel top','t',437,165,985,497),r('stone panel 2F-3F','t',433,665,1000,785),r('stone panel over canopy','l',430,150,1013,250),
 r('glass-block T head','t',607,97,807,163),r('glass-block T stem','t',655,163,763,338),r('white shoulders','t',441,105,972,165),r('cap','t',585,65,828,97),r('fin 1','t',228,365,238,500),r('fin 2','t',334,365,343,500),r('fin 3','t',1080,352,1090,487),r('fin 4','t',1187,350,1198,487),
 ('ledge above 3F window (edge)','t',105,500,'t',1326,530),('ledge below 3F window (edge)','t',105,628,'t',1338,662),('canopy edge','l',22,255,'l',1445,300),r('awning left','l',125,300,602,415),r('awning right','l',862,290,1347,400),r('door','l',637,420,815,628),r('door transom','l',640,318,810,412)])
