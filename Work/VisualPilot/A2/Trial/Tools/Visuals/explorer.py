"""Clothed traveller, authored in an upright bind pose. All joints are in centimetres."""
from geometry import *
import survivor

skin=tint(0xb97753)
canvas=tint(0x41625a)
pants=tint(0x554d3e)
boot=tint(0x493022)
hide=tint(0x563c29)
stitch=tint(0xbc9b5d)
bronze=tint(0xa3874f)
pack=tint(0x9f6d36)
rubber=tint(0x211f19)
cloth=6

def loft(m,sections,c,kind=cloth,n=32,fold=0,power=1):
    """Horizontal tailor's sections (z, centre forward, centre right, depth radius, width radius)."""
    for j,(z,x,y,rx,ry) in enumerate(sections):
        for i in range(n):
            a=i*tau/n
            def curve(f): return np.sign(f)*abs(f)**power
            f=fold*(.64*sin(4*a+z*.65)+.36*cos(8*a-z*.47)+.46*sin(13*a+.6*z))
            p=[x+curve(cos(a))*(rx+f),y+curve(sin(a))*(ry+f),z+fold*sin(3*a+z*.12)]
            k=m.v(p,c*(1+f*.34),kind,(i/n*3,z*.054))
            if j:
                l=k+1 if i<n-1 else k+1-n
                m.quad(k-n,l-n,l,k)
    for i in range(1,n-1):
        a=k+1-n
        b=a-n*(len(sections)-1)
        m.indices.extend([(a,a+i,a+i+1),(b,b+i+1,b+i)])

def pouch(m,x,y,z,rx,ry,h,c,kind=cloth):
    loft(m,[(z+t*h,x,y,rx*s,ry*s) for t,s in [(-.5,.79),(-.46,.95),(-.34,1),(.35,1),(.46,.95),(.5,.78)]],
         c,kind,24,.055,.37)

def line(m,coords,r,c,kind=FIBRE,sides=7):
    m.tube([np.array(q,dtype=float) for q in coords],[r]*len(coords),c,kind,sides,cap=True)

def ring(m,x,y,z,rx,ry,r,c,dip=0):
    line(m,[(x+rx*cos(a),y+ry*sin(a),z-dip*cos(a)) for a in np.linspace(0,tau,49)],r,c)

def head():
    m=Shape()
    data=np.load(ROOT/'Tools/ArtSource/Face.npz')
    for x,y,z in data['v']:
        c=skin*(1-.22*max(0,min(1,(156-z)/3)))
        if x>14.3 and abs(y)<3 and 153.4<z<155.8: c=tint(0x9a5141)
        if x>11 and abs(abs(y)-3.15)<1.86 and abs(z-163.45)<1.16: c=c*.69
        if x>10 and z<153.4: c=c*.71
        m.v([x,y,z],c,SKIN,(y*.14,z*.14))
    for face in data['f']: m.quad(*face)
    for s in (-1,1):
        for x,rad,depth,col in [(12.78,1.24,1.24,0xd2bda4),(13.91,.586,.154,0x382818),(14.04,.321,.06,0x140d0a)]:
            m.ellipsoid([x,3.17*s,163.45],[depth,rad,rad],tint(col),PAINT,20,14)
        brow=np.array([[14.79,1.35,165.21],[14.66,2.84,165.48],[14.21,4.43,165.57],[13.32,5.81,165.04]])
        m.tube(brow*[1,s,1],[.21,.39,.32,.07],tint(0x251812),FIBRE)
    # Swept locks around the crown, finishing above the ears.
    for j in range(16):
        for i in range(64):
            a=i*tau/64
            b=(j/15)**.85
            h=cos(a)
            lat=(-.24+.63*h+.22*h*h+.056*sin(11*a))*(1-b)+1.569*b
            p=np.array([4.12,0,164.66])+np.array([11.74*cos(a),8.35*sin(a),11.82])*cos(lat)+Z*(11.82*(sin(lat)-cos(lat)))
            p+=direction(a)*rand(-.06,.14)
            k=m.v(p,tint(0x241b16)*rand(.61,1.38),FIBRE,(a,b))
            if j:
                q=k+1 if i<63 else k-63
                m.quad(k-64,q-64,q,k)
    for i in range(164):
        a=rand(0,tau)
        lat=rand(.46,1.4)
        p=np.array([4.12,0,164.66])+[11.74*cos(a)*cos(lat),8.35*sin(a)*cos(lat),11.82*sin(lat)]
        if p[0]>10 and p[2]<171: continue
        m.tube([p-Z*.6,p-X+Z*.53,p-X*3+Y*.3],[.47,.71,.025],tint(0x2a201b)*rand(.37,1.24),FIBRE,5)
    return m

