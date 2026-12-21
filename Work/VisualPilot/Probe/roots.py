"""Clearance of culm base rings and of exposed root tips relative to terrain() at rest, in cm."""
from contacts import world, verts, records, ev, base
import numpy as np, csv, subprocess
def terrain(x,y):
    return float(subprocess.check_output([str(base/'Probe/sites'),str(x/100),str(y/100)]))*100
def delta(point):
    x,y,z=point
    return z-terrain(x,y)
samples=[terrain(x,y) for x in range(-6600,-5399,100) for y in range(-9700,-8499,100)]
print('plot 13x13 grid, 1 m step, min and max terrain z cm',min(samples),max(samples))
v,_=verts['Bamboo']
starts=np.flatnonzero((v[:,8]==7)&(v[:,2]<-80)&(v[:,6]==0))
assert len(starts)==8
with (ev/'roots.csv').open('w') as out:
    w=csv.writer(out)
    w.writerow(['clump','culm_index','highest_base_clearance_cm','first_node_centre_clearance_cm']+['tip_centre_%d_cm'%j for j in range(4)])
    for row in records(ev/'still.log','A2_Lit'):
        if row[0]!='Bamboo':continue
        mesh,_=world(row)
        for stem,k in enumerate(starts):
            assert np.all(v[k:k+672,8]==7) and np.all(v[k+672:k+732,8]==2)
            tips=mesh[k+672:k+732].reshape(4,3,5,3)[:,-1,:4].mean(axis=1)
            node=mesh[k+16:k+24].mean(axis=0)
            result=[max(map(delta,mesh[k:k+8])),delta(node)]+list(map(delta,tips))
            w.writerow([row[1],stem]+[round(x,3) for x in result])
rows=list(csv.reader((ev/'roots.csv').open()))[1:]
for subset in [rows,[r for r in rows if r[0].endswith('_266#6')]]:
    arr=np.asarray([r[2:] for r in subset],float)
    print(len(subset),'culms, highest bottom point',arr[:,0].max(),'first node range',arr[:,1].min(),arr[:,1].max(),'tip centres above 1 cm',np.count_nonzero(arr[:,2:]>1),'of',arr[:,2:].size,'max',arr[:,2:].max())
