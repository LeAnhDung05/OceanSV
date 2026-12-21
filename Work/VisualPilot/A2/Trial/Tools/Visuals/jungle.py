"""Baked variants for the canopy, palms and tropical understory."""
from geometry import *

def palm(variant,far=False):
    m=Shape()
    h=[725,870,630][variant]
    tilt=[120,160,76][variant]
    stem=lambda t:X*(tilt*t*t)+Y*(29*sin(t*3.2))+Z*(t*h-38)
    n=9 if far else 34
    m.tube([stem(i/n) for i in range(n+1)],
           [14+7*(1-i/n)+12*(1-i/n)**14+1.3*sin(i*2.1) for i in range(n+1)],
           tint(0xdac9af),WOOD,7 if far else 15,repeat=.98)
    top=stem(1)
    if not far:
        for i in range(12):
            m.tube([top-Z*64,top+direction(i*2.4)*29-Z*rand(11,42)],[15,5],tint(0x875126),WOOD,6)
        for i in range(7):
            m.ellipsoid(top+direction(i*2.4)*31-Z*rand(35,69),[11,11,16],tint(rng.choice([0xb29d3c,0x7e8821,0x936326])),sides=10,bands=7)
    for i in range(12 if far else 17):
        t=i/(11 if far else 16)
        a=i*2.398+variant+rand(-.13,.13)
        along=direction(a)
        side=direction(a+pi/2)
        fall=370*t-187+rand(-24,24)
        reach=rand(324,421)*(1-.54*t*t)
        color=tint(rng.choice([0x7b992d,0x4f8029,0x698f29,0x537b20,0x769429]))*(.57+t*.59)
        if i==0: color=tint(0xa47732)
        def rib(u):
            return top+along*(reach*u)+Z*(fall*u+142*sin(u*pi*.91))+side*(u*u*36)
        if far:
            m.leaf(top,rib(1)-top,side,Z*132,58,color,6,.02,1)
            continue
        m.tube([rib(k/10) for k in range(11)],[5-k*.43 for k in range(11)],tint(0x90a03f),LEAF,5,1)
        # Separate leaflets let the canopy cast broken shadows on the sand.
        for j in range(21):
            u=.07+j*.044
            for sign in (-1,1):
                width=rand(6.7,10)
                length=(21+65*sin(u*pi)**.64)*rand(.82,1.11)
                blade=side*(sign*length)+along*rand(32,57)-Z*length*rand(.50,1.05)
                m.leaf(rib(u),blade,along*sign,Z*rand(9,18),width,color*rand(.80,1.22),3,u,u+.12,False)
    return m

def fern():
    m=Shape()
    for j in range(9):
        f=direction(j*2.4)
        s=np.cross(Z,f)
        h=rand(14,67)
        length=rand(45,89)
        def stem(t): return f*length*t+Z*(h*t+26*sin(pi*t))
        c=tint(rng.choice([0x91b838,0x47852a,0x507f2a]))
        m.tube([stem(i/5) for i in range(6)],[.72,.6,.55,.4,.32,.18],c,LEAF,4,.3)
        for i in range(9):
            t=.15+i*.095
            for k in (-1,1):
                m.leaf(stem(t),f*9+s*(k*(18-13*t))+Z*2,f*k,Z*2,3.25,c,3,.3*t,.3*t+.043,False)
    return m

def ginger(flowers):
    m=Shape()
    for j in range(14):
        f=direction(j*2.4+rand(-.14,.14))
        s=np.cross(Z,f)
        h=rand(18,53)+j*4.2
        p=f*rand(10,30)+Z*h*.46
        col=tint(rng.choice([0x366622,0x447824,0x2a5f25,0x76a02d]))
        m.tube([-Z*8,p],[1.18,.7],col,LEAF,5,.12)
        m.leaf(p,f*rand(26,75)+Z*(h*.76-19),s,f*(-6)+Z*rand(15,32),rand(9,17),col,8,.12,.43)
    if flowers:
        for j in range(3):
            p=direction(j*2.4)*31+Z*rand(84,117)
            m.tube([ORIGIN,p],[1.3,.94],tint(0x71802a),LEAF,5,.14)
            for i in range(8):
                f=direction(j+.2*i+i*pi)
                m.leaf(p+Z*i*4,f*(18-i*1.33)+Z*14,np.cross(Z,f),-Z*4.6,4.2,
                       tint(0xd5360e if i<6 else 0xf69918),8,.14,.18)
    return m

