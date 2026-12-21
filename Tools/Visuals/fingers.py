"""Export the bind pivots and skin weights of the two first-person poses."""
from geometry import ROOT, Shape, np, struct
from survivor import read_hand, pose, hand, transform

def bind(grip, left):
    pos, _, bones, weights, faces = read_hand()
    # Weld and subdivide in exactly the order used for the posed display mesh.
    _, first, inv = np.unique(np.round(pos,3),axis=0,return_index=True,return_inverse=True)
    f=inv.reshape(-1)[faces]
    edges=np.unique(np.sort(np.vstack([f[:,[j,(j+1)%3]] for j in range(3)]),axis=1),axis=0)
    skin,_,joints=pose(grip)
    mapping=np.zeros(25,dtype=int)
    pivots=Shape()
    for finger,start in enumerate([1,6,11,16,21]):
        for joint in range(3):
            mapping[start+joint]=1+finger*3+joint
            pivots.v(joints[start+joint],[0,0,0])
        mapping[start+3]=3+finger*3
    transform(pivots,grip,left)
    centers=np.array(pivots.vertices)[:,:3]
    raw=hand(grip,left)
    w=np.zeros((len(raw.vertices),16))
    rows=np.arange(len(first))[:,None]
    np.add.at(w,(rows,mapping[bones[first]]),weights[first])
    w[len(first):len(skin)]=w[edges].mean(1)
    for digit in range(5):
        a=len(skin)+digit*108
        w[a:a+108,3+digit*3]=1.
    w[len(skin)+540:,0]=1.
    points=np.array(raw.vertices)[:,:3]
    faces=np.array(raw.indices)
    a,b,c=points[faces].transpose(1,0,2)
    used=np.unique(faces[np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-8])
    w=w[used]
    ids=np.argsort(-w,axis=1)[:,:4]
    values=np.take_along_axis(w,ids,axis=1)
    values/=values.sum(axis=1)[:,None]
    assert np.all(np.isfinite(values)) and np.all(w.sum(axis=0)>10)
    print(grip,'left' if left else 'right',len(used),'vertices',np.round(w.sum(axis=0)).astype(int))
    assert len(used)==len(raw.finish()[0])
    pairs=np.empty(len(used),dtype=[('bones','u1',4),('weights','<f4',4)])
    pairs['bones']=ids
    pairs['weights']=values
    return struct.pack('<I',len(used))+centers.astype('<f4').tobytes()+pairs.tobytes()

def write():
    data=b'OSF1'+bind('Axe',False)+bind('Spear',True)
    (ROOT/'Content/Art/Fingers.osf').write_bytes(data)

if __name__=='__main__': write()
