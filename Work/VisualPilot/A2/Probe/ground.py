"""Evaluate ground on the actual 1/3m triangle grid, including lateral root and litter offsets.
Scenery.cpp Mesh::cell uses A-C diagonal, islands[0] integer coordinates."""
from contacts import levels,ev,base,world,records,verts
import csv,numpy as np
unit=100./3.
ix,iy=np.meshgrid(np.arange(-210,-150),np.arange(-303,-240))
grid=levels(np.stack((ix.ravel(),iy.ravel()),1)*unit)[:,0].reshape(ix.shape)
def terrain(xy):
    xy=np.array(xy)[:,:2]/unit
    cell=np.floor(xy).astype(int)
    x,y=(cell-[ix.min(),iy.min()]).T
    assert x.min()>=0 and y.min()>=0
    dx,dy=(xy-cell).T
    a,b,c,d=grid[y,x],grid[y,x+1],grid[y+1,x+1],grid[y+1,x]
    return a*(1-np.maximum(dx,dy))+np.minimum(dx,dy)*c+np.maximum(dx-dy,0)*b+np.maximum(dy-dx,0)*d
def slope(p):
    x,y=p
    u,v,w,t=levels([[x+15,y],[x-15,y],[x,y+15],[x,y-15]])[:,0]
    n=np.array([(v-u)/30,(t-w)/30,1])
    n/=np.linalg.norm(n)
    z=np.array([0,0,1])
    a,b,c=np.cross(z,n)
    k=np.array([[0,-c,b],[c,0,-a],[-b,a,0]])
    return np.eye(3)+k+k@k/(1+n[2])
for group in ['B2','B4','seed']:
    rows=list(records(ev/(group+'.log'),'A2_Lit'))
    data=[]
    for row in rows:
        if row[0] not in ['Bamboo_N1','DryLeaves3D_N1','MossSlab_N1']:continue
        mesh,f=world(row)
        if row[0]=='Bamboo_N1':
            v=verts[row[0]][0]
            starts=np.flatnonzero((v[:,8]==7)&np.isclose(v[:,7],-.95)&(v[:,6]==0))
            for k in starts:
                for kind,off in [('bottom',0),('ridge1',85),('ridge2',170)]:
                    pts=mesh[k+off:k+off+16]
                    dh=pts[:,2]-terrain(pts)
                    data.append([row[1],k,kind,dh.min(),dh.max()])
            tips=np.where((v[:,8]==2)&(v[:,2]<-24))[0]
            for tip in np.split(tips,np.where(np.diff(tips)>1)[0]+1):
                pts=mesh[tip[-8:-1]]
                dh=pts[:,2]-terrain(pts)
                data.append([row[1],tip[0],'root_tip',dh.min(),dh.max()])
        elif row[0]=='DryLeaves3D_N1':
            origin=np.array(row[2:5])
            # Logged FRotator yaw includes tilt. Recover FQuat::FindBetweenNormals x local XY rotation.
            mat=slope(origin[:2])
            xy=np.linalg.solve(mat[:2,:2],np.array([np.cos(row[5]),np.sin(row[5])]))
            m,_=world((*row[:5],np.arctan2(xy[1],xy[0]),row[6]))
            pts=(m-origin)@mat.T+origin
            dz=pts[:,2]-terrain(pts)
            # 26 curled leaves (17 verts each = 442), 7 twigs (32 verts each = 224), 7 pebbles (42 verts each = 294)
            v_uv=verts[row[0]][0][:,7]
            if len(dz)==26*17:
                for j,leaf in enumerate(dz.reshape(26,17)):data.append([row[1],j,'leaf',leaf.min(),leaf.max()])
            else:
                off=0
                for j in range(26):
                    seg=dz[off:off+17]; off+=17
                    data.append([row[1],j,'leaf',seg.min(),seg.max()])
                for j in range(7):
                    seg=dz[off:off+32]; off+=32
                    data.append([row[1],j,'twig',seg.min(),seg.max()])
                for j in range(7):
                    seg=dz[off:off+42]; off+=42
                    data.append([row[1],j,'pebble',seg.min(),seg.max()])
        else:
            for j,t in enumerate(np.array_split(f,3)):
                pts=mesh[np.unique(t)]
                dz=pts[:,2]-terrain(pts)
                data.append([row[1],j,'slab',dz.min(),dz.max()])
    with (ev/f'ground-{group}.csv').open('w') as out:
        writer=csv.writer(out)
        writer.writerow(['instance','sample','kind','min_cm','max_cm'])
        writer.writerows(data)
    for kind in sorted(set(d[2] for d in data)):
        a=np.array([r[-2:] for r in data if r[2]==kind])
        print(group,kind,len(a),'min',a.min().round(3),'max',a.max().round(3),'max of minima',a[:,0].max().round(3),'fully >1 cm',sum(a[:,0]>1.),'fully below',sum(a[:,1]<0))
