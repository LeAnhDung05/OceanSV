"""Read-only verification of the three texture outputs without saving any images."""
from pathlib import Path
import sys,numpy as np
from PIL import Image
from unittest.mock import patch
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Neon4/Source'))
import leaf_maps
seen=set()
def compare(image,path,**kwargs):
    name=path.name.replace('N1_Taro_', 'TropicalLeaf19_')
    seen.add(name)
    with Image.open(root/'Trial/Content/Art/Surfaces'/name) as ref:
        assert ref.mode==image.mode and ref.size==image.size
        d=np.abs(np.asarray(ref,dtype='int16')-np.asarray(image,dtype='int16'))
        print(name,ref.size,ref.mode,'different channel values',np.count_nonzero(d),'of',d.size,'max error',d.max())
with patch.object(Image.Image,'save',compare):
    leaf_maps.build_tropical_leaf()
assert len(seen)==3
