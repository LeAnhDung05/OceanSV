"""Mesh authoring helpers. Centimetres, Z up, XY = north/east. No editor dependencies."""
from pathlib import Path
import struct
import numpy as np
from math import sin, cos, pi, tau
from random import Random

ROOT = Path(__file__).resolve().parents[2]
LIBRARY = ROOT/'Content/Art/Island.osm'
rng = Random(93601)
rand = rng.uniform
X,Y,Z = np.eye(3)
ORIGIN = X*0
PAINT,LEAF,WOOD,SKIN,FIBRE,STONE = range(6)
def direction(a):
    return cos(a)*X + sin(a)*Y

def unit(p):
    return p / max(1e-8, np.linalg.norm(p))

def tint(hexcode):
    return (np.array([hexcode>>16,(hexcode>>8)&255,hexcode&255])/255.)**2.2

def rotate(axis,angle):
    x,y,z = unit(axis)
    skew = np.array([[0,-z,y],[z,0,-x],[-y,x,0]])
    return np.eye(3)+sin(angle)*skew+(1-cos(angle))*skew@skew

class Shape:
    def __init__(self):
        self.vertices=[]
        self.indices=[]

    def v(self, p, color, kind=PAINT, uv=(0,0), wind=0):
        self.vertices.append([*p, *uv, kind, wind, *color])
        return len(self.vertices)-1

    def quad(self,a,b,c,d):
        self.indices.extend([(a,b,c),(a,c,d)])

    def tube(self, points, radii, color, kind=PAINT, sides=9, wind=0, repeat=1., cap=False):
        """Parallel transport keeps the grain continuous along a bent branch or handle."""
        last=None
        length=0
        for j,p in enumerate(points):
            axis=unit(points[min(j+1,len(points)-1)]-points[max(j-1,0)])
            if j==0:
                u=unit(np.cross(axis,Z if abs(axis[2])<.87 else Y))
            else:
                u=unit(u-axis*u.dot(axis))
                length+=np.linalg.norm(p-points[j-1])
            v=np.cross(axis,u)
            ring=[]
            for k in range(sides+1):
                a=k*tau/sides
                q=p+radii[j]*(u*cos(a)+v*sin(a))
                ring.append(self.v(q,color,kind,(k/sides*repeat,length*repeat/(tau*radii[0]*2)),wind*j/(len(points)-1)))
                if k and last:
                    self.quad(last[k-1],last[k],ring[k],ring[k-1])
            if cap and j in (0,len(points)-1):
                mid=self.v(p,color,kind)
                for k in range(sides):
                    self.indices.append((mid,ring[k],ring[k+1]) if j else (mid,ring[k+1],ring[k]))
            last=ring

    def ellipsoid(self,p,r,color,kind=PAINT,sides=12,bands=7,rotation=None,jitter=0):
        for j in range(bands+1):
            lat=(j/bands-.5)*3.135
            for i in range(sides):
                a=i*tau/sides
                vec=(direction(a)*cos(lat)+Z*sin(lat))*r*(1.+jitter*rand(-1,1))
                if rotation is not None: vec=rotation@vec
                k=self.v(p+vec,color,kind,(i/sides,j/bands))
                if j:
                    l=k+1 if i<sides-1 else k+1-sides
                    self.quad(k-sides,l-sides,l,k)

    def leaf(self, origin, to, side, bend, width, color, steps=5, start_wind=0., end_wind=.45, detail=True, cluster=False, point_tip=False):
        """Lanceolate lamina with a curved midrib, folded edges and taper."""
        last=None
        for i in range(steps+1):
            t=i/steps
            w=width*(.017+sin(t*pi)**.78)*(1.13-.28*t)
            base=origin+to*t+bend*(4*t*(1-t))
            # Vary midrib twist and edge wear without consuming the world generator's RNG.
            twist=.98*origin[0]+.65*origin[1]+.16*origin[2]
            curve=sin(t*pi)*width
            if point_tip and i==steps:
                # One terminal triangle for the fine trailing leaves.
                idx=self.v(base,color,LEAF,(.5,1.),end_wind)
                self.indices.append((last[0],idx,last[-1]))
                continue
            row=[]
            for s in ((-1,0,1) if detail else (-1,1)):
                p=base+side*s*w-Z*abs(s)*w*(.23+.18*t)
                col=color*(.61+.39*t)*(1.09 if s==0 else .94)
                if steps>=4:
                    p+=side*(curve*.084*sin(t*5.7+twist))
                    p+=Z*(curve*(s*.26*sin(t*4.8+twist)+abs(s)*.085*cos(17*t+twist+s)))
                    col=col*(.92+.07*sin(t*16+s+twist)+.05*cos(t*13+twist))
                # On a canopy spray, use the same diamond UV convention
                # as the distant silhouettes. Single leaves keep full UVs.
                u=.5+s*min(t,1.-t) if cluster else (s+1)*.5
                row.append(self.v(p,col,12 if cluster else LEAF,(u,t),start_wind+(end_wind-start_wind)*t))
                if last and len(row)>1:
                    k=len(row)-1
                    self.quad(last[k-1],row[k-1],row[k],last[k])
            last=row

    def finish(self):
        v=np.array(self.vertices,dtype=float)
        f=np.array(self.indices,dtype=np.int32)
        a,b,c=v[f,:3].transpose(1,0,2)
        n=np.cross(b-a,c-a)
        keep=np.linalg.norm(n,axis=1)>1e-8
        f,n=f[keep],n[keep]
        used,f=np.unique(f.flatten(),return_inverse=True)
        f=f.reshape(-1,3)
        v=v[used]
        normals=np.zeros_like(v[:,:3])
        for k in range(3): np.add.at(normals,f[:,k],n)
        norm=np.linalg.norm(normals,axis=1)
        normals[norm<1e-8]=Z
        normals/=np.linalg.norm(normals,axis=1)[:,None]
        v=np.column_stack([v[:,:3],normals,v[:,3:]])
        assert np.isfinite(v).all()
        return v.astype('<f4'),f.astype('<u4')

def write_library(shapes):
    with LIBRARY.open('wb') as out:
        out.write(struct.pack('<4sI',b'OSM2',len(shapes)))
        for name,shape in shapes.items():
            v,f=shape.finish()
            assert len(name)<24 and v.shape[1]==13
            out.write(struct.pack('<24sII',name.encode(),len(v),len(f)*3))
            out.write(v.tobytes())
            out.write(f.tobytes())
            print('%20s %6d vertices %6d triangles'%(name,len(v),len(f)))
