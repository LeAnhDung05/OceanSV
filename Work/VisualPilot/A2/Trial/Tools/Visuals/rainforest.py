"""Ravine flora at three scales. Coordinates in cm. The ravine has a private seed."""
from geometry import *

MOSS_STONE=8
def crag(tall=False):
    m=Shape()
    sx,sy,sz=(188,141,385) if tall else (106,81,67)
    n=24 if tall else 18
    seed=rand(0,5)
    def power(x): return np.sign(x)*abs(x)**(.46 if tall else .64)
    for j in range(15):
        b=(j/14-.5)*3.139
        for i in range(n):
            a=tau*i/n
            cell=rand(-.057,.057)+.061*sin(6*a+1.2*b)+.077*sin(4*a-3*b+seed)+.066*cos(3*a+2*b)
            r=power(cos(b))*(1+cell)
            x=sx*(power(cos(a))*r+.18*sin(b))
            y=sy*(power(sin(a))*r+.19*sin(b))
            z=sz*(power(sin(b))*(.93+.13*cell)+.08*cell+.059*sin(2*b+2*a)*r)+x*.097
            moss=np.clip((z/sz+.054+.3*sin(4*a+y*.02)+.18*cos(.06*x))*.93,0.,1.)
            col=(tint(0x969ca1)*(1.-moss)+tint(0x86a23c)*moss)*rand(.68,1.1)
            if tall: col*=.63+.19*sin(a*6+b)
            k=m.v([x,y,z],col,MOSS_STONE,(x*.006+.0043*z,y*.006+.0031*z))
            if j:
                q=k+1 if i<n-1 else k+1-n
                m.quad(k-n,q-n,q,k)
    return m

def heart(m,origin,angle,length,h,width,col):
    # Pleated heart-shaped taro blade with a pale, raised central vein.
    f=direction(angle)
    across=np.cross(Z,f)
    for j in range(14):
        t=j/13
        w=width*(.004+sin(pi*t)**.54)*(1.32-.82*t)
        for i in range(9):
            u=(i-4)/4
            curl=abs(u)**1.6
            q=origin+f*(length*t-curl*w*.45)+across*w*u+Z*(h*t+length*.24*sin(t*pi)-curl*w*.42)
            q+=Z*(curl*2.1*sin(j*2.3+i*.8)+.78*cos(3*u+5*t))
            c=col*(.56+.52*t)*(1.19-.28*curl)*rand(.95,1.04)
            k=m.v(q,c,LEAF,((u+1)*.5,t),.045+t*.27)
            if i and j: m.quad(k-10,k-1,k,k-9)
    pts=[origin+f*length*t+Z*(h*t+length*.24*sin(t*pi)+.87) for t in np.linspace(0,.96,12)]
    m.tube(pts,np.linspace(.74,.09,12),col*1.9,LEAF,4,wind=.28)

def taro():
    m=Shape()
    for j in range(8):
        a=j*2.4
        stem=direction(a)*rand(14,53)+Z*rand(44,124)
        c=tint(rng.choice([0x376422,0x377331,0x4b8224,0x62882c,0x34642a]))
        m.tube([-Z*11,stem*.56+Z*5,stem],[1.97,1.45,.95],tint(0x678230),LEAF,6,wind=.046)
        heart(m,stem,a,rand(40,93),rand(-45,45),rand(22,46),c)
    return m

def fan():
    m=Shape()
    for i in range(12):
        a=2.39996*i
        f=direction(a)
        side=np.cross(Z,f)
        col=tint(rng.choice([0x589133,0x608127,0x548e23,0x6a9c26]))
        rise=17+i*9.5
        radius=rand(70,146)
        def frond(t): return f*radius*t+Z*(t*rise+48*sin(t*pi)-4)
        m.tube([frond(t) for t in np.linspace(0,1,9)],np.linspace(1.48,.24,9),col,LEAF,4,wind=.46)
        for j in range(14):
            t=.12+j*.061
            reach=(7+22*sin(pi*t)**.84)*(1.-.49*t)
            for sign in (1,-1):
                m.leaf(frond(t),sign*side*reach+f*(reach*.54)+Z*rand(-13,1),
                       unit(f*sign-.26*side),Z*rand(3,7)+f*1.7,rand(2.34,3.84),
                       col*rand(.74,1.25),5,.46*t,.46*t+.11,False)
    return m

