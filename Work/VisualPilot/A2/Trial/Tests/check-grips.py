"""Check the baked camera-space skin against each prop's analytical grip in centimetres."""
import struct
import sys
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Tools/Visuals'))
from survivor import Shape, X,Y,Z, contact, grip_space, pose, transform
from survivor import basis,read_hand
from geometry import LIBRARY

def digit_masks():
    # Reconstruct the association with the source skeleton for the baked skin.
    pos,_,bones,weights,faces=read_hand()
    _,first,inv=np.unique(np.round(pos,3),axis=0,return_index=True,return_inverse=True)
    f=inv.reshape(-1)[faces]
    edges=np.unique(np.sort(np.vstack([f[:,[k,(k+1)%3]] for k in range(3)]),axis=1),axis=0)
    def region(lo,hi):
        w=(weights*((bones>=lo)&(bones<=hi))).sum(1)[first]
        return np.r_[w,w[edges].mean(1)]>.75
    return region(2,4),region(6,9)

thumb,index=digit_masks()

models={}
with LIBRARY.open('rb') as data:
    magic,count=struct.unpack('<4sI',data.read(8))
    assert magic==b'OSM2'
    for i in range(count):
        key,nv,ni=struct.unpack('<24sII',data.read(32))
        verts=np.frombuffer(data.read(nv*52),'<f4').reshape(-1,13)
        indices=np.frombuffer(data.read(ni*4),'<u4').reshape(-1,3)
        models[key.rstrip(b'\0').decode()]=(verts,indices)

for item,key in [('Axe','Grip'),('Hammer','Mallet'),('Cooked','Skewer'),('Spear','Thrust'),('Coconut','Hold')]:
    v,f=models[key]
    paired=item in ('Coconut','Spear')
    # Paired meshes have two disconnected islands of hand/forearm geometry.
    split=len(models['Grip'][0])
    assert len(v)==split+(len(models['Left'][0]) if paired else 0)
    _,_,joints=pose(item)
    for left in range(1+int(paired)):
        c,axis,r=grip_space(item)
        probe=Shape()
        for xyz in [c,c+X,c+Y,c+Z]: probe.v(xyz,[0,0,0])
        ft=np.array(transform(probe,item,left).vertices)[:,:3]
        rotation=(ft[1:]-ft[0]).T
        assert np.max(abs(rotation.T@rotation-np.eye(3)))<1e-8
        def local(p): return (p-ft[0])@rotation+c
        # Validate against the prop from the OSM file, not just against the unposed fingers.
        prop=local(models[item][0][:,:3])
        if item=='Coconut':
            on_surface=abs(prop[:,2])<2.5
        else:
            on_surface=abs((prop-c)@axis)<4.5
        assert on_surface.sum()>60
        assert np.percentile(abs(contact(prop[on_surface],item)[0]),90)<.045
        pts=local(v[:,:3])
        tri=pts[f[(f[:,0]>=split)==bool(left)]]
        verts=pts[split:] if left else pts[:split]
        if item in ('Axe','Spear'):
            skin=(verts[:len(thumb)]-c)@basis(axis,X)
            pad=skin[thumb&(skin[:,0]>-.7)]
            delta=pad[:,None,:]-skin[index][None,:,:]
            # Opposing surfaces may touch but should not pass through one
            # another. Distances are measured in the handle's local frame.
            near=(delta[:,:,0]**2+delta[:,:,2]**2)<.14**2
            assert near.any() and delta[:,:,1][near].max()<.01
            assert np.linalg.norm(delta,axis=2).min()<.14
        samples=np.vstack((verts,tri.mean(1),((tri+np.roll(tri,1,axis=1))*.5).reshape(-1,3)))
        gap=contact(samples,item)[0]
        distances=contact(verts,item)[0]
        contacts=(distances<.05).sum()
        # A cylinder is held with four pads and the thumb over the index.
        # The wider fruit is cradled directly by all five digits.
        for tip in ((4,9,14,19,24) if item=='Coconut' else (9,14,19,24)):
            patch=np.linalg.norm(verts-joints[tip],axis=1)<1.
            assert patch.any() and distances[patch].min()<.065, (item,left,tip)
        if item in ('Axe','Spear'):
            # The proximal bend of each finger should wrap the wood as
            # well as its fingertip. Check both hands of the spear.
            for knuckle in (7,12,17,22):
                around=np.linalg.norm(verts-joints[knuckle],axis=1)<1.09
                assert around.any() and distances[around].min()<.070, (item,left,knuckle)
            assert contacts>650
        assert gap.min()>-.0201 and contacts>400, (item,left,gap.min(),contacts)
        print(f"PASS {item:7} {'left ' if left else 'right'} {contacts} near-contact vertices, deepest sampled overlap {max(0.,-10*gap.min()):.3f} mm")
