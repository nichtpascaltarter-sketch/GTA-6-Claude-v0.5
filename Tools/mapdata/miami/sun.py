"""Solar position after Meeus / NOAA Solar Calculator formulas. Azimuth clockwise from true north, elevation with standard refraction."""
import math, datetime as dt
def sun(t,lat,lon):
    jd=(t-dt.datetime(2000,1,1,12)).total_seconds()/86400+2451545.0; T=(jd-2451545)/36525; r=math.radians; D=math.degrees
    L0=(280.46646+T*(36000.76983+T*0.0003032))%360; M=357.52911+T*(35999.05029-0.0001537*T); e=0.016708634-T*(0.000042037+0.0000001267*T)
    C=math.sin(r(M))*(1.914602-T*(0.004817+0.000014*T))+math.sin(r(2*M))*(0.019993-0.000101*T)+math.sin(r(3*M))*0.000289
    lam=L0+C-0.00569-0.00478*math.sin(r(125.04-1934.136*T)); eps0=23+(26+(21.448-T*(46.815+T*(0.00059-T*0.001813)))/60)/60; eps=eps0+0.00256*math.cos(r(125.04-1934.136*T))
    dec=math.asin(math.sin(r(eps))*math.sin(r(lam))); y=math.tan(r(eps/2))**2
    eot=4*D(y*math.sin(2*r(L0))-2*e*math.sin(r(M))+4*e*y*math.sin(r(M))*math.cos(2*r(L0))-0.5*y*y*math.sin(4*r(L0))-1.25*e*e*math.sin(2*r(M)))
    mins=t.hour*60+t.minute+t.second/60; tst=(mins+eot+4*lon)%1440; ha=tst/4-180
    if ha<-180: ha+=360
    la=r(lat); cz=math.sin(la)*math.sin(dec)+math.cos(la)*math.cos(dec)*math.cos(r(ha)); z=math.acos(max(-1,min(1,cz))); el=90-D(z)
    az=(D(math.atan2(math.sin(r(ha)),math.cos(r(ha))*math.sin(la)-math.tan(dec)*math.cos(la)))+180)%360
    if el>85: R=0
    elif el>5: R=58.1/math.tan(r(el))-0.07/math.tan(r(el))**3+0.000086/math.tan(r(el))**5
    elif el>-0.575: R=1735+el*(-518.2+el*(103.4+el*(-12.79+el*0.711)))
    else: R=-20.774/math.tan(r(el))
    return az,el,el+R/3600
if __name__=='__main__':
    lat,lon=25.7861,-80.1299
    for day,off,nm in ((dt.date(2026,12,21),5,'EST'),(dt.date(2026,12,24),5,'EST'),(dt.date(2026,6,21),4,'EDT'),(dt.date(2026,3,20),4,'EDT')):
        t=dt.datetime(day.year,day.month,day.day,20,0)+dt.timedelta(hours=0); lo=t; hi=t+dt.timedelta(hours=6)
        def cross(target,geom=True):
            a,b=lo,hi
            for _ in range(50):
                m=a+(b-a)/2
                if sun(m,lat,lon)[1 if geom else 2]>target: a=m
                else: b=m
            return a
        ss=cross(-0.833); az,el,ap=sun(ss,lat,lon); print(day,nm,'sunset',(ss-dt.timedelta(hours=off)).strftime('%H:%M:%S'),'azimuth %.1f geometric elevation %.2f'%(az,el))
        for q in (30,20,15,10,6,4,2,0,-2,-4,-6,-12): 
            x=cross(q); print('   el %5.1f  %s  az %.1f  (%+.0f min)'%(q,(x-dt.timedelta(hours=off)).strftime('%H:%M'),sun(x,lat,lon)[0],(x-ss).total_seconds()/60))
