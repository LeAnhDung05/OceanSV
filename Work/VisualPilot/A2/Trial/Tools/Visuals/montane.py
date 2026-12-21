"""Forest layers along the upland trail and the stream. Author in cm."""
from random import Random
from geometry import Shape, Z, LEAF, WOOD, direction, tint, np, sin,cos,pi

def fern_tree():
    m=Shape()
    g=Random(8106)
    top=Z*164+direction(.6)*26
    wood=tint(0x4a3726)
    m.tube([-Z*38,-Z*4,top*.53,top*.91,top],[16,10,7,13,6],wood,WOOD,8)
    # A spiral of old stalks below a crown of new fronds.
    for j in range(16):
        d=direction(j*2.4)
        start=top*(.73+.013*j)+d*7
        m.tube([start,start+d*10+Z*13,start+d*17+Z*6],[2.8,1.9,.4],wood*1.67,WOOD,4)
    for j in range(10):
        d=direction(j*2.4)
        n=np.cross(Z,d)
        reach=g.uniform(128,199)*(1.-.59*(j==0))
        lift=g.uniform(37.,62.)
        fall=-.48+1.06*(1.-j*.1)
        def pin(t):
            return top+d*(reach*t)+Z*(lift*(4*t*(1-t))+fall*reach*t)+n*(14*t*t)
        color=tint(g.choice([0x799929,0x609031,0x4a6e22,0x467427,0x54712e]))
        m.tube([pin(k/9) for k in range(10)],np.linspace(1.56,.075,10),color,WOOD,4,wind=.43)
        for i in range(1,16):
            for sign in (-1,1):
                t=(i+.24*sign)/16.
                w=(.18+.82*sin(pi*t)**.65)*(1.-.32*t)
                start=pin(t)
                # Down-turned tips, bent midrib, pinnae staggered along the rachis.
                v=n*(sign*w*46)+d*(12.+17.*t)-Z*(w*18+8*t)
                m.leaf(start,v,d+Z*(fall+.85-1.74*t),Z*(6*w),4.1*w,
                       color*g.uniform(.81,1.31),3,.24*t,.3+.22*t,False)
    return m

def carpet():
    m=Shape()
    g=Random(318)
    for i in range(7):
        d=direction(i*2.39)
        p=d*g.uniform(0,19)
        h=g.uniform(4.5,13.1)
        for j in range(4):
            ray=direction(i+j*1.57)
            m.leaf(p-Z*3,ray*g.uniform(6.4,15.4)+Z*h,np.cross(ray,Z),Z*g.uniform(3.4,7.8),g.uniform(1.4,3.3),
                   tint(g.choice([0x698626,0x618e27,0x4d742d,0x8e9a32])),3,0,.085,False,point_tip=True)
    return m

def meadow():
    m=Shape()
    g=Random(179)
    # Low, fine ribbons with arching seed stalks. Darker, sheltered bases.
    for j in range(24):
        d=direction(j*2.4)
        n=np.cross(Z,d)
        base=d*g.uniform(1,14)-Z*4.5
        h=g.uniform(11,31)
        fall=g.uniform(.12,.92)
        tone=tint(g.choice([0x66913a,0x94ae39,0x607427,0x76822e,0xcba759]))
        for k,t in enumerate([0.,.51,.79,1.]):
            p=base+h*(d*(t*t*(.17+.74*fall))+Z*(t*1.32-fall*.87*t**2.85))
            offset=(n+Z*(.27*t))*(.39-.27*t)
            if k<3:
                index=m.v(p-offset,tone*(.21+.81*t),LEAF,(0,t),.19*t*t)
                m.v(p+offset,tone*(.31+1.03*t),LEAF,(1,t),.19*t*t)
                if k:m.quad(index-2,index-1,index+1,index)
            else:
                index=m.v(p,tone*1.32,LEAF,(.5,t),.21)
                m.indices.append((index-2,index-1,index))
    return m

def blossom():
    m=Shape()
    g=Random(422)
    for j in range(5):
        d=direction(2.4*j)
        foot=d*12-Z*4
        p=foot+d*g.uniform(6.,18.)+Z*g.uniform(27,46)
        green=tint(0x689234)
        m.tube([foot,p],[.27,.085],green,WOOD,3,wind=.2)
        for i in range(4):
            v=direction(2.48*i+j)
            m.leaf(foot+(p-foot)*(.18+.135*i),v*9+Z*4,np.cross(Z,v),Z*3,1.9,green,2,.03,.15,False)
        for i in range(7):
            v=direction(i*pi*2/7)
            m.leaf(p,v*2.36+Z*(.37+v[0]),np.cross(Z,v),Z*.46,.84,tint(0xffe59b)*1.34,2,.2,.2,False)
        m.ellipsoid(p+Z*.42,[.85,.85,.64],tint(0xd7891c),LEAF,6,3)
    return m

def build():
    return dict(TreeFern=fern_tree(),WoodSorrel=carpet(),FineGrass=meadow(),SunDaisy=blossom())