def nonla():
    m=Shape()
    for i in range(112):
        shade=tint(0xe5c17c)*rand(.69,1.08)
        for j in range(17):
            r=.51+j*1.545
            for k in range(2):
                a=tau*(i+k)/112
                q=X*3+direction(a)*r+Z*(187.7-.804*r-.14*r*cos(a))
                idx=m.v(q,shade*rand(.94,1.03),FIBRE,(a,r*.12))
            if j: m.quad(idx-3,idx-1,idx,idx-2)
    for i in range(1,17):
        r=.51+i*1.545
        ring(m,3,0,187.63-.804*r,r,r,.37 if i==16 else .109,tint(0x95612c),.14*r)
    m.ellipsoid([3,0,187.3],[1.32,1.32,.65],tint(0x7e3325),FIBRE)
    for s in [-1,1]:
        line(m,[(5,s*17,172.9),(7,s*9,159),(9.8,s*5.4,151.8),(11,0,149.93)],.5,tint(0x6e2e24))
    return m

def torso():
    m=Shape()
    loft(m,[(94,0,0,12.2,16.9),(99,0,0,12,16.6),(101,0,0,12.8,16.9),(103,.3,0,13.1,16.7),
            (105,.3,0,12.8,16),(109,.3,0,12.6,16.2),(112,0,0,12.95,16.7),(117,0,0,12.9,17.1),
            (120,.4,0,13.3,18),(124,1,0,13.7,18.7),(129,1,0,14.1,19.9),(134,.7,0,13.6,20.9),
            (139,.2,0,11.9,22.4),(143,.4,0,10.4,20),(146,.7,0,8.6,13.6),(148,1.1,0,6.9,8.2)],canvas,fold=.58)
    line(m,[(13.1,0,100),(13.4,0,114),(15.3,0,128),(14.2,0,136),(9.3,0,145)],.84,canvas*.61)
    for z,x in [(106,13.6),(115,14),(124,15.6),(133,15.4),(140,12.9)]:
        m.ellipsoid([x,0,z],[.43,.57,.57],bronze,FIBRE)
    for s in [-1,1]:
        pouch(m,13.65,s*6.45,127,1.65,4.9,10,canvas*.92)
        pouch(m,14.46,s*6.45,130.6,1.38,4.9,3.2,canvas*1.13)
        m.ellipsoid([15.99,s*6.45,129.94],[.3,.63,.63],bronze,FIBRE)
        # Webbing over both shoulders.
        strap=[(-19,14,127),(-12,13,142),(-6,13,145),(1,13,146),(8,13,143),
               (12,13,137),(13,13,129),(11,14,121),(5,17,113),(-10,15,107),(-17,11,108)]
        for k in range(5):
            line(m,[(x,(y+(k-2)*.91)*s,z) for x,y,z in strap],.78,hide if k in (0,4) else hide*1.36)
        pouch(m,13,s*13,134,1.4,3,2.8,bronze,FIBRE)
        pouch(m,14,s*13,134,1,2.2,1.43,hide,FIBRE)
    # Rust neck wrap with layered folds.
    for i in range(5):
        ring(m,1.8,0,142.8+1.26*i,11.2-i*.62,12-i*.61,1.72,tint(0xa03f21)*(.64+.13*i),4.1-.48*i)
    m.tube([np.array(p) for p in [(12,4,142),(16,4,136),(16.5,3,129)]],[3.5,2.8,.28],tint(0x963418),cloth)
    # Framed rucksack, lid, leather tabs, shoulder roll and canteen.
    pouch(m,-18.4,0,121,9.1,16.9,41,pack)
    pouch(m,-22.9,0,134,7.3,17.6,13,pack*1.25)
    pouch(m,-26,0,114,5.4,12.3,17,pack*.79)
    pouch(m,-28.1,0,120,4.23,12.8,5,hide*1.53)
    for s in [-1,1]:
        line(m,[(-15,s*18,110),(-15,s*18,137)],1.15,hide)
        pouch(m,-19,s*17.7,117,5.74,3.7,19,pack*.71)
        pouch(m,-19,s*18,125,5.96,3.98,5,pack*1.1)
        pouch(m,-30.45,s*9.7,132,1.18,1.45,16,hide,FIBRE)
        pouch(m,-31.68,s*9.7,129,.58,1.86,2.7,bronze,FIBRE)
        pouch(m,-32.26,s*9.7,129,.51,1.26,1.56,hide,FIBRE)
        pouch(m,-32.1,s*5.6,117,.65,1.12,9,hide,FIBRE)
        m.ellipsoid([-32.87,s*5.6,116],[.42,.48,.48],bronze)
    m.tube([np.array([-19,i,145.5]) for i in (-21,-20,-10,0,10,20,21)],[5.6,6.3,5.8,6.5,5.8,6.3,5.6],tint(0x585737),cloth,22,cap=True)
    for s in [-1,1]:
        for r in (2.4,4.4): line(m,[(-19+r*cos(a),s*21.06,145.5+r*sin(a)) for a in np.linspace(0,tau,30)],.34,tint(0x434127))
        for y in [10,11,12]:
            line(m,[(-19+6.24*cos(a),s*y,145.5+6.24*sin(a)) for a in np.linspace(0,tau,30)],.71,hide)
    return m

