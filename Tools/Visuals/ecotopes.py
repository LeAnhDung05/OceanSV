"""Island-specific plants and rock formations, in centimetres."""
from geometry import Shape, X, Y, Z, LEAF, WOOD, PAINT, np, direction, tint, rng, rand, sin, cos, tau, pi

def fan():
    m=Shape()
    for k in range(8):
        d=direction(2.4*k)
        a=np.cross(Z,d)
        root=d*rand(42,98)+Z*rand(70,141)
        m.tube([-Z*12,root*.55+Z*9,root],[2.5,1.55,.9],tint(0x85974a),WOOD,4,.22)
        tone=tint(rng.choice([0x568130,0x418044,0x86a036,0x458230]))
        radius=rand(51,101)
        for j in range(17):
            angle=(j-8)*.139
            tip=(d*.71+Z*.7)*cos(angle)+a*sin(angle)
            m.leaf(root,tip*radius*rand(.73,1.07)-Z*(16+16*cos(j*1.7+k)),a*cos(angle)-(d*.71+Z*.7)*sin(angle),
                   Z*(18+11*sin(j*.73)),4.42,tone*rand(.56,1.26),5,.22,.51,False)
    return m

def banyan_vines():
    m=Shape()
    for k in range(6):
        d=direction(k*2.4)
        a=np.cross(Z,d)
        length=rand(181,458)
        def curl(t):
            return d*(36+11*cos(6*t+k))+a*(17*sin(6*t+k))-Z*length*t
        # Join all trails at the same branch fork.
        m.tube([Z*0]+[curl(i/9) for i in range(10)],[2.1]+list(np.linspace(1.74,.52,10)),tint(0x57432c),WOOD,4)
        for j in range(12):
            t=j/12
            side=a*(-1 if j%2 else 1)
            m.leaf(curl(t),side*rand(11,28)+d*10-Z*rand(8,29),d,Z*6,
                   rand(4,11),tint(0x6d8833)*rand(.45,1.06),3,0,.18,False)
    return m

def crown():
    # Near the player, resolve the silhouette into forked stems and individual
    # leaves. Keep the RNG sequence stable for the reef and the coastal pines.
    m=Shape()
    bark=tint(0x735839)
    for j in range(11):
        d=direction(j*2.4)
        q=d*rand(44,121)+Z*rand(73,186)
        mid=q*.57-d*21+Z*9
        m.tube([-Z*42,mid,q],[4.3,2.4,1.1],bark,4)
        for i in range(7):
            f=direction(2.4*i+j)
            side=np.cross(Z,f)
            branch=f*rand(27,54)+Z*rand(-19,26)
            arc=rand(8,20)
            size=rand(18,41)
            color=tint(rng.choice([0x345d29,0x476e28,0x668f3f,0x204225]))*rand(.72,1.08)
            base=q+(mid-q)*(.12*(i%4))
            m.tube([base,base+branch],[1.1,.42],bark,3)
            for k in range(3):
                t=.38+.31*k
                spread=(1 if k==0 else -1 if k==1 else .13)
                leaf=f*(.69+.13*k)+side*spread*.71
                cross=side*(.69+.13*k)-f*spread*.71+Z*(.33*sin(i+j+k))
                m.leaf(base+branch*t,leaf*size-Z*(7.+11.*sin(i+j*3.6-k)),
                       cross,Z*(arc*.59),size*(.25+.036*sin(i*3+j+k)),color*(.84+.16*k),
                       4,.056*t,.13+.046*k,False)
    return m

def pandanus():
    m=Shape()
    fork=X*27+Z*85
    bark=tint(0x8c7655)
    for i in range(8):
        d=direction(i*2.4)
        m.tube([d*69-Z*38,d*56+Z*38,fork],[5,6,7],bark,WOOD,5)
    for j in range(3):
        end=direction(j*2.4)*79+Z*rand(125,239)
        m.tube([fork-Z*21,(fork+end)*.5,end],[15,11,9],bark,WOOD,6)
        for i in range(43):
            d=direction(i*2.4)
            col=tint(0x9a763d if i<6 else rng.choice([0x658433,0x779b43,0x44864a]))
            m.leaf(end,d*(133-i*1.8)+Z*(-117+i*5.04),np.cross(Z,d),Z*rand(21,57),rand(4.6,9.51),col,7,0,.37)
    return m

