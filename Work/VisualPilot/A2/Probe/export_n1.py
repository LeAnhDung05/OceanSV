"""Export an isolated OSM2 image for the editor import. The original stays untouched."""
from pathlib import Path
import sys,struct,numpy as np,json,shutil
from PIL import Image
from mesh import read,base
src=base.parent/'Neon4'
sys.path.insert(0,str(src/'Source'))
import geometry,highlands,rainforest,valley,montane,jungle,woodland
objects={'Bamboo':highlands.bamboo,'Taro':rainforest.taro,'Grass':jungle.tuft,'Sedge':lambda:valley.sedge(0),'ShadeGrass':lambda:valley.sedge(1),'FineGrass':montane.meadow,'MossSlab':woodland.slab,'DryLeaves3D':woodland.dry_leaves_3d}
orig={k:(v,f) for k,v,f in read()}
dest=base/'Trial/Saved/N1'
dest.mkdir(exist_ok=True)
for k,make in objects.items():
    v,f=make().finish()
    u,t=make().finish()
    assert np.isfinite(v).all() and np.array_equal(v,u) and np.array_equal(f,t)
    assert np.all(np.abs(np.linalg.norm(v[:,3:6],axis=1)-1)<.01)
    assert f.max()<len(v)<100000 and len(f)<200000
    if k in ('Grass','Sedge','FineGrass','ShadeGrass'):
        assert (v[v[:,2]<=0,9]==0).all()
    print(k,len(v),len(f),np.unique(v[:,8]),'radius',np.linalg.norm(v[:,:2],axis=1).max(),'z',v[:,2].min(),v[:,2].max())
    orig[k]=(v,f)
with (dest/'Pilot.osm').open('wb') as out:
    out.write(struct.pack('<4sI',b'OSM2',len(orig)))
    for key,(v,f) in orig.items():
        out.write(struct.pack('<24sII',key.encode(),len(v),f.size))
        out.write(v.tobytes())
        out.write(f.tobytes())
for name in ['Coast16','Leaves16','Tropics16']:
    shutil.copy2(src/f'Source/{name}.hlsl',dest)
files=sorted((src/'Textures').glob('N1_*.png'))
assert len(files)==22
for file in files:
    with Image.open(file) as im:
        im.load()
        assert im.size==(2048,2048) and im.mode==('RGBA' if '_mask' in file.stem else 'RGB')
        print(file.name,im.size,im.mode,im.getextrema())
    shutil.copy2(file,dest)
