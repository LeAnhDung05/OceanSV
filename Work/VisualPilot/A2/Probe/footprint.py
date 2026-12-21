"""Extract a conservative footprint for each of the three interlocking rock pieces."""
from pathlib import Path
import json,sys, numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'Neon4/Source'))
import woodland
v,f=woodland.slab().finish()
def hull(p):
    def side(points):
        h=[]
        for q in points:
            while len(h)>=2:
                a,b=h[-2:]
                if (b[0]-a[0])*(q[1]-a[1])>(b[1]-a[1])*(q[0]-a[0]):break
                h.pop()
            h.append(q)
        return h[:-1]
    pts=sorted(set(map(tuple,p)))
    return side(pts)+side(pts[::-1])
with (root/'Trial/Source/OceanSurvival/Visuals/PilotGeometry.inl').open('w') as out:
    print('// Local centimetres. Generated from slab geometry and the N1 contact table by footprint.py.',file=out)
    assert f.shape==(3840,3)
    for i,part in enumerate(np.array_split(f,3)):
        poly=hull(v[np.unique(part),:2])
        print('constexpr V Stone%d[]={'%i+','.join('{%.5f,%.5f}'%p for p in poly)+'};',file=out)
    print('struct StemFoot { V Center; double Radius,First,Second; };\nconstexpr StemFoot Roots[]={',file=out)
    for r in json.loads((root.parent/'Neon4/Source/bamboo_contacts.json').read_text()):
        print('    {{%s,%s},%s,%s,%s},'%(*r['ground_center_cm'][:2],r['flared_radius_at_ground_cm'],r['first_node_z_cm'],r['second_node_z_cm']),file=out)
    print('};',file=out)
