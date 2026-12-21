"""Inland plants. Stems, nodes, twigs and leaves share the same wind channel as the palms."""
from geometry import *

def bamboo(far=False):
    m=Shape()
    # Fan the canes out from one root system, with irregular gaps along the silhouette.
    for i in range(4 if far else 8):
        a=i*2.4
        base=direction(a)*rand(13,55)-Z*85
        lean=direction(a+.35)*rand(59,213)
        height=rand(765,1260)
        radius=rand(3.98,7.13)
        pigment=tint(rng.choice([0x829041,0xa59243,0x6e762b,0x53682d,0x96a555]))
        def point(t):
            return base+Z*height*t+lean*(t*.52+.48*t**3)+direction(a+1.4)*sin(5*t)*9
        def girth(t): return radius*(1-.91*t**2)
        if far:
            m.tube([point(t) for t in [0,.63,1]],[radius*1.5,radius,1.4],pigment,sides=4)
        else:
            # Highlight each raised node and retain a dark sheath scar below it.
            last=0
            for k,t in enumerate(np.linspace(.093,1,21)):
                for dt,w,lum in [(-.003,1,.77),(-.002,1.085,.36),(0,1.12,1.68),(.0014,1.02,1.04)]:
                    for j in range(8):
                        theta=tau*j/8
                        q=t+dt
                        if k==0 and dt==-.003: q=0
                        q+=.00071*sin(2*theta+.7*k)+.004*sin(k*.78+i) if k and k<20 else 0.
                        c=pigment*lum*(1+.19*cos(theta*3)+.07*sin(5*theta+k))
                        c=c*(.87+.13*cos(k*.46+i)) if dt else c*np.array([1.38,1.09,.82])
                        # Dark, weathered culm bases and an ochre sheath scar.
                        c*=.49+.51*min(1.,max(0.,(q-.057)*9.7))
                        if i==3: c*=np.array([1.29,.84,.64])
                        idx=m.v(point(q)+direction(theta)*girth(q)*w,c,7,(theta,q*6))
                        if last:
                            nxt=idx+1 if j<7 else idx-7
                            m.quad(idx-8,nxt-8,nxt,idx)
                    last+=1
        if not far:
            # Short, tapered adventitious roots from low nodes disappear
            # into the slope. Keep the tips below the base even on steep banks.
            for k in range(4):
                radial=direction(a+k*2.4)
                p=point(.093)+radial*radius*.68
                m.tube([p,p+radial*4.-Z*3.7,point(.043)+radial*radius*2.3],
                       [1.18,.91,.39],tint(0x66462c),WOOD,4)
            # Remnants of the papery sheath, peeling away at individual nodes.
            # Lower leaf fans from slender side shoots diverging at a node.
            for ix in range(2):
                t=.093+(3+(i%3)+ix*3)*.907/20
                ray=direction(a+.9+ix*2.43)
                start=point(t)+ray*girth(t)
                tip=start+ray*(24.+18.*sin(i*1.2))+Z*(29.+14.*cos(a))
                m.tube([start,tip],[.65,.19],pigment,7,4,wind=.19)
                for leaf in range(8):
                    d=direction(a+.3+ix*2.43+leaf*.34)
                    o=start+(tip-start)*(.31+.096*leaf)
                    m.leaf(o,d*(15+8*cos(4.6*leaf+i))-Z*(4.+8.*sin(i+leaf)),np.cross(Z,d),
                           Z*6,1.31+.46*sin(leaf),tint(0x6d9532)*(.78+.3*sin(leaf*4.+i)),3,.04,.3,False)
            for node in range(2+i%3,14,6):
                t=.093+node*.907/20+.004*sin(node*.78+i)
                n=direction(i*1.21+node*1.7)
                side=np.cross(Z,n)
                p=point(t)+n*girth(t)*1.05
                m.leaf(p,n*5.+Z*(10+3*sin(node)),side,n*1.8,1.91,
                       tint(0xb08c59),4,.0,.04,False)
        for j in range(5 if far else 12):
            t=.34+.65*(j+rand(.1,.95))/(5 if far else 12)
            origin=point(t)
            d=direction(a+2.4*j+rand(-.55,.55))
            end=origin+d*rand(71,172)+Z*rand(19,122)
            middle=origin*.42+end*.58+Z*21
            if not far: m.tube([origin,middle,end],[1.75,1,.23],pigment,sides=4,wind=.25)
            color=tint(rng.choice([0x658228,0x889b30,0x456623,0x4e772c,0x98ae42]))*rand(.54,1.1)
            for k in range(4 if far else 17):
                f=rand(0,1)
                p=(1-f)*middle+f*end
                ray=rotate(Z,rand(-1.6,1.6))@d
                m.leaf(p,ray*rand(23,67)+Z*rand(-46,24),np.cross(Z,ray),Z*rand(6,16),
                       20 if far else rand(2.9,6.6),color*rand(.66,1.33),2+int(not far),.22,.72,False)
    return m

