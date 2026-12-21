"""Fine ground cover, heart-leaf climbers and shade plants, in cm."""
from random import Random
from geometry import Shape, X,Y,Z, WOOD, LEAF, np, direction, tint, sin,cos,tau

def sedge(variant):
    m=Shape()
    g=Random(1727+variant)
    high=[25,35,51][variant]
    # The outer blades lie low. Most of the curvature is concentrated
    # in the upper third as each blade folds over under its own weight.
    for j in range(18):
        a=j*2.399+g.uniform(-.25,.25)
        away=direction(a)
        side=np.cross(Z,away)
        s=(j/18.)**.53
        foot=away*(13*s)+side*g.uniform(-4,4)-Z*4.
        color=tint(g.choice([0x718930,0x8caa3a,0x719138,0x44752d,0x59812d,0x396320]))
        if variant==1: color*=np.array([.58,.84,1.12])
        if j==16 or (variant==2 and j%8==0): color=tint(0xbc9d4e)
        h=high*g.uniform(.69,1.22)
        w=g.uniform(.25,.72)*(1.+.18*variant)
        twist=g.uniform(-1.42,1.77)
        curl=g.uniform(.68,1.14)
        # One span through the straight base. Three more carry the bend.
        for row,t in enumerate([0.,.424,.671,.86,1.]):
            mid=foot+side*(h*.116*sin(2.9*t)*t*sin(2.07*j))+away*h*(.092+.74*s)*t**1.75+Z*h*(t*1.34-s*.91*curl*t**2.71)
            off=(side*cos(t*twist)+away*sin(t*twist))*w*(1.05-.87*t**1.73)
            c=color*(.19+1.2*t)
            if row<4:
                i=m.v(mid-off,c*.84,LEAF,(0.,t),t*t*.22)
                m.v(mid+off,c*1.14,LEAF,(1.,t),t*t*.22)
                if row:m.quad(i-2,i-1,i+1,i)
            else:
                k=m.v(mid,c*1.23,LEAF,(.5,1.),.25)
                m.indices.append((k-2,k-1,k))
    return m

def creeper():
    m=Shape()
    g=Random(48342)
    for j in range(5):
        l=g.uniform(102,301)
        p=direction(2.49)*12+direction(2.4*j)*g.uniform(1,5)
        def root(t):
            return p+direction(2.4*j)*38*sin(min(t*3.,1.)*1.57)+Z*(384-l*t)+X*5*sin(t*7+j)+Y*6*cos(t*9+j)
        m.tube([root(k/13) for k in range(14)],np.linspace(.69,.14,14),tint(0x71572a),WOOD,4,wind=.18)
        for i in range(12 if j<3 else 6):
            t=i/12+.024
            d=direction(i*2.96+j*2.4)
            shade=tint(g.choice([0x7e9737,0x61913d,0x355628,0x55912c]))
            m.leaf(root(t),d*g.uniform(5,15)-Z*g.uniform(7,20),np.cross(Z,d),Z*3.,g.uniform(2,5.8),shade,3,.04,.27,False)
    return m

def rosette():
    m=Shape()
    for j in range(14):
        d=direction(j*2.399)
        u=j/14
        n=np.cross(Z,d)
        m.leaf(-Z*3, d*(11+36*u)+Z*(54.-58*u*u),n+Z*.31*sin(j*5.3),Z*(8+13*u),3.6+u*5,
               tint(0x809c39)*(1-u)+tint(0x2c5531)*u,5,0,.27)
    return m

def build():
    return dict(Sedge=sedge(0),ShadeGrass=sedge(1),Reed=sedge(2),ValleyVine=creeper(),RavineFern=rosette())
