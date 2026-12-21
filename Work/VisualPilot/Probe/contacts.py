"""Resolve physical crossings of authored grass edges and stone triangles at rest.
No wind, player WPO, fragment opacity, LOD reduction or screen visibility assumed.
"""
import numpy as np, csv, sys
from mesh import read,base
from collections import Counter
ev=base/'Evidence'
verts={k:(v,f) for k,v,f in read()}
def world(row):
    k,idx,x,y,z,yaw,s=row
    v,f=verts[k]
    c,d=np.cos(yaw),np.sin(yaw)
    pts=(v[:,:3] @ np.array([[c,d,0],[-d,c,0],[0,0,1]]))*s+[x,y,z]
    return pts,f
def closest_hit(rock,plant):
    # Test strict segment interiors against stone faces, retaining highest crossing.
    v,f=world(rock)
    q=verts[rock[0]][0][f[:,0],8]==8
    tri=v[f[q]]
    t0,t1,t2=tri.transpose(1,0,2)
    a,b=t1-t0,t2-t0
    w,j=world(plant)
    edges=np.unique(np.sort(np.vstack((j[:,[0,1]],j[:,[1,2]],j[:,[2,0]])),axis=1),axis=0)
    p,p2=w[edges].transpose(1,0,2)
    d=p2-p
    mask=(np.maximum(p,p2) >= v.min(0)).all(1) & (np.minimum(p,p2)<=v.max(0)).all(1)
    if not mask.any():return
    p,d=p[mask,None,:],d[mask,None,:]
    h=np.cross(d,b)
    dot=lambda x,y:np.einsum('...i,...i->...',x,y)
    det=dot(a,h)
    div=np.where(np.abs(det)>1e-8,det,np.nan)
    u=dot(p-t0,h)/div
    r=np.cross(p-t0,a)
    v=dot(d,r)/div
    t=dot(b,r)/div
    hits=(u>0)&(v>0)&(u+v<1)&(t>0)&(t<1)
    if hits.any():
        i,l=np.where(hits)
        points=p[i,0]+t[i,l,None]*d[i,0]
        return points[points[:,2].argmax()]
def records(path,cam):
    for line in path.open():
        if 'A0 instance '+cam+' ' in line:
            comp,k,idx,*a=line.split('A0 instance '+cam+' ')[1].split()
            x,y,z,yaw,s=map(float,a)
            yield k[3:],comp+'#'+idx,x,y,z,np.deg2rad(yaw),s
def audit(path,cam):
    rows=list(records(path,cam))
    assert rows
    rocks=[r for r in rows if r[0]=='MossSlab']
    grass=[r for r in rows if r[0] in ('Sedge','ShadeGrass','FineGrass','Grass','GrassA','GrassB','GrassC')]
    print(cam,len(rows),'pivots',len(rocks),'MossSlab',len(grass),'grass')
    print(Counter(r[0] for r in rows))
    import subprocess
    with (ev/'contacts.csv').open('w') as out:
        writer=csv.writer(out)
        writer.writerow(['rock','grass','species','x_cm','y_cm','z_cm','above_analytic_terrain_cm'])
        for r in rocks:
            for g in grass:
                if np.hypot(g[2]-r[2],g[3]-r[3])>60*r[6]+70*g[6]:continue
                hit=closest_hit(r,g)
                if hit is None:continue
                x,y,z=hit
                h=float(subprocess.check_output([str(base/'Probe/sites'),str(x/100),str(y/100)]))*100
                writer.writerow([r[1],g[1],g[0],*map(lambda k:round(k,3),[x,y,z,z-h])])
    hits=list(csv.DictReader((ev/'contacts.csv').open()))
    positive=[h for h in hits if float(h['above_analytic_terrain_cm'])>1.]
    print('pairs',len(hits),'above 1 cm',len(positive),'distinct rocks',len(set(h['rock'] for h in positive)),Counter(h['species'] for h in positive))
if __name__=='__main__':audit(ev/sys.argv[1],'A2_Lit')
