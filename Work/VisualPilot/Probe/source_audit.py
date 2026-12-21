"""Recreate the OSM library in memory and verify which HLSL bodies ship in the UMaterials."""
from mesh import read,base
import sys,runpy,numpy as np
root=base/'Trial'
tools=root/'Tools/Visuals'
sys.path.insert(0,str(tools))
import geometry, fingers
def verify(shapes):
    for k,v,f in read():
        q,t=shapes[k].finish()
        print('OSM2',k,'equal',np.array_equal(v,q) and np.array_equal(t,f),'verts',len(v),'tris',len(f),'kinds',np.unique(v[:,8]).astype(int).tolist(),'radiusXY_cm',round(float(np.max(np.linalg.norm(v[:,:2],axis=1))),3),'Z_cm',round(float(v[:,2].min()),3),round(float(v[:,2].max()),3))
for n in ['Coast','Tropics','Leaves','LeafShadow','Wind']:
    src=(root/f'Source/OceanSurvivalEditor/Shading/V16/{n}16.hlsl').read_text().strip().encode()
    for k in ('Coast','Tropics','Leaves'):
        asset=(root/f'Content/OceanMaterials/M_{k}16.uasset').read_bytes()
        if src in asset: print('HLSL',n,'bytes',len(src),'exact match in M_'+k+'16.uasset at offset',asset.find(src))
geometry.write_library=verify
fingers.write=lambda:None
runpy.run_path(str(tools/'bake.py'))
