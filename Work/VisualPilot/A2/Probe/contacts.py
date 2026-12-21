"""Rest geometry in centimetres. Compare logged LOD0 transforms and original OSM2,
excluding attached foliage on the old stone. Evaluate movement separately."""
import numpy as np, csv, sys, subprocess, io
from mesh import read,base
from collections import Counter
ev=base/'Evidence'
verts={k:(v,f) for k,v,f in read()}
for k,v,f in read('Saved/N1/Pilot.osm'):
    if k not in verts or not np.array_equal(verts[k][0],v) or not np.array_equal(verts[k][1],f):
        verts[k+'_N1']=v,f
assert sum(k.endswith('_N1') for k in verts)==8

def levels(points):
    raw=''.join(f'{x:.8f} {y:.8f}\n' for x,y in np.asarray(points)[:,:2])
    return np.loadtxt(io.StringIO(subprocess.check_output([str(base/'Probe/levels')],input=raw,text=True)),ndmin=2)

def world(row):
    k,idx,x,y,z,yaw,s=row
    v,f=verts[k]
    c,d=np.cos(yaw),np.sin(yaw)
    pts=(v[:,:3] @ np.array([[c,d,0],[-d,c,0],[0,0,1]]))*s+[x,y,z]
    return pts,f

def records(path,cam):
    for line in path.open():
        if 'A0 instance '+cam+' ' in line:
            comp,k,idx,*a=line.split('A0 instance '+cam+' ')[1].split()
            x,y,z,yaw,s=map(float,a)
            yield k[3:],comp+'#'+idx,x,y,z,np.deg2rad(yaw),s

def intersections(points,faces,tri):
    # Strict Moller-Trumbore. Broad phase in edge batches, then only test overlapping boxes.
    edges=np.unique(np.sort(np.vstack((faces[:,[0,1]],faces[:,[1,2]],faces[:,[2,0]])),axis=1),axis=0)
    p,q=points[edges].transpose(1,0,2)
    lo,hi=tri.min(1),tri.max(1)
    low,high=np.minimum(p,q),np.maximum(p,q)
    valid=np.flatnonzero((high>=lo.min(0)).all(1)&(low<=hi.max(0)).all(1))
    dot=lambda x,y:np.einsum('ij,ij->i',x,y)
    for c in range(0,len(valid),64):
        ids=valid[c:c+64]
        overlap=(low[ids,0,None]<=hi[:,0])&(high[ids,0,None]>=lo[:,0])
        for dim in (1,2):
            overlap&=(low[ids,dim,None]<=hi[:,dim])&(high[ids,dim,None]>=lo[:,dim])
        i,j=np.where(overlap)
        if not len(i):continue
        i=ids[i]
        t0,t1,t2=tri[j].transpose(1,0,2)
        a,b=t1-t0,t2-t0
        d=q[i]-p[i]
        h=np.cross(d,b)
        det=dot(a,h)
        div=np.where(np.abs(det)>1e-8,det,np.nan)
        u=dot(p[i]-t0,h)/div
        r=np.cross(p[i]-t0,a)
        v=dot(d,r)/div
        t=dot(b,r)/div
        hits=(u>0)&(v>0)&(u+v<1)&(t>0)&(t<1)
        if hits.any():yield p[i[hits]]+t[hits,None]*d[hits]

def closest_hit(rock,plant):
    v,f=world(rock)
    q=verts[rock[0]][0][f[:,0],8]==8
    w,j=world(plant)
    if (v.min(0)>w.max(0)).any() or (w.min(0)>v.max(0)).any():return
    hits=list(intersections(w,j,v[f[q]]))
    if hits:
        pts=np.vstack(hits)
        return pts[pts[:,2].argmax()]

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
    return np.array(side(pts)+side(pts[::-1]))

def dist(p,poly):
    edge=np.roll(poly,-1,axis=0)-poly
    a=p[:,None,:]-poly
    inside=(edge[:,0]*a[:,:,1]>=edge[:,1]*a[:,:,0]).all(1)
    t=np.clip((a*edge).sum(-1)/(edge**2).sum(-1),0.,1.)
    d=np.linalg.norm(a-t[:,:,None]*edge,axis=-1).min(1)
    return np.where(inside,-d,d)

def audit(stage):
    rows=list(records(ev/(stage+'.log'),'A2_Lit'))
    assert rows
    rocks=[r for r in rows if r[0].split('_')[0]=='MossSlab']
    grass=[r for r in rows if r[0].split('_')[0] in ('Sedge','ShadeGrass','FineGrass','Grass','GrassA','GrassB','GrassC')]
    other=[r for r in rows if r[0].split('_')[0] in ('Fern','WildFern','WildFernB','WildFernC','SunDaisy','WoodSorrel','BambooMat','Litter','Taro','GingerSpray','BirdFern','TreeFern','Laurel','HillCrown','Banana','Bamboo','FanPalm','Palm1','Windfall','YoungBamboo','WildPandanus')]
    print(stage,len(rows),'pivots',len(rocks),'MossSlab',len(grass),'grass')
    where=np.asarray([r[2:4] for r in grass])
    heights,paths,bank=levels(where).T
    print('min terrain cm / track m / bank m',heights.min(),paths.min(),bank.min())
    if stage not in ('A0','B1'):
        hero=[g for g in grass if g[0].endswith('_N1')]
        xy=np.array([g[2:4] for g in hero])
        radius={k:np.linalg.norm(v[:,:2],axis=1).max() for k,(v,f) in verts.items() if k.endswith('_N1')}
        margin=np.array([(radius[g[0]]+4.95)*g[6] for g in hero])
        ds=[]
        for r in rocks:
            v,f=world(r)
            for faces in np.array_split(f,3):ds.append(dist(xy,hull(v[np.unique(faces),:2])))
        gap=np.min(ds,axis=0)-margin
        print('N1 grass',len(hero),'min swept clearance cm',round(gap.min(),4),'nonpositive',sum(gap<=0))
    pairs=[]
    for r in rocks:
        for g in grass+other:
            if np.hypot(g[2]-r[2],g[3]-r[3])>65*r[6]+(65 if g in grass else 305)*g[6]:continue
            hit=closest_hit(r,g)
            if hit is not None:pairs.append([r[1],g[1],g[0],int(g in grass),*hit])
    if pairs:
        for row,z in zip(pairs,levels([e[4:] for e in pairs])[:,0]):row.append(row[-1]-z)
    with (ev/f'hits-{stage}.csv').open('w') as out:
        writer=csv.writer(out)
        writer.writerow(['rock','plant','species','grass','x_cm','y_cm','z_cm','above_analytic_terrain_cm'])
        writer.writerows(pairs)
    for t in (1,0):
        hits=[e for e in pairs if e[3]==t]
        pos=[e for e in hits if e[-1]>1.]
        print('grass' if t else 'other','pairs',len(hits),'above 1 cm',len(pos),'distinct rocks',len(set(h[0] for h in pos)),Counter(h[2] for h in pos),flush=True)
if __name__=='__main__':
    for label in sys.argv[1:]:audit(label)
