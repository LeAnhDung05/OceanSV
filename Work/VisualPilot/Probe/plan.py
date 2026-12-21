from pathlib import Path
p=Path(__file__).resolve().parent
cams=(p/'cameras.txt').read_text().splitlines()
out=[cams[0]+' Warmup']
for line in cams:
 n=line.split()[0]
 modes=['Game','Lit','BaseColor','WorldNormal','Roughness','LightingOnly','LOD']
 groups={'A05':['SM_Bamboo'],'Leaf':['SM_Taro'],'A2':['SM_FineGrass','SM_ShadeGrass','SM_Sedge','Ground'],'Near3':['SM_MossSlab','SM_Sedge'],'R01':['SM_MossSlab'],'Near0':['SM_MossSlab'],'A8':['Ground']}
 for mode in modes+groups.get(n,[])+['Restored']:
    out.append(line+' '+mode)
(p.parent/'Trial/Saved/VisualPilot/Still/plan.txt').write_text('\n'.join(out)+'\n')
from math import degrees
import subprocess
with (p.parent/'Trial/Saved/VisualPilot/markers.txt').open('w') as f:
 for line in cams:
    n,_,x,y,yaw,pitch,h,*_=line.split()
    z=float(subprocess.check_output([str(p/'sites'),x,y]))+float(h)
    print(n,float(x)*100,float(y)*100,z*100,degrees(float(pitch)),degrees(float(yaw)),file=f)
