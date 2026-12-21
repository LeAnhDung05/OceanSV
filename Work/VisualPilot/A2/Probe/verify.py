"""Check captured camera, rendering, runtime inventory and texture evidence without touching source files."""
from pathlib import Path
from collections import Counter
import csv, re, sys
from PIL import Image
from contacts import records,ev,base
def inv(group,scene):
    return Counter((k,*nums) for k,_,*nums in records(ev/(group+'.log'),scene))
def log(group):return (ev/(group+'.log')).read_text(errors='replace')
def unique(txt):return sorted(set(txt))
def cameras(group):
    shot={}
    last=None
    for ln in log(group).splitlines():
        if 'A0 render ' in ln:last=ln.split('A0 render ')[-1].split(' buffer=')[0]
        if 'A0 shot ' in ln:
            key,meta=ln.split('A0 shot ')[-1].split(' ',1)
            assert key not in shot and last is not None,(group,key)
            shot[key]=(meta,last)
            last=None
    return shot
def photos(group,strict=True):
    steps=(ev/group/'plan.txt').read_text().splitlines()
    shots=cameras(group)
    assert len(shots)==len(steps),(group,len(shots),len(steps))
    for row in steps:
        v=row.split()
        k=v[0]+'_'+v[-1]
        pose,render=shots[k]
        assert 'waiting=0' in pose,(group,k,pose)
        with Image.open(ev/group/(k+'.png')) as im:
            im.verify()
            if strict:assert im.size==(1280,720)
        if strict:
            assert 'X=1280 Y=720 internal=X=960 Y=540' in render,(group,k,render)
            if v[-1] in ('Game','Lit','Regen','LightingOnly'):assert 'AA=4' in render,(group,k,render)
            if v[-1]=='Game':assert 'min=0.420 max=1.250' in render,(group,k,render)
            else:assert 'min=0.800 max=0.800' in render,(group,k,render)
        if k in prior and strict:assert shots[k]==prior[k],(group,k,shots[k],prior[k])
    print(group,len(shots),'verified PNGs, same metadata',len(shots.keys() & prior.keys()) if strict else 'secondary viewport',flush=True)
    return shots
def inventory(group):
    path=ev/(group+'.log')
    seen=set()
    index={}
    for line in path.open():
        if 'A0 instance ' not in line:continue
        view,comp,k,id,*v=line.split('A0 instance ')[1].split()
        index.setdefault(view,Counter())[(k[3:],*v)]+=1
    assert index
    ref=index['A2_Lit']
    assert max(ref.values())==1
    assert all(q==ref for q in index.values()),[(n,sum((ref-q).values()),sum((q-ref).values())) for n,q in index.items()]
    print(group,len(index),'identical captures',sum(ref.values()),'unique transforms including mesh, XYZ, yaw, scale')
    if group in ('entry','pie','B3','B4','seed'):
        assert 'Near3_Regen' in index
        control=inv('B4','A2_Lit')
        match=inv(group,'Near3_Regen')
        if group!='seed':assert match==control,(group,len(match-control))
        else:assert match!=control
        print(group,'difference from B4 added / removed',sum((match-control).values()),sum((control-match).values()))
    if group in ('B4','B3','A0','B2','seed','entry','pie'):
        with (ev/('instances-'+group+'.csv')).open('w') as f:
            w=csv.writer(f)
            w.writerow(['mesh','x_cm','y_cm','z_cm','yaw_degrees','scale'])
            w.writerows(sorted(ref))
    print('mesh counts',dict(sorted(Counter(r[0] for r in ref if r[0].endswith('_N1')).items())))
    return ref
def texture(group):
    text=log(group)
    assert not re.search('A2 missing|A0 invalid target|Failed to compile Material .*_N1',text)
    found=re.findall(r'A0 tex (M_\S+_N1) /Game/OceanMaterials/(T_N1_\w+)\.\w+ (\d+x\d+) sRGB=(\d) compression=(\d+) resident=(\d+)/(\d+)',text)
    names=set(item[1] for item in found)
    assert len(names)==22,(group,len(names))
    for m,name,size,rgb,c,loaded,total in found:
        assert size=='2048x2048' and (rgb,c)==dict(diff=('1','0'),nor=('0','1'),mask=('0','2'))[name.split('_')[-1]]
    print(group,len(names),'maps, resident mips',unique([r[-2]+'/'+r[-1] for r in found]))
    if group=='B4':
        with (ev/'texture-bindings.csv').open('w') as f:
            w=csv.writer(f)
            w.writerow(['material','texture','size','sRGB','compression','resident','total'])
            w.writerows(unique(found))
    assert 'section=1 vertices=1369 triangles=2592 outside=15840' in text
if __name__=='__main__':
    prior=cameras('A0')
    groups=sys.argv[1:] or 'A0 B1 B2 B3 B4 clay0 clay1 leafGrey seed entry pie lumen wind'.split()
    for label in groups:
        photos(label,label!='pie')
        if label in ('A0','B1','B2','B3','B4','seed','entry','pie'):inventory(label)
        if label in ('B2','B3','B4','seed','entry','pie'):texture(label)
    assert cameras('clay0')==cameras('clay1')
    for label in ('B3','B4'):
        if label not in groups:continue
        a=cameras(label)
        assert a['Near3_Lit']==a['Near3_Regen']
    print('OK',len(groups),'groups')