def cinnamon(far=False):
    m=Shape()
    bark=tint(0xb87e52)
    trunk=[Z*h+direction(i*.83)*i*4 for i,h in enumerate([-56,90,236,384,572,719,833])]
    m.tube(trunk,[26,16,12,10,7,4,1.8],bark,WOOD,5 if far else 13,repeat=1.8)
    if not far:
        for i in range(6):
            d=direction(i*2.4)
            s=np.cross(Z,d)
            m.tube([d*21+Z*17,d*36+Z*5,d*61+s*12+Z*2,d*80+s*11-Z*5,d*102+s*27-Z*23],
                   [5.,4.,3.7,1.9,.23],bark*.85,WOOD,5)
            # Continue the root below the steepest permitted hillside and taper the buried tip.
            m.tube([d*83-Z*143,d*68-Z*38,d*40-Z*4,d*22+Z*21,Z*89+d*10],
                   [1.2,4.5,8,9,7],bark,WOOD,6,cap=True)
    for i in range(11 if far else 16):
        t=i/(11 if far else 16)
        d=direction(i*2.4)
        start=trunk[int(t*3.99)+2]
        end=start+d*(238-145*t**3)*rand(.65,1.14)+Z*rand(82,194)
        m.tube([start,start*.54+end*.46-Z*21,end],[6.3,4.8,1.6],bark,WOOD,4 if far else 7)
        for j in range(3 if far else 9):
            ray=direction(j*2.4+i)
            tip=end+ray*rand(52,138)+Z*rand(-36,111)
            if not far: m.tube([end,tip],[1.7,.52],bark,WOOD,4,wind=.14)
            flush=not far and rng.random()<.095
            shade=tint(rng.choice([0x2d5927,0x44742b,0x538431,0x466f29,0x78953d]))*rand(.54,1.07)
            # Opposite glossy blades. Copper-coloured growth on the ends of some shoots.
            for k in range(6 if far else 24):
                f=(k//2+1)/(3 if far else 12)
                q=end*(1-f)+tip*f
                side=rotate(Z,(1 if k%2 else -1)*rand(.32,1.86))@ray
                c=tint(0xae5228) if flush and f>.79 else shade
                m.leaf(q,side*rand(27,66)+Z*rand(-19,34),np.cross(Z,side),Z*rand(4,14),
                       35 if far else rand(9,17),c*rand(.7,1.21),2 if far else 3,.14,.47,False,cluster=far)
    return m

def thicket():
    m=Shape()
    for j in range(6):
        d=direction(2.4*j)
        top=d*rand(63,157)+Z*rand(95,255)
        m.tube([-Z*61,top*.56-Z*39,top],[9,5,2],tint(0x745331),WOOD,4)
        for k in range(18):
            v=direction(2.4*k)
            q=top+direction(rand(0,tau))*rand(0,66)+Z*rand(-63,37)
            pigment=tint(rng.choice([0x294b23,0x315523,0x395b28,0x436d29,0x405e18]))*rand(.61,1.16)
            reach=rand(21,49)
            drop=rand(5,27)
            bend=rand(7,24)
            width=rand(6,14)
            side=np.cross(Z,v)
            m.tube([top,q],[1.1,.64],tint(0x63432e),WOOD,3)
            for sign in (-1,1):
                m.leaf(q,(v+.54*sign*side)*reach-Z*drop,side-.54*sign*v,
                       Z*bend,width,pigment*(.91+.11*sign),4,.13,.31,False)
    return m

def distant_clump(low=False):
    """Keep the green silhouette of a slope without the nearby leaf count."""
    m=Shape()
    for i in range(1 if low else 5):
        end=Z*56 if low else direction(i*2.4)*rand(61,141)+Z*rand(120,241)
        if not low: m.tube([-Z*110,end],[11,5],tint(0x795635),WOOD,3)
        for k in range(8 if low else 9):
            f=direction(k*2.4)
            shade=tint(rng.choice([0x2f5323,0x496725,0x455d22,0x436932]))*rand(.61,1.08)
            if low:
                # Two slim, overlapping fans keep the broken outline of
                # nearby ferns. Use the same two draws for a stable canopy.
                reach=rand(47,108)*f+Z*rand(32,121)
                side=np.cross(Z,f)
                m.leaf(end-Z*62,reach,side,Z*39,17,shade,3,0,.3,False)
                m.leaf(end-Z*59,reach*.72+side*21,side,Z*28,13,shade*.87,2,0,.24,False)
            else:
                m.leaf(end-f*50+Z*rand(-43,49),f*rand(148,214)-Z*rand(32,118),np.cross(Z,f),
                       Z*rand(18,62),rand(51,77),shade,2,.1,.56,False)
    return m

def coastal_palm():
    # A forked silhouette reads as fronds even from the other side of a channel.
    m=Shape()
    top=X*125+Z*754
    m.tube([-Z*78,Z*215+X*12,Z*524+X*53,top],[21,19,17,16],tint(0xb0a28c),WOOD,6)
    for j in range(13):
        d=direction(j*2.4)
        side=np.cross(Z,d)
        length=rand(244,359)
        drop=-187+j*29
        c=tint(rng.choice([0x71962d,0x4a732d,0x547e2a]))*(.69+j*.04)
        def tip(t): return top+d*(length*t)+Z*(drop*t+145*sin(2.91*t))
        m.leaf(top,tip(1)-top,side,Z*132,24,c,5,.01,.62,False)
        for k in range(6):
            t=.09+.139*k
            for s in (-1,1):
                p=tip(t)
                m.leaf(p,d*73+side*(s*rand(51,82))-Z*rand(27,65),d,Z*21,21,c,2,.1,.58,False)
    return m