def reef():
    m=Shape()
    m.ellipsoid(-Z*10,[80,65,31],tint(0x998575),PAINT,13,8,jitter=.24)
    for j in range(6):
        base=direction(j*2.4)*rand(18,62)+Z*4
        color=tint(rng.choice([0xd99869,0xad6951,0xc38266,0xa99853,0x9e7777]))
        for k in range(8):
            d=direction(k*2.4)
            q=base+d*rand(7,24)+Z*rand(17,29)
            m.tube([base,q,q+Z*13],[5,3.7,2.5],color,PAINT,5,cap=True)
            for s in (-1,1):
                b=q+direction(k*2.4+s*1.2)*10
                m.tube([q-Z*4,b+Z*6,b+Z*16],[2.8,2.1,1.43],color*1.24,PAINT,4,cap=True)
    return m

def karst():
    # Uneven parallel flutes, bedding planes and an undercut foot.
    m=Shape()
    for k in range(5):
        p=direction(k*2.4)*rand(55,177) if k else X*0
        h=rand(320,790) if k else 918
        r=rand(73,148) if k else 176
        bend=direction(k*1.8)*rand(13,67)
        phase=rand(0,tau)
        for j,(t,w) in enumerate([(-.47,1.35),(.04,.89),(.13,1.08),(.35,1.02),(.41,.93),(.47,1.01),(.76,.87),(.94,.64),(1,.36),(1.035,.002)]):
            for i in range(19):
                a=i*tau/18
                ridge=1.+.13*sin(a*5+phase+t*.66)+.063*cos(a*8-phase)+.076*cos(a*2-1.7*t)
                q=p+direction(a)*w*r*ridge+Z*(h*t+sin(a*3+phase)*27*w)+bend*t
                hue=tint(0xb4c1c9 if t<.76 else 0x92ac79)*(.77+.18*cos(a*5.0+phase))
                ix=m.v(q,hue,8,(i/18*2.7,t*h*.0041))
                if j*i: m.quad(ix-20,ix-19,ix,ix-1)
    return m

def pine(far):
    m=Shape()
    bark=tint(0x775839)
    top=Z*773+X*177
    m.tube([-Z*138,Z*225-X*38,Z*398+X*58,Z*597+X*87,top],[41,31,23,13,6],bark,WOOD,7)
    for i in range(11):
        f=direction(i*2.4)
        knots=[Z*225-X*38,Z*398+X*58,Z*597+X*87,top]
        branch=.48+i*.235
        b=knots[int(branch)]+(knots[int(branch)+1]-knots[int(branch)])*(branch%1.)
        q=b+f*(281-i*14)+Z*rand(27,83)+X*49
        m.tube([b-X*8,(b+q)*.5-Z*16,q],[11,7,3],bark,WOOD,4,.1)
        for k in range(6 if far else 19):
            d=direction(k*2.4+i)
            size=rand(108,163)
            m.leaf(q-d*41+Z*rand(-15,30),d*size+Z*rand(-58,16),np.cross(Z,d),Z*rand(12,44),
                   51 if far else 27,tint(rng.choice([0x345a43,0x416c47,0x425c35,0x6c7d38])),2 if far else 4,.08,.28,False)
    return m

def closure(beach=False):
    # Beyond 55 metres each bent spray represents a group of small leaves.
    # Separate planes break up the silhouette and reveal the darker inner leaves.
    m=Shape()
    for i in range(3 if beach else 4):
        offset=direction(2.4*i)*([76,71,93][i] if beach else [13,120,148,123][i])
        q=offset+Z*([143,187,206][i] if beach else [219,123,176,107][i])
        if beach or i==0:
            m.tube([-Z*56,q],[13,6],tint(0x6d5235),WOOD,3)
        for j in range(10 if beach else 7):
            d=direction(j*2.4+i)
            forward=d*rand(143,216)
            side=np.cross(Z,d)*rand(72,119)
            if beach:
                side*=.48
                forward*=.83
            lift=Z*rand(5,64)
            drop=rand(69,158) if j<6 else -rand(6,57)
            tip=q+forward-Z*drop
            mid=q+forward*.58+lift
            color=tint(rng.choice([0x678332,0x527034,0x33632c] if beach else
                                   [0x29522b,0x354e20,0x244521,0x456726,0x235431]))
            root=m.v(q-d*48,color*.26,12,(.5,0),.04)
            left=m.v(mid-side-Z*rand(0,48),color,12,(0,.5),.19)
            right=m.v(mid+side-Z*rand(0,48),color*rand(.53,1.22),12,(1,.5),.19)
            end=m.v(tip,color*.49,12,(.5,1),.32)
            m.indices.extend([(root,left,right),(left,end,right)])
    return m