def canopy(far=False):
    m=Shape()
    top=Z*1350+X*55
    m.tube([-Z*45,Z*130,-X*49+Z*570,X*15+Z*895,top],[84,42,33,25,14],tint(0x918573),WOOD,8 if far else 14)
    for i in range(7):
        a=i*2.4
        d=direction(a)
        end=top+d*rand(260,430)-Z*rand(-130,220)
        m.tube([Z*(810+62*i),end-d*121-Z*150,end],[23,11,3],tint(0x897b69),WOOD,7,cap=True)
        if not far:
            m.tube([Z*245,Z*34+d*79,d*143-Z*203],[35,26,4],tint(0x8d845c),WOOD,9,cap=True)
            if i%2==0:
                m.tube([end-Z*(j*86)+X*(sin(j)*13) for j in range(10)],
                       [3-.22*j for j in range(10)],tint(0x49702a),PAINT,5,.5)
        for j in range(9 if far else 22):
            f=direction(rand(0,tau))
            p=end+direction(j*2.4)*rand(0,120)+Z*rand(-47,95)
            c=tint(rng.choice([0x23522d,0x376b27,0x598236,0x52732b]))
            m.leaf(p-f*90,f*rand(153,267)-Z*83,np.cross(Z,f),Z*53,68 if far else 47,c,3,.14,.82,False,cluster=True)
    return m

def rock():
    m=Shape()
    m.ellipsoid(ORIGIN,[62,48,34],tint(0x726958),STONE,15,9,jitter=.083)
    for vertex in m.vertices:
        x,y,z=vertex[:3]
        vertex[2]=min(z,25)+3.1*sin(x*.05)+1.9*cos(y*.095)
        if z>8 and x+y<4:
            vertex[-3:]=tint(0x606233)*rand(.81,1.05)
    return m

def tuft():
    m=Shape()
    for k in range(28):
        a=rand(0,tau)
        origin=direction(a)*rand(0,33)-Z*4
        f=direction(a+rand(-.72,.72))
        h=rand(18,52)
        col=tint(rng.choice([0x668333,0x71923b,0x9fa551,0x557228]))
        # Retain the seeded locations of all stems, but resolve the tip
        # of each blade as a smooth arc with a slight longitudinal twist.
        span,bow,width=rand(7,38),rand(6,17),rand(.36,.94)
        side=np.cross(Z,f)
        for j,t in enumerate((0.,.26,.47,.64,.78,.9,1.)):
            arc=4.*t*(1.-t)
            p=origin+f*span*(.27*t+.73*t*t)+Z*(.78*h*t+bow*arc)
            twist=t*(.28+.94*sin(k*9.7))
            radius=width*(.54+.59*sin(pi*t**.69))*(1.-.76*t**4)
            d=radius*(side*cos(twist)+f*sin(twist))
            pigment=col*(.25+.98*t)
            if j<6:
                ix=m.v(p-d,pigment*.83,LEAF,(0,t),.14*t*t)
                m.v(p+d,pigment*1.09,LEAF,(1,t),.14*t*t)
                if j: m.quad(ix-2,ix-1,ix+1,ix)
            else:
                ix=m.v(p,pigment,LEAF,(.5,1.),.15)
                m.indices.append((ix-2,ix-1,ix))
    return m

def climber():
    """Twin lianas over a buttress and a nest of epiphytes on one side of the trunk."""
    m=Shape()
    for j in range(2):
        points=[]
        for i in range(26):
            a=.34*i+j*2.9
            t=i/25
            r=43+56*(1-t)**11
            p=direction(a)*r+Z*(i*23-4)-X*(42*t)
            points.append(p)
            if i%3!=0:
                for sign in (-1,1):
                    side=direction(a+pi/2)
                    f=side*sign*rand(18,36)+direction(a)*16-Z*rand(12,26)
                    m.leaf(p,f,unit(np.cross(Z,f)),Z*7,rand(6,12),tint(0x548227),4,.01,.085)
        m.tube(points,[3.3-1.4*i/25 for i in range(26)],tint(0x485d26),PAINT,5)
    for i in range(15):
        angle=i*2.4
        m.leaf(X*39+Z*210,direction(angle)*rand(33,68)+Z*(i*6-41),direction(angle+pi/2),
               Z*28,rand(4,8),tint(0x6f962c),6,0,.23)
    return m
