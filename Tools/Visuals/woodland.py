"""Climbing and forest-floor plants. Lengths in centimetres."""
from geometry import Shape, X,Y,Z, WOOD, PAINT, np, direction, tint, rng, rand, sin, cos, pi, tau, unit

def pepper():
    # Trace the cinnamon trunk from its root flare to its first branch junction.
    m=Shape()
    h=[-56.,90.,236.,384.,572.]
    r=[26.,16.,12.,10.,7.]
    def stem(z):
        i=max(0,min(3,int(np.searchsorted(h,z))-1))
        blend=(z-h[i])/(h[i+1]-h[i])
        offset=(1-blend)*direction(i*.83)*i*4+blend*direction((i+1)*.83)*(i+1)*4
        normal=direction(z*.033+.36*sin(.067*z))
        return Z*z+offset+normal*((1-blend)*r[i]+blend*r[i+1]+.28),normal
    path=[stem(j*7.8-17)[0] for j in range(48)]
    m.tube(path,np.linspace(1.36,.48,len(path)),tint(0x54442a),WOOD,4)
    for j in range(29):
        base,n=stem(j*11.34+4.)
        f=unit(n+.74*(-1 if j%2 else 1)*np.cross(Z,n))
        s=np.cross(Z,f)
        tone=tint(rng.choice([0x457424,0x285334,0x69853c,0x3d6321]))*rand(.69,1.09)
        m.leaf(base,f*rand(11,25)-Z*rand(6,22),s+Z*rand(-.44,.44),Z*rand(5,11),rand(5,10),tone,4,.01,.12)
    # A bird's-nest fern roots in a small pocket on the trunk. Older fronds
    # hang below the rosette, new fronds stand up and catch the side light.
    center,normal=stem(262.)
    side=np.cross(Z,normal)
    for j in range(16):
        a=j*2.39996
        away=unit(normal*(.73+.55*cos(a))+side*sin(a))
        age=j/15.
        base=center+away*4+Z*(3.-6.*age)
        length=9.+age*53.+4.*cos(5.*a)
        tip=away*length+Z*(44.-age*age*72.+7.*sin(3.*a))
        color=tint(0xa0bb43)*(1.-age)+age*tint(0x2d5828)
        m.leaf(base,tip,np.cross(Z,away)+Z*(.25*sin(a)),Z*(7.+16.*age),
               3.4+4.1*age,color,6,.01,.13+.26*age)
    for j in range(7):
        d=side*(j-3.)*1.3
        m.tube([center+d,center+d+normal*3-Z*13,center+d*1.2+normal*7-Z*(19.+11.*cos(9.*j))],
               [.91,.53,.09],tint(0x583d20),WOOD,3)
    return m

def ginger():
    m=Shape()
    for i in range(4):
        d=direction(2.4*i)
        high=rand(51,132)
        head=d*rand(19,47)+Z*high
        m.tube([-Z*14,head*.5-d*6,head],[1.61,1.2,.47],tint(0x898147),WOOD,4,wind=.07)
        for k in range(7):
            t=.25+.123*k
            p=t*head-6*(1-abs(2*t-1))*d
            f=direction(i*2.4+k*3.22+rand(-.53,.53))
            length=rand(28,62)*(1.-.42*t)
            shade=tint(rng.choice([0x4b7430,0x28532a,0x617934,0x457027]))*rand(.8,1.23)
            m.leaf(p,f*length+Z*(k*3.5-13),np.cross(Z,f)+Z*rand(-.46,.51),
                   Z*length*.24,length*.19,shade,4,t*.07,.2+t*.17)
    # A low spindle of staggered bracts emerges on a separate rhizome.
    top=Z*42+direction(.8)*19
    m.tube([-Z*9,top*.55,top],[1.2,1.,.68],tint(0x8e6332),WOOD,5)
    for j in range(17):
        a=2.39996*j
        d=direction(a)
        t=j/16.
        bract=top+Z*(t*13.-2.)
        color=tint(0x822419)*(1.-t)+tint(0xf09030)*t
        m.leaf(bract,d*(5.-3.*t)+Z*(3.+2.*t),np.cross(Z,d),d*1.78,2.7-.9*t,color,3,.0,.04)
    return m

def litter():
    m=Shape()
    for j in range(12):
        d=direction(rand(0,tau))
        side=np.cross(Z,d)
        origin=direction(j*2.4)*rand(0,22)+Z*rand(.3,1.2)
        hue=tint(rng.choice([0x8b6936,0x705122,0xb59951,0x6b5030,0x836131]))
        length=rand(10,26)
        # Taper the folded margins down toward the soil.
        last=None
        for k in range(5):
            t=k*.25
            w=rand(.91,1.86)*(.06+sin(t*pi))
            mid=origin+length*t*d+Z*(1.5*sin(t*pi)-.97)
            ids=[m.v(mid+side*w*s-Z*(w*.57*abs(s)),hue*(.81 if s else 1.23),PAINT) for s in [-1,0,1]]
            if last:
                for n in range(2): m.quad(last[n],ids[n],ids[n+1],last[n+1])
            last=ids
    m.tube([-X*24-Z*3,-X*5+Z*2,X*3+Y*4+Z*2,X*23-Z*4],[1.18,1.13,.81,.37],tint(0x604b2e),WOOD,4)
    return m

def slab():
    m=Shape()
    for j in range(3):
        center=X*(j-1)*22+Y*rand(-9,10)
        first=len(m.vertices)
        m.ellipsoid(center,[rand(19,31),rand(13,22),rand(12,21)],tint(0xaaa691),8,10,6,jitter=.208)
        for v in m.vertices[first:]:
            x,y,z=v[:3]
            v[2]=min(12+.063*x+.074*y,z)+1.26*sin(x*.31+y*.17)
            moss=.5+.28*cos(.25*x-.34*y)+.22*sin(.24*y)
            if z>7 and moss>.36:
                v[-3:]=tint(0x769439)*(.45+.62*moss)
            elif z<2:
                v[-3:]=tint(0x716d57)
    for i in range(12):
        d=direction(2.4*i)
        base=X*rand(-27,27)+d*12+Z*6
        m.leaf(base,d*rand(6,15)+Z*rand(6,19),np.cross(Z,d),Z*4,rand(1.33,3.1),tint(0x6b8b34),4,.0,.0,False)
    return m

def build():
    rng.seed(802221)
    return dict(PepperVine=pepper(),GingerSpray=ginger(),BambooMat=litter(),MossSlab=slab())
