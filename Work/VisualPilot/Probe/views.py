from pathlib import Path
from math import *
from subprocess import check_output
root=Path(__file__).resolve().parents[1]
def terrain(x,y):return float(check_output([str(root/'Probe/sites'),str(x),str(y)]))
def line(name,point,d,angle,dz):
 u,v,w=point
 r=sqrt(d*d-dz*dz)
 x,y=u+r*cos(angle),v+r*sin(angle)
 z=w+dz
 print(f'{name} 105 {x:.6f} {y:.6f} {angle-pi:.7f} {-asin(dz/d):.7f} {z-terrain(x,y):.6f} 84 0 0')
stem=(-62.433,-91.908,5.61)
line('A05',stem,.5,.34,.307)
line('A2',stem,2,.32,.86)
line('A8',stem,8,.18,.10)
line('Leaf',(-62.240948,-93.055851,5.57),.5,.6,.31)
line('Stone',(-59.726943,-93.657407,4.76),2,1.12,1.23)
line('Side',(-59.726943,-93.657407,4.76),1.1,.02,.71)
line('Shade',(-61.327292,-87.301107,5.43),2,-1.21,1.13)
for i,(x,y,z) in enumerate([(-56.872156,-88.453094,4.35),(-62.024926,-87.992062,5.38),(-64.645012,-91.560715,5.73),(-59.726943,-93.657407,4.76)]):
 for j,theta in enumerate(((-1.4,-1.96,-.86) if i<2 else (1.58,2.45,.7))):
    line('R%d%d'%(i,j),(x,y,z),2,theta,1.4)
 line('Near%d'%i,(x,y,z),.68,-1.4 if i<2 else 1.5,.53)