def hanging():
    m=Shape()
    for j in range(6):
        a=j*2.4
        f=direction(a)
        side=np.cross(Z,f)
        high=rand(331,533)
        width=rand(144,291)
        path=[]
        for i in range(26):
            t=i/25
            q=f*(width*t+18)+side*(18*sin(t*7+j))+Z*(high-127*sin(t*pi)+t*67)
            path.append(q)
            if i not in [8,12,17,23]: continue
            length=rand(56,222)
            trailing=[q-Z*length*(b/6)+f*8*sin(b*.85) for b in range(7)]
            m.tube(trailing,np.linspace(1.36,.12,7),tint(0x3e5225),PAINT,4,wind=.21)
            for k in range(6):
                along=direction(a+j+k*2.4)
                m.leaf(trailing[k],along*rand(11,27)-Z*rand(14,28),np.cross(Z,along),Z*7,
                       rand(5,11),tint(0x4e7b30)*rand(.58,1.21),3,.07,.31,False)
        m.tube(path,np.linspace(2.3,.98,26),tint(0x423e1b),PAINT,4)
    return m

def fig(far):
    m=Shape()
    # Columnar strangler fig with multiple fluted stems, asymmetric buttresses and layered crown.
    def trunk(t): return X*(t*102+31*sin(t*6.4))+Y*(44*sin(t*4.9))+Z*(t*1790-123)
    m.tube([trunk(i/11) for i in range(12)],[71,62,58,53,52,49,45,40,34,28,21,11],
           tint(0x9e956d),WOOD,6 if far else 19,repeat=2.4)
    if not far:
        for i in range(12):
            d=direction(i*2.4)
            end=d*rand(114,234)
            color=tint(rng.choice([0x937454,0x908358,0x7b664d,0x77734e]))
            m.tube([end-Z*229,end*.83-Z*22,d*98+Z*(40+19*cos(i*1.38)),trunk(.19)+d*41,trunk(.32)+d*38,
                    trunk(.46)+direction(i*2.4+.55)*37,trunk(.64)+d*34],
                   [13,15,22,24,19,14,8],color,WOOD,9,repeat=1.12,cap=True)
            for j in range(8):
                t=rand(.09,.3)
                q=trunk(t)+d*rand(65,88)
                g=direction(i*2.4+.82*j)
                m.leaf(q,g*rand(28,68)+Z*rand(-33,33),np.cross(Z,g),Z*29,rand(6,13),
                       tint(0x527c23)*rand(.53,1.35),4,0,.34,False)
    for i in range(11):
        a=2.4*i
        d=direction(a)
        t=.29+.056*i
        start=trunk(t)
        elbow=start+163*d+Z*rand(26,106)
        tip=elbow+d*rand(183,365)+Z*rand(96,230)
        m.tube([start,elbow,tip],[34-i,21,6],tint(0x908960),WOOD,5 if far else 10,repeat=1.8)
        for j in range(4):
            ray=direction(j*2.4+i)
            p=tip+ray*rand(65,184)+Z*rand(-66,146)
            if not far: m.tube([tip,p],[8,3],tint(0x88794b),WOOD,5)
            for k in range(3 if far else 19):
                f=direction(k*2.4+j)
                q=p+direction(k*1.51)*rand(0,122)+Z*rand(-56,47)
                m.leaf(q-f*36,f*rand(104,184)-Z*rand(20,95),np.cross(Z,f),Z*rand(15,57),
                       69 if far else rand(22,42),tint(rng.choice([0x405b25,0x294a26,0x456921,0x495e24]))*rand(.7,1.33),
                       2 if far else 3,.08,.54,False,cluster=True)
    return m

def debris():
    m=Shape()
    for k in range(31):
        f=direction(rand(0,tau))
        base=direction(k*2.4)*rand(0,59)+Z*rand(-1,3)
        c=tint(rng.choice([0x88502b,0x735328,0x835a2f,0xb3843d,0x554723]))
        m.leaf(base,f*rand(9,24)+Z*rand(-3,4),np.cross(Z,f),Z*rand(1,6),rand(2,6),c,4,0,.02,False)
    m.tube([np.array([-35,13,0]),Z*4,np.array([32,-42,1])],[1.76,1.3,.4],tint(0xa99364),WOOD,5)
    return m

def bank():
    m=Shape()
    for i in range(16):
        d=direction(2.4*i)
        c=tint(rng.choice([0x68713c,0x8d8377,0x76736a,0x454f46,0x514d42]))
        r=rand(2,17)
        m.ellipsoid(d*rand(0,73)-Z*1.2,[r,r*.76,r*.61],c,STONE,7,4,jitter=.21)
    return m

def build():
    rng.seed(241224)
    return dict(Crag=crag(),Cliff=crag(True),Taro=taro(),BirdFern=fan(),Liana=hanging(),
                Fig=fig(False),FigFar=fig(True),Litter=debris(),Gravel=bank())
