"""Young cane, climbing palm, hillside shrubs and high tide debris, in centimetres."""
from geometry import Shape, X,Y,Z, LEAF, WOOD, PAINT, direction, tint, np, rng, rand, sin, cos, pi, tau, unit

def canes():
    m=Shape()
    for i in range(5):
        d=direction(i*2.4)
        base=d*rand(9,37)-Z*44
        h=rand(310,545)
        lean=rand(29,91)*d
        green=tint(rng.choice([0x7a8b44,0x648342,0x426b31,0x92a436]))
        def stem(t): return base+h*Z*t+lean*(.44*t+.56*t*t)
        m.tube([stem(j*.25) for j in range(5)],[2.9,2.56,2.1,1.63,.8],green,7,5)
        for j in range(1,9):
            t=j*.106
            q=stem(t)
            r=3.-1.96*t
            m.tube([q-Z*1.4,q,q+Z*.98],[r,r*1.24,r],green*1.23,7,5)
        for j in range(6):
            t=.28+.123*j
            a=i*2.4+j*2.76
            twig=direction(a)*rand(53,99)+Z*rand(19,56)
            g=green*rand(.64,1.28)
            m.tube([stem(t),stem(t)+twig],[.82,.18],green,7,3,wind=.17)
            for l in range(10):
                u=.27+.08*l
                blade=direction(a+(-1 if l%2 else 1)*rand(.16,1.47))
                m.leaf(stem(t)+twig*u,blade*rand(22,49)-Z*rand(4,37),np.cross(Z,blade),
                       Z*rand(5,16),rand(2.35,4.82),g,3,.14*u,.32+.1*u,False)
    return m

def rattan():
    m=Shape()
    for j in range(9):
        d=direction(j*2.4)
        side=np.cross(Z,d)
        radius=rand(91,155)
        h=rand(71,151)
        tone=tint(rng.choice([0x42732a,0x53802a,0x377337,0x708e26]))
        def stem(t): return d*radius*t+Z*(h*t+sin(t*pi)*67-14)
        m.tube([stem(i/8) for i in range(9)],np.linspace(1.95,.31,9),tone,LEAF,4,.3)
        for l in range(22):
            t=.18+.036*l
            tip=side*((-1 if l%2 else 1)*(9+31*sin(pi*t)))+d*(9+t*14)-Z*rand(14,43)
            m.leaf(stem(t),tip,d,Z*rand(11,24),rand(2.3,5.4),tone*rand(.62,1.27),4,.19*t,.27+.13*t,False)
    return m

def laurel_blade(m, node, axis, side, rise, width, pigment, phase, flex, copper):
    """Small petiole and folded, tapering blade in one strip, with a fixed midrib."""
    last=None
    # Concentrate samples at the shoulder and roll off into a narrow drip tip.
    for u in (0.,.085,.20,.39,.59,.76,.91,1.):
        t=max(0.,(u-.085)/.915)
        bulge=sin(pi*t)**.72
        r=.085+width*bulge*(1.16-.39*t)
        center=node+axis*u+Z*(rise*3.6*u*(1.-u)-t**4*width*.51)
        center+=side*(.105*width*sin(4.9*t+phase)*bulge)
        roll=.37*sin(3.3*t+phase)+.16*cos(phase*.7)
        row=[]
        for edge in (-1,0,1):
            margin=abs(edge)
            x=edge*r*(1.+.093*sin(phase+t*13.+edge))
            v=center+side*x+Z*(x*roll-margin*r*(.22+.095*cos(phase+edge+14.*t)))
            color=pigment*(.52+.51*u)*(.91 if edge else 1.08)
            if copper: color=color*np.array([.58+.54*u,.96,.79])
            row.append(m.v(v,color,LEAF,(.5+.5*edge,u),flex+(.15+.056*sin(phase))*u*u))
        if last:
            for j in (0,1): m.quad(last[j],row[j],row[j+1],last[j+1])
        last=row

def shrub():
    m=Shape()
    for j in range(5):
        d=direction(j*2.4)
        a=d*rand(38,104)+Z*rand(42,141)
        root,elbow=-Z*28,a*.46-Z*16
        m.tube([root,elbow,a],[2.9,1.5,.44],tint(0x75592c),WOOD,4,wind=.09)
        for l in range(16):
            t=.36+.042*l
            u=direction(l*2.4+j)
            fresh=l>=14
            col=rng.choice([0x37682a,0x54852d,0x759735,0x3c7027]) if not fresh else (0x8c693b,0xa66b34,0x847339)[j%3]
            # Interpolate on the very same two stem segments as the mesh.
            node=root+(elbow-root)*2*t if t<.5 else elbow+(a-elbow)*(2*t-1.)
            axis=u*rand(21,45)+Z*rand(-17,18)
            rise,width=rand(5,17),rand(5,12)
            size=.72 if fresh else .88
            laurel_blade(m,node,axis*size,np.cross(Z,u),rise*size*.82,width*size*.81,
                         tint(col),j*5.13+l*2.39,.09*t,fresh)
    return m

def tide():
    m=Shape()
    for i in range(21):
        base=direction(i*2.4)*rand(5,86)*np.array([1,.54,.02])+Z*.66
        d=direction(rand(-pi,pi))
        c=tint(rng.choice([0x704632,0xac8553,0x685528,0x986133]))
        if i%6==0:
            m.tube([base-Z*2,base+d*12+Z*1.11,base+d*rand(23,64)-Z*.7],[1.44,1.72,.73],c,WOOD,6,cap=True)
        elif i%3==0:
            m.ellipsoid(base,[rand(1.3,4.2),rand(1.1,3.),rand(.88,2.12)],tint(0xd6bf99),PAINT,7,4,jitter=.18)
        else:
            m.leaf(base,d*rand(8,29)-Z*.8,np.cross(Z,d),Z*rand(1.4,3.6),rand(1.2,4.6),c,4,0,.02)
    return m

def build():
    rng.seed(70844)
    return dict(YoungBamboo=canes(),Rattan=rattan(),Laurel=shrub(),Tideline=tide())
