"""Check the handoff sources against the trial's OSM2 vertices and faces, without export."""
from mesh import read,base
import sys, json, numpy as np
src=base/'Neon4/Source'
sys.path.insert(0,str(src))
import geometry,highlands,rainforest,valley,montane,jungle,woodland
states=json.loads((src/'states.json').read_text())
objects={'Bamboo':highlands.bamboo,'Taro':rainforest.taro,'Grass':jungle.tuft,'Sedge':lambda:valley.sedge(0),'ShadeGrass':lambda:valley.sedge(1),'FineGrass':montane.meadow,'MossSlab':woodland.slab}
checked=0
for key,vertices,faces in read():
    if key not in objects:continue
    def build():
        if key in states:
            v,seq,other=states[key]
            geometry.rng.setstate((v,tuple(seq),other))
        return objects[key]().finish()
    v,f=build()
    u,t=build()
    assert np.array_equal(v,u) and np.array_equal(f,t),key+' unstable'
    assert v.shape[1]==13 and np.isfinite(v).all() and f.max()<len(v)
    print(key,'same_as_A0',np.array_equal(v,vertices) and np.array_equal(f,faces),'verts',len(v),'tris',len(f),'radiusXY_cm',round(float(np.linalg.norm(v[:,:2],axis=1).max()),3),'kinds',np.unique(v[:,8]).astype(int).tolist())
    checked+=1
assert checked==len(objects)
