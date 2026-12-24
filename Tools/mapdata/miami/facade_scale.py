# the first table used the city polygon widths (12.3 and 12.2 m); the 2021 scan gives 12.55 m for 1424 and 12.5 m for 1430
import csv,os
p='../derived/block1400_facade_elements.csv'; mark='facade_scaled.txt'
if os.path.exists(mark): raise SystemExit('already scaled')
R=list(csv.reader(open(p))); k={'1424':12.55/12.3,'1430':12.5/12.2}
for r in R[1:]:
    if r[0] in k: r[2]=f'{float(r[2])*k[r[0]]:.2f}'; r[3]=f'{float(r[3])*k[r[0]]:.2f}'
csv.writer(open(p,'w',newline='')).writerows(R); open(mark,'w').write('done'); print(len(R)-1,'rows')