def hips():
    m=Shape()
    loft(m,[(83,0,0,6,11),(86,-.4,0,10.8,17),(89,-1,0,13.1,18.4),(95,-.4,0,13.6,18.4),
            (100,0,0,12.8,17.4)],pants,fold=.51)
    loft(m,[(96,0,0,14.15,19),(101,0,0,14.11,18)],hide,FIBRE)
    pouch(m,14,0,98,1,3.9,5,bronze,FIBRE)
    pouch(m,14.9,0,98,.7,3.1,3.2,hide,FIBRE)
    for s in [-1,1]:
        pouch(m,10,s*11.5,95.5,4.21,4.85,9.87,hide,FIBRE)
        pouch(m,11,s*11.5,98.5,4.66,5,4.33,hide*1.51,FIBRE)
        m.ellipsoid([15.76,s*11.5,97.4],[.47,.69,.69],bronze)
    return m

def limbs(s):
    a,b,c,d,e=[Shape() for _ in range(5)]
    loft(a,[(z,x,s*y,r,r*.89) for z,x,y,r in [
        (108,0,24,4.9),(110,0,24,6.4),(113,0,24,6.7),(115,0,24,7),(118,0,24,6.31),
        (121,0,23,7.83),(125,0,23,8.1),(130,0,22,7.9),(136,0,21,8.6),
        (140,0,20,8.2),(144,0,19,6.19),(146,0,18,3.2)]],canvas,fold=.57)
    for i in range(3):
        ring(a,0,24*s,111+i*1.69,6.8,5.89,1.38,canvas*(.7+i*.24),.36*i)
    loft(b,[(z,0,s*y,rx,ry) for z,y,rx,ry in [(83,25,3.6,2.7),(88,25,3.65,2.92),(94,25,4.19,3.43),
             (100,24.4,5.56,4.48),(105,24,5.77,4.86),(110,24,5.31,4.65),(113,24,4.42,4.39)]],skin,SKIN,24)
    for i in range(5): ring(b,0,25*s,84+i*1.12,3.95,3.22,.72,[hide,stitch,hide,hide,bronze][i],.17)
    if s<0:
        m=b
        m.ellipsoid([0,-29,86],[2.4,.9,2.4],bronze)
        m.ellipsoid([0,-29.5,86],[1.8,.75,1.8],tint(0x254e51))
    loft(c,[(z,x,s*y,r,r*.86) for z,x,y,r in [
        (47,.2,11,5.8),(50,.5,11,7.96),(54,1,11,8.45),(56,1.1,11,7.95),(59,1.1,11,8.3),
        (62,1,11,8.2),(67,1,11,9.1),(74,.7,10.4,10.2),(78,.3,10.4,10.65),(84,-.2,10,11.22),
        (88,-.72,9.8,11.8),(93,0,9.8,11.31),(96,0,9.8,8.5)]],pants,fold=.72)
    pouch(c,1,s*18.6,73,7,2.27,15,pants*1.17)
    pouch(c,1.2,s*19.4,79,7.43,2.79,5.64,pants*.88)
    for x in [-3,5]: c.ellipsoid([x,s*22.31,78.2],[.73,.43,.73],bronze)
    loft(d,[(z,x,s*y,r,r*.925) for z,x,y,r in [
        (10,0,13,4.5),(15,0,13,5.6),(18,0,13,6.4),(19,0,13,6.7),(21,.4,13,6.31),
        (22,0,12.7,6.84),(25,-.5,12.5,6.19),(31,-.7,12,6.67),(37,-1.3,12,7.24),
        (41,-.45,11,7.28),(44,.1,11,6.48),(47,.15,11,7.93),(49,.5,11,7.57),(52,.9,11,7.63),
        (55,.9,11,6.2)]],pants,fold=.67)
    y=s*13
    loft(e,[(z,x,y,r,w) for z,x,r,w in [(0,6.1,14.45,5.9),(1.2,6.1,14.87,6.14),(3,6.1,15.15,6.29),
              (3.65,6,14.66,6.22)]],rubber,FIBRE,power=.66)
    loft(e,[(z,x,y,r,w) for z,x,r,w in [(3,6,14.7,6.19),(6,6,14.46,6.08),(8,5.7,13.49,5.7),
              (9,3,10.3,5.5),(11,.7,7.76,5.6),(14,0,6.8,5.57),(17,0,6.6,5.64),
              (19,0,6.55,5.89)]],boot,FIBRE,fold=.14,power=.79)
    for i in range(5):
        z=9+i*1.63
        x=7.12+5.7*np.exp(-.94*i)
        line(e,[(x-.9,y-3,z),(x,y,z+.65),(x-.9,y+3,z+.1)],.34,stitch*.59)
    ring(e,0,y,17.53,6.5,5.63,1.04,rubber)
    return a,b,c,d,e

def hand(s,mode=False):
    m=Shape()
    p,f,_=survivor.pose(mode)
    for q in p:
        xyz=rotate(Y,pi*.5)@q*[1,s,1]+[0,25*s,85]
        m.v(xyz,skin,SKIN,(q[0]*.16,q[1]*.16))
    m.indices.extend(f if s==1 else f[:,::-1])
    return m

def prop(key):
    m=survivor.tool(key,local=True) if key in ['Axe','Hammer','Spear'] else survivor.food(key=='Coconut',local=True)
    for row in m.vertices: row[:3]=rotate(Y,pi/2)@row[:3]+[0,25,85]
    return m

def build():
    models=dict(Head=head(),NonLa=nonla(),Torso=torso(),Hips=hips(),Closed=hand(1,True),Cupped=hand(1,'food'))
    for s,label in [(1,'R'),(-1,'L')]:
        for name,m in zip(['Sleeve','Wrist','Thigh','Shin','Boot'],limbs(s)):
            models[name+label]=m
        models['Fingers'+label]=hand(s)
    for key in ['Axe','Hammer','Spear','Coconut','Cooked']: models['Body'+key]=prop(key)
    return models
