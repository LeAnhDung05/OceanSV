from pathlib import Path
import subprocess,math,sys
home=Path(__file__).resolve().parents[1]
rig={s.split()[0]:s for s in (home/'Probe/cameras.txt').read_text().splitlines()}
def add(n,point,d,angle,dz):
    u,v,w=point
    r=math.sqrt(d*d-dz*dz)
    x,y=u+r*math.cos(angle),v+r*math.sin(angle)
    h=w+dz-float(subprocess.check_output([str(home/'Probe/sites'),str(x),str(y)]))
    rig[n]=f'{n} 105 {x:.6f} {y:.6f} {angle-math.pi:.7f} {-math.asin(dz/d):.7f} {h:.6f} 84 0 0'
for i,a in enumerate([1.57,2.35,.66]):
    add('Rock'+str(i),(-59.726943,-93.657407,4.78),2,a,1.35)
add('Side',(-62.81,-91.92,5.69),.5,1.16,.19)
add('LeafSide',(-62.24,-93.06,5.68),.50,1.62,.10)
add('Out',(-12.,-78.,2.),2,.10,1.28)
rig['Out']='Out 105 -10 -78 1 -.3 1.63 84 0 0'
plan=[]
def shot(cam,*modes):
    for m in modes:plan.append(rig[cam]+' '+m)
kind=sys.argv[1]
shot('A05','Warmup')
if kind in ('smoke','entry','pie','seed'):
    for view in ('A05','A2','Leaf','Near3','A8'):shot(view,'Lit','Game')
    if kind=='seed':
        for n in ['Rock0','Rock1','Rock2']:shot(n,'Game')
    if kind!='smoke':
        shot('Out','Game')
        shot('Near3','Regen')
elif kind in ('clay0','clay1','leafGrey'):
    for n in ('A05','Side','Leaf','LeafSide','Near3','A2'):shot(n,'Lit')
elif kind=='wind':
    for t in [105.,107.,109.]:
        for n in ['Rock0','Rock1','Rock2']:
            other=n+'t'+str(int(t))
            line=rig[n].split()
            line[0]=other
            line[1]=str(t)
            rig[other]=' '.join(line)
            shot(other,'Game')
    shot('Near3','Lit','SM_MossSlab_N1')
    shot('Leaf','Lit','SM_Taro_N1')
elif kind=='lumen':
    for n in ('A2','Near3','A8'):shot(n,'Overview','LumenScene','SurfaceCache','Game')
else:
    for n in list(rig)[:-1]:
        shot(n,'Game','Lit')
        if n in ['A05','Leaf','Near3','A8','A2','Shade'] and kind in ('A0','B2','B4'):
            shot(n,'BaseColor','WorldNormal','Roughness','LightingOnly','LOD')
        elif kind=='B3' and n in ('A05','A2','Leaf','Near3','Shade','A8'):shot(n,'LightingOnly')
    if kind in ('B3','B4'):
        shot('Out','Game')
        shot('Near3','Regen')
(home/'Trial/Saved/VisualPilot/Still/plan.txt').write_text('\n'.join(plan)+'\n')
