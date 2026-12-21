"""Compare reported ISM pivots with the C++ generators and with PIE in the same plot."""
from pathlib import Path
from collections import Counter
import csv,math
from contacts import records,ev
cams=['A05','A2','A8','Leaf','Shade','R01','Near0','Near3']
anchor=(-6243.3,-9190.8,561.)
def table(name,header,rows):
 with (ev/name).open('w') as f:
    w=csv.writer(f);w.writerow(header);w.writerows(rows)
rows=[]
for line in (ev.parent/'Trial/Saved/VisualPilot/markers.txt').read_text().splitlines():
 n,*arr=line.split()
 x,y,z,pitch,yaw=map(float,arr)
 rows.append([n,round(x,4),round(y,4),round(z,4),round(pitch,6),round((yaw+180)%360-180,6),0,84,round(math.dist(anchor,(x,y,z))*.01,6)])
table('poses.csv','camera,x_cm,y_cm,z_cm,pitch_deg,yaw_deg,roll_deg,hfov,dist_to_bamboo_m'.split(','),rows)
samples=Counter()
for row in csv.reader((ev/'sites.csv').open()):
 k,x,y,z,*_=row
 if -66<=float(x)<=-54 and -97<=float(y)<=-85:
    samples[(k,round(float(x)*10),round(float(y)*10))]+=1
def keys(rows):return Counter((k,round(x*.1),round(y*.1)) for k,i,x,y,*_ in rows)
def compare(source,obs):
 return sum((source&obs).values()),sum((source-obs).values()),sum((obs-source).values())
from collections import defaultdict
expected=defaultdict(list)
for k,x,y,z,*rest in csv.reader((ev/'sites.csv').open()):
 if -66<=float(x)<=-54 and -97<=float(y)<=-85:
    expected[k].append((float(x)*100,float(y)*100,float(z)*100))
allrows=[]
for cam in cams:
 items=list(records(ev/'still.log',cam+'_Lit'))
 if not items:continue
 pie=list(records(ev/'pie.log',cam+'_Lit'))
 print(cam,'(matched,missing,extra) xy 10cm species',compare(samples,keys(items)),'PIE',compare(keys(pie),keys(items)) if pie else 'n/a')
 def physical(seq):return Counter((k,x,y,z,angle,s) for k,i,x,y,z,angle,s in seq)
 if pie:print('PIE exact logged pose+scale',compare(physical(pie),physical(items)))
 entry=list(records(ev/'entryProbe.log',cam+'_Lit'))
 print('Entry exact logged pose+scale',compare(physical(entry),physical(items)))
 assert physical(entry)==physical(items) and len(items)==1355
 if pie:assert physical(pie)==physical(items)
 points={k:list(v) for k,v in expected.items()}
 error=[]
 for k,_,x,y,z,_,_ in items:
    dist=lambda q: math.dist((x,y,z),q)
    matched=min(points[k],key=dist)
    error.append(dist(matched))
    points[k].remove(matched)
 print('C++ unique nearest xyz max error cm',max(error),'remaining',sum(map(len,points.values())))
 if cam=='A2':print('species',Counter(r[0] for r in items))
 for k,i,x,y,z,a,s in items:
    c,n=i.split('#')
    allrows.append([cam,c,n,k,x,y,z,round(math.degrees(a),4),s])
table('instances.csv','camera,component,index,key,x_cm,y_cm,z_cm,yaw_deg,scale'.split(','),allrows)
for f in ['still','pie','entryProbe']:
 text=(ev/(f+'.log')).read_text(errors='replace').splitlines()
 lines=[s.split('LogTemp: Display: A0 ')[1] for s in text if 'LogTemp: Display: A0 ' in s and 'A0 instance ' not in s]
 (ev/(f+'-details.txt')).write_text('\n'.join(lines)+'\n')
