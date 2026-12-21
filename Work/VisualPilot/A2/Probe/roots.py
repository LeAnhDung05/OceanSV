"""Sample LOD0 rings and tips from the delivered, exported bamboo, in world cm."""
from contacts import world,verts,records,levels,ev
import numpy as np, csv, sys
def audit(stage):
    rows=[r for r in records(ev/(stage+'.log'),'A2_Lit') if r[0]=='Bamboo_N1']
    assert len(rows)==5
    v=verts['Bamboo_N1'][0]
    start=np.flatnonzero((v[:,8]==7)&np.isclose(v[:,7],-.95)&(v[:,6]==0))
    q=np.where((v[:,8]==2)&(v[:,2]<-24))[0]
    tips=[a[-8:-1] for a in np.split(q,np.where(np.diff(q)>1)[0]+1)]
    assert len(start)==8 and len(tips)==12
    data=[]
    for r in rows:
        m,_=world(r)
        for i,k in enumerate(start):
            assert v[k+85,7]==0 and v[k+170,7]==1
            base=m[k:k+16]
            ring=m[k+85:k+101]
            second=m[k+170:k+186]
            root=np.array([m[t].mean(0) for t in tips if k<t[0]<(start[i+1] if i<7 else len(v))])
            pts=np.vstack([base,ring,second,ring.mean(0),second.mean(0)]+([root] if len(root) else []))
            dz=pts[:,2]-levels(pts)[:,0]
            data.append([r[1],i,max(dz[:16]),min(dz[16:32]),min(dz[32:48]),dz[48],dz[49],*(dz[50:])])
    with (ev/f'roots-{stage}.csv').open('w') as f:
        w=csv.writer(f)
        w.writerow(['clump','culm','highest_base_cm','lowest_first_cm','lowest_second_cm','centre_first_cm','centre_second_cm','tip1_cm','tip2_cm','tip3_cm'])
        for r in data:w.writerow(r+['']*(10-len(r)))
    a=np.array([r[2:7] for r in data])
    b=[v for r in data for v in r[7:]]
    print(stage,len(data),'culms, highest buried edge',a[:,0].max().round(3),'first ridge min',a[:,1].min().round(3),'centre min/max',a[:,3].min().round(3),a[:,3].max().round(3),'first ridge partly buried',(a[:,1]<0).sum(),'second ridge min',a[:,2].min().round(3),len(b),'tips, highest',round(max(b),3))
if __name__=='__main__':
    for label in sys.argv[1:]:audit(label)