def windfall():
    m=Shape()
    bark=tint(0x795b3e)
    # Broken trunk, root plate and fibrous buttresses on the damp forest floor.
    m.tube([-X*163+Z*32,-X*109+Z*25,X*14+Z*24,X*123+Z*19,X*167+Z*11],
           [32,27,21,17,14],bark,WOOD,11,cap=True)
    for i in range(12):
        d=direction(2.4*i)
        end=-X*176+d*rand(62,123)-Z*8
        m.tube([-X*139+Z*26,-X*177+d*27+Z*rand(32,61),
                -X*188+d*56+Z*rand(16,34),end],[12,8,4,1.65],bark*rand(.66,1.2),WOOD,5)
    for j in range(14):
        center=X*rand(-137,111)+Z*rand(37,44)+Y*rand(-11,11)
        m.ellipsoid(center,[rand(13,31),11,6],tint(rng.choice([0x526124,0x344424,0x636d31])),PAINT,7,4,jitter=.26)
        if j%4==0:
            for k in range(6):
                d=direction(k*2.4)
                m.leaf(center,d*rand(12,28)+Z*rand(6,22),np.cross(Z,d),Z*10,4,tint(0x629339),3,.06,.17,False)
    return m

def scree(far=False):
    # Snapped inclined slabs. Set the bottoms deep enough to sit on steep beaches.
    m=Shape()
    for k in range(2 if far else 6):
        axis=direction(1.4+.27*k)
        side=np.cross(Z,axis)
        p=direction(k*2.4)*rand(98,208) if k else X*0
        r=rand(55,131) if k else 161
        height=r*(rand(.47,.79) if k else 1.13)
        n=6 if far else 11
        profile=[(-1.46,1.15),(.57,1.0),(1,.58),(1.01,.008)] if far else [
                 (-1.48,1.14),(.098,1.05),(.25,.85),(.29,1.03),(.71,.96),(.91,.85),(1,.55),(1.024,.008)]
        for j,(t,width) in enumerate(profile):
            for i in range(n+1):
                a=i*tau/n
                d=axis*(np.sign(cos(a))*abs(cos(a))**.64)+side*(.73*np.sign(sin(a))*abs(sin(a))**.57)
                overhang=.91+.12*cos(3*a+k)+.093*sin(7*a+.7*k+2.*t)
                q=p+r*(width*d*overhang+X*.33*t)+Z*height*(t+.18*width*cos(a+.3*k)+.065*sin(a*4.+k))
                wet=.61+.34*min(1.,max(0.,t))
                col=tint(0xb8bdba if j!=2 else 0x777971)*wet*(.93+.14*cos(a*7))
                ix=m.v(q,col,8,(i/n*2.67,t*.86+sin(2*a)*.071))
                if j*i: m.quad(ix-n-2,ix-n-1,ix,ix-1)
    return m

def ridge_tree():
    # A lightweight distant tree with a dark central trunk and separate crowns.
    m=Shape()
    m.tube([-Z*93,Z*654+X*63,Z*1030],[31,22,13],tint(0x524332),WOOD,4)
    for i in range(6):
        q=direction(2.4*i)*rand(89,245)+Z*(735.+i*83.)
        for j in range(11):
            d=direction(j*2.4+i)
            m.leaf(q-d*66,d*rand(214,324)-Z*rand(41,183),np.cross(Z,d),
                   Z*rand(32,114),rand(74,148),tint(rng.choice([0x3e662f,0x355526,0x577633,0x41632d])),
                   2,.14,.33,False)
    return m

def build():
    rng.seed(849413)
    return dict(FanPalm=fan(),Drapes=banyan_vines(),HillCrown=crown(),Pandanus=pandanus(),
                CoralHead=reef(),Karst=karst(),SeaPine=pine(False),SeaPineFar=pine(True),HillFar=closure(),PandanusFar=closure(True),
                ShoreRock=scree(),ShoreFar=scree(True),Windfall=windfall(),CrownFar=ridge_tree())
