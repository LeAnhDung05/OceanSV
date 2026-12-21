"""Bake finger poses from the MIT-licensed WebXR hand. Values in centimetres."""
from geometry import *
import json

def read_hand():
    data=(ROOT/'Tools/ArtSource/right.glb').read_bytes()
    size=struct.unpack_from('<I',data,12)[0]
    gltf=json.loads(data[20:20+size])
    def accessor(i):
        a=gltf['accessors'][i]
        v=gltf['bufferViews'][a['bufferView']]
        offset=28+size+v.get('byteOffset',0)+a.get('byteOffset',0)
        return np.frombuffer(data,{5126:'<f4',5123:'<u2',5121:'B'}[a['componentType']],
                             count={'VEC3':3,'VEC4':4,'SCALAR':1}[a['type']]*a['count'],
                             offset=offset).reshape(a['count'],-1)
    joint=np.array([v['translation'] for v in gltf['nodes'][:25]])
    def local(pts):
        return (pts-joint[0])[:,[1,0,2]]*[-100,100,-100]
    return local(accessor(0)),local(joint),accessor(3),accessor(4),accessor(5).reshape(-1,3).astype(int)

# Each grip and its prop are authored about the same cylindrical or ellipsoidal surface.
# (centre of grip in palm space, shaft direction, radius in cm, absolute joint angles)
profiles={
    'Axe':([8.28,-3.36,.06],[.217,.105,1],1.55,[-61,-144,-208]),
    'Hammer':([8.23,-3.54,0],[.195,.114,1],1.86,[-56,-137,-196]),
    'Spear':([8.16,-3.22,.08],[.21,.088,1],1.395,[-63,-148,-210]),
    'Cooked':([7.91,-2.95,0],[.19,.074,1],1.19,[-65,-151,-216]),
    'Coconut':([8.34,-9.48,0],[0,0,1],7.34,[-18,-48,-72])
}

def grip_space(name):
    c,a,r,_=profiles[name]
    return np.array(c),unit(np.array(a)),r

def contact(p,name):
    center,axis,r=grip_space(name)
    q=p-center
    if name=='Coconut':
        normal=q/[r,r,8.15]
        return (np.linalg.norm(normal,axis=1)-1.)*r, q/np.maximum(1e-6,np.linalg.norm(normal,axis=1)[:,None]*r)
    radial=q-np.outer(q@axis,axis)
    dist=np.linalg.norm(radial,axis=1)
    return dist-r, radial/np.maximum(1e-6,dist[:,None])

def pose(grip):
    if grip is True: grip='Axe'
    if grip=='food': grip='Coconut'
    pos,joint,bones,weights,faces=read_hand()
    matrices=np.repeat(np.eye(3)[None],25,axis=0)
    target=joint.copy()
    for k,base in enumerate([6,11,16,21]):
        for t in range(3):
            b=base+t
            angle=(profiles[grip][3] if grip else [-14,-42,-59])[t]
            angle-=k*(4 if not grip else 1.44)
            if grip=='Coconut': angle+=(-8,-8,-1,1)[k]
            axis=joint[b+1]-joint[b]
            side=unit(np.cross(axis,Y))
            src=np.column_stack((unit(axis),np.cross(side,unit(axis)),side))
            dst=rotate(Y,(k-1.45)*(.026 if grip and grip!='Coconut' else .089))@rotate(Z,angle*pi/180)
            matrices[b]=dst@src.T
            target[b+1]=target[b]+matrices[b]@axis
        if grip and grip!='Coconut':
            # The index and middle close around the far side, while the shorter
            # little finger must not be driven through the near side of the shaft.
            js=target[base+1:base+4]
            dist,normal=contact(js,grip)
            padding=np.array([1.04,.935,.78])*(1.-.057*k)
            js+=np.clip(padding-dist,-.77,.57)[:,None]*normal
            for b in range(base,base+3):
                src=unit(matrices[b]@(joint[b+1]-joint[b]))
                dst=unit(target[b+1]-target[b])
                matrices[b]=rotate(np.cross(src,dst),np.arccos(np.clip(src@dst,-1.,1.)))@matrices[b]
        matrices[base+3]=matrices[base+2]
    # Oppose the thumb at the base then curl the distal phalanx across the index finger.
    for i in range(1,4):
        if grip=='Coconut':
            rot=rotate(Z,[-.17,-.48,-.70][i-1])@rotate(Y,[-.26,-.03,.30][i-1])
        elif grip:
            # Opposition depends on shaft diameter. The thumb pad meets the
            # folded index without sliding through it on the thicker mallet.
            squeeze=(1.64-grip_space(grip)[2])
            rot=rotate(Z,[-.23+.21*squeeze,-.45+.29*squeeze,.22+.16*squeeze][i-1])
            rot=rot@rotate(Y,[.19,.78+.084*squeeze,1.63+.26*squeeze][i-1])
        else:
            rot=rotate(Y,[.09,.28,.6][i-1])@rotate(Z,.08)
        if grip in ('Axe','Spear') and i==3:
            # Flex the terminal joint toward the curled index, independent
            # of the opposition of the metacarpal at the base of the thumb.
            rot=rotate(Y,.36 if grip=='Axe' else .29)@rot
        matrices[i]=rot
        target[i+1]=target[i]+rot@(joint[i+1]-joint[i])
    matrices[4]=matrices[3]
    skinned=np.einsum('...ij,...j->...i',matrices[bones],pos[:,None]-joint[bones])+target[bones]
    posed=(skinned*weights[:,:,None]).sum(1)
    # The source has UV seams. Weld coincident bind positions before relaxing the mesh.
    _,first,merged=np.unique(np.round(pos,3),axis=0,return_index=True,return_inverse=True)
    posed=posed[first]
    faces=merged.reshape(-1)[faces]
    # Subdivide and smooth the posed mesh with one Loop-style relaxation step.
    edges=np.vstack([faces[:,[0,1]],faces[:,[1,2]],faces[:,[2,0]]])
    edges,inv=np.unique(np.sort(edges,axis=1),axis=0,return_inverse=True)
    ab,bc,ca=(inv.reshape(3,-1)+len(posed))
    a,b,c=faces.T
    faces=np.vstack([np.stack(t,1) for t in ((a,ab,ca),(b,bc,ab),(c,ca,bc),(ab,bc,ca))])
    posed=np.vstack([posed,posed[edges].mean(1)])
    total=np.zeros_like(posed)
    count=np.zeros((len(posed),1))
    for i in range(3):
        np.add.at(total,faces[:,i],posed[faces[:,(i+1)%3]]+posed[faces[:,(i+2)%3]])
        np.add.at(count,faces[:,i],2)
    p=posed*.63+.37*total/np.maximum(1,count)
    # Restore the fleshy pads of the fingers after bending and subdivision.
    for tip in (4,9,14,19,24):
        along=unit(target[tip]-target[tip-1])
        diff=p-target[tip]
        radial=diff-np.outer(diff@along,along)
        influence=np.clip(1.9-np.linalg.norm(diff,axis=1),0,1)
        p+=radial*influence[:,None]*(.22 if tip==4 else .16)
        if grip and grip!='Coconut':
            # Close the distal pad until it just meets the shaft or the folded index finger.
            gap,n=contact(p,grip)
            region=influence>.77
            if region.any():
                correction=np.clip(gap[region].min()+(.035 if tip!=4 else -.24),0,.76)
                p-=influence[:,None]*n*correction
    if grip and grip!='Coconut':
        # Restore lost cross-section where the three skinning influences meet.
        # Use each finger's own bent centreline to keep the pads separate.
        radii=np.array([1.02,.96,.89,.83])
        dist=np.full(len(p),1.e4)
        offset=np.zeros_like(p)
        for k,base in enumerate((6,11,16,21)):
            for i in range(base,base+3):
                along=target[i+1]-target[i]
                ratio=np.clip((p-target[i])@along/(along@along),0.,1.)
                diff=p-target[i]-np.outer(ratio,along)
                radius=np.linalg.norm(diff,axis=1)
                relevant=radius<dist
                dist[relevant]=radius[relevant]
                gain=np.clip((radii[k]-radius)*.65,0,.245)*np.clip((1.65-radius)*1.34,0,1)
                offset[relevant]=(diff*gain[:,None])[relevant]
        p+=offset
    if grip:
        before=p.copy()
        # Compress the pads against the handle after skinning. Project the contact area,
        # keeping the back of the hand and the open wrist boundary untouched.
        # The palmar web can lie past the axis under linear skinning. Keep it on the
        # palm side rather than allowing triangles to fold through the shaft.
        if grip!='Coconut':
            c,a,r=grip_space(grip)
            if grip in ('Axe','Spear'):
                # Tuck the middle and ring knuckles in around a narrow handle.
                flex=lambda j: np.exp(-.42*np.sum((p-target[j])**2,axis=1))
                p-=np.outer(.32*flex(11)+.23*flex(16),basis(a,X)[:,1])
            cross=p-c-np.outer((p-c)@a,a)
            # Widen the MCP arc along a continuous direction across the web.
            x=cross[:,0]
            soft=(.5+.5*np.tanh(x/.67))*np.pi
            hint=np.column_stack((-np.cos(soft),np.sin(soft),np.zeros_like(x)))
            amount=np.clip(1.-np.linalg.norm(cross,axis=1)/r,0,1)
            amount*=np.clip((cross[:,1]+1.42)/.93,0,1)
            p+=hint*amount[:,None]*r*1.23
        gap,n=contact(p,grip)
        pressure=(.84 if grip in ('Axe','Spear') else .69)
        offset=np.maximum(-gap+.013,0)-np.maximum(0.,.18-abs(gap-.2))*pressure
        p+=offset[:,None]*n
        if grip=='Coconut':
            p[:,1]=np.maximum(p[:,1],-9.41)
        # Relax the contact neighbourhood on the surface rather than stretching
        # a single triangle across the concave side of a curled finger.
        bias=.81*np.clip(1-gap/.68,0,1)[:,None]
        for _ in range(10):
            total.fill(0)
            for i in range(3):
                np.add.at(total,faces[:,i],p[faces[:,(i+1)%3]]+p[faces[:,(i+2)%3]])
            p+=bias*(total/np.maximum(1,count)-p)
            d,n=contact(p,grip)
            p+=np.maximum(0,.034-d)[:,None]*n
        if grip!='Coconut':
            # Refit each pad separately after relaxation. A palm-wide minimum
            # hides a floating middle or little finger. Fade toward the knuckle.
            for tip in (9,14,19,24):
                reach=np.linalg.norm(p-target[tip],axis=1)
                dist,nrm=contact(p,grip)
                patch=reach<1.
                if not patch.any(): continue
                close=np.clip(dist[patch].min()-.035,0.,.30)
                w=np.clip((1.77-reach)/.77,0.,1.)
                w=w*w*(3.-2.*w)
                p-=nrm*(np.minimum(close*w,np.maximum(0.,dist-.034)))[:,None]
            if grip in ('Axe','Spear'):
                # Transfer bind weights to the welded mesh and all new edge vertices.
                # Resolve the thumb pad against the *outside of the index*, in
                # handle space. Moving every finger onto the shaft causes overlap.
                def digit(lo,hi):
                    w=(weights*((bones>=lo)&(bones<=hi))).sum(1)[first]
                    return np.r_[w,w[edges].mean(1)]
                thumb=digit(2,4)
                index=digit(6,9)
                # Adduct the shorter fingers around the cylindrical grip. The
                # heel of the palm and base of the thumb stay at rest. Work
                # along the handle so these changes preserve pad contact.
                adduct=.218*digit(11,14)+.523*digit(16,19)+.929*digit(21,24)
                palm=(p-c)@basis(a,X)
                weight=np.clip((3.87-palm[:,1])/2.35,.14,1.)
                p+=np.outer(adduct*weight,a)
                # Carry the proximal joints with their pads, then settle the
                # inside arc of the three shorter digits around the wood. A
                # smooth falloff preserves the prominence of the outer joints.
                for pip,shift in [(12,.218),(17,.523),(22,.929)]:
                    target[pip]+=shift*a
                gap,normal=contact(p,grip)
                inside=np.clip((palm[:,0]-.37)/.85,0.,1.)
                fold=(.113*digit(11,14)+.149*digit(16,19)+.258*digit(21,24))
                depth=np.maximum(0.,gap-.036)
                squeeze=fold*inside*np.clip(1.17-gap*.62,0.,1.)
                p-=normal*np.minimum(depth,squeeze)[:,None]
                # Tendons sit proud over the metacarpals. Blend into the wrist.
                radial=p-c-np.outer((p-c)@a,a)
                dist=np.linalg.norm(radial,axis=1)
                ridge=np.maximum(0,np.cos(3.46*(palm[:,2]-.48)+.18*palm[:,0]))**4
                lift=.087*ridge*np.exp(-.098*(palm[:,0]+1.2)**2)*np.clip((palm[:,1]-2.35)*1.6,0.,1.)
                p+=radial*(lift/np.maximum(.001,dist))[:,None]
                frame=basis(a,X)
                local=(p-c)@frame
                patch=(thumb>.10)&(local[:,0]>-2.3)&(local[:,1]<-1.48)
                folded=local[(index>.73)&(local[:,1]<-.9)]
                delta=local[patch,None,:]-folded[None,:,:]
                lateral=delta[:,:,0]**2+delta[:,:,2]**2
                envelope=(delta[:,:,1]-.92*lateral).max(1)+.036
                flex=np.clip((local[patch,0]+2.3)/1.95,0.,1.)*thumb[patch]
                pressure=np.maximum(0.,envelope)
                # Ease back the whole distal phalanx first. Locally flatten
                # what remains of the pad at the point of contact.
                shift=.48*pressure[(flex>.84)&(local[patch,1]<-2.)].max()*flex
                shift+=np.maximum(0.,pressure-shift)*thumb[patch]
                p[patch]-=shift[:,None]*frame[:,1]
                # Compress the fleshy pad outside the contact contour. It
                # flattens over the finger instead of protruding like a hook.
                outer=(p-c)@frame
                squash=thumb*np.clip((outer[:,0]+1.4)/1.42,0.,1.)
                p+=np.outer(squash*np.maximum(0.,-outer[:,1]-r-2.31)*.41,frame[:,1])
            # Carry the nail beds with the same compression as the pads.
            for tip in (4,9,14,19,24):
                zone=np.linalg.norm(before-target[tip],axis=1)<.97
                if zone.any():
                    target[tip-1:tip+1]+=np.median((p-before)[zone],axis=0)
        # Move the distal nail frame with the projected pad, including the little
        # finger of the hand cupping the fruit.
        if grip=='Coconut':
            for tip in (4,9,14,19,24):
                zone=np.linalg.norm(before-target[tip],axis=1)<1.08
                if zone.any():
                    target[tip-1:tip+1]+=np.median((p-before)[zone],axis=0)
    return p,faces[:,::-1],target

def hand(grip=False,left=False):
    m=Shape()
    p,faces,joints=pose(grip)
    if grip in ('Axe','Spear'):
        # Compress only the inner surface of the thumb web and palm.
        # Preserve the skeleton, nail beds and the clearance at every fingertip.
        center,axis,radius=grip_space(grip)
        gap,normal=contact(p,grip)
        local=(p-center)@basis(axis,X)
        root=np.clip((-.19-local[:,0])/1.24,0.,1.)
        thenar=np.exp(-.17*(local[:,2]-1.96)**2)*root
        pressure=np.clip((.83-gap)*2.12,0.,1.)*thenar
        slack=np.maximum(0.,gap-.036)
        p-=normal*np.minimum(slack,pressure*(.26 if grip=='Spear' else .185))[:,None]
    shade=np.clip(contact(p,grip)[0]/1.07,0.,1.) if grip else np.ones(len(p))
    for q,ao in zip(p,shade):
        knuckle=min(np.linalg.norm(q-joints[i]) for i in [6,7,11,12,16,17,21,22])
        t=min(1,max(0,.19-q[1]*.21))
        pigment=tint(0xb97855)*(1-t)+tint(0xd89672)*t
        pigment*=1+np.array([.04,-.115,-.113])*np.exp(-.56*knuckle**2)
        stain=.94+.058*sin(q[2]*3.62+q[0]*2.11)*cos(q[1]*2.91)+.038*cos(q[0]*6.7+q[2]*3.4)
        if q[1]>.41 and q[0]<9:
            stain*=.86+.12*cos(q[0]*.71+q[2]*.63)
        # Creases at the interphalangeal joints follow the posed digits.
        # Darken the sides of the folds, with lighter skin over each tendon.
        if grip in ('Axe','Spear'):
            for k in (3,7,8,12,13,17,18,22,23):
                v=q-joints[k]
                if v@v>2.26: continue
                axis=unit(joints[k+1]-joints[k-1])
                t0=axis@v+.048*sin(6*q[2]+2*q[0])
                stain*=1.-.20*np.exp(-145*t0*t0)-.098*np.exp(-192*(t0-.195)**2)
            stain*=1.+.063*sin(q[2]*3.38+.7*sin(q[0]*1.48))*np.exp(-.056*(q[0]-5.8)**2)
            metacarpal=np.exp(-.104*(q[0]-4.4)**2)*np.clip(q[1]*.68,0.,1.)
            vein=np.exp(-7.3*(q[2]-.51*sin(q[0]*.77)+.66)**2)
            pigment*=1.+metacarpal*vein*np.array([-.115,.014,.047])
        m.v(q,pigment*stain*(.36+.64*ao),SKIN,(q[0]*.2,(q[1]+q[2])*.2))
    m.indices.extend(faces)
    # Project a curved nail patch onto dorsal triangles. A patch follows the final
    # phalanx even after the pad has flattened against the handle.
    for tip in [4,9,14,19,24]:
        along=unit(joints[tip]-joints[tip-1])
        normal=unit(np.cross(Z,along))
        if tip==4: normal=unit(-Y+.21*Z) if grip else unit(-Y+.32*Z)
        cross=unit(np.cross(along,normal))
        normal=unit(np.cross(cross,along))
        anchor=joints[tip]+(-.245 if tip==4 else -.055)*along
        local=(p-anchor)@np.column_stack((along,cross,normal))
        region=local[faces]
        region=region[(np.linalg.norm(region.mean(axis=1),axis=1)<1.66)]
        def dorsal(x,y):
            a,b,c=region.transpose(1,0,2)
            u,v=b-a,c-a
            d=u[:,0]*v[:,1]-u[:,1]*v[:,0]
            d=np.where(abs(d)<1.e-10,1.e-10,d)
            alpha=((x-a[:,0])*v[:,1]-(y-a[:,1])*v[:,0])/d
            beta=((y-a[:,1])*u[:,0]-(x-a[:,0])*u[:,1])/d
            valid=(alpha>=0)&(beta>=0)&(alpha+beta<=1)
            distances=(a[:,2]+alpha*u[:,2]+beta*v[:,2])[valid]
            return max((h for h in distances if .08<h<1.19),default=.045)
        nail_start=len(m.vertices)
        for i in range(12):
            t=i/11
            for j in range(9):
                k=(j-4)*.25
                x=(t-.54)*(1.09 if tip==4 else .93)-k*k*(t-.5)*.21
                y=k*(.51 if tip==4 else (.307 if tip==24 else .402))*(1.-.24*(2*t-1)**4)
                h=dorsal(x,y)+.012+.017*(1.-k*k)-.062*(abs(k)**6+(2*t-1)**8)
                color=tint(0xdda387 if i<10 else 0xe1b69c)*(.93+.07*(1-k*k))
                idx=m.v(anchor+x*along+y*cross+h*normal,color,SKIN,(t,k))
                # across = along x normal, so across x along faces the light.
                if i*j: m.quad(idx-10,idx-9,idx,idx-1)
        # Smooth the nail where adjacent dorsal triangles meet at a sharp angle.
        surface=np.array([v[:3] for v in m.vertices[nail_start:]]).reshape((12,9,3))
        for _ in range(2):
            heights=surface@normal
            levels=np.pad(heights,1,mode='edge')
            avg=.25*(levels[1:-1,:-2]+levels[1:-1,2:]+levels[:-2,1:-1]+levels[2:,1:-1])
            surface+=(avg-heights)[:,:,None]*normal*.58
        for v,q in zip(m.vertices[nail_start:],surface.reshape(-1,3)):
            v[:3]=q
    m.ellipsoid(np.array([-1.,0.,0.]), [2.32,2.34,3.26],tint(0xba7954),SKIN,22,14)
    if grip:
        nails=np.array(m.vertices)[len(p):,:3]
        dist,normals=contact(nails,grip)
        for vertex,pt in zip(m.vertices[len(p):],nails+normals*np.maximum(.028-dist,0.)[:,None]):
            vertex[:3]=pt
    # Anatomical forearm taper, with overlapping cuff covering the wrist seam.
    def arm(s):
        if s<.18: return np.array([-.67-31.33*s,0.,0.])
        return np.array([-.67-31.33*s,5.7*(s-.18),-3.8*(s-.18)])
    for j in range(21):
        s=j/20
        for k in range(26):
            a=tau*k/26
            bulge=sin(s*2.5)+.08*cos(a*3+s*3)+.036*sin(7*a+1.28*s)*sin(pi*s)
            q=arm(s)+np.array([0,cos(a)*(2.24+2.51*bulge+.082*sin(5*a-2.2*s)*sin(pi*s)),sin(a)*(3.28+1.69*bulge+.079*cos(6*a-1.1*s)*sin(pi*s))])
            i=m.v(q,tint(0xb87550)*(.92+.064*cos(a)+.043*sin(3*a+4*s)+.029*cos(7*a+s*5.3)),SKIN,(s*5,4*k/26))
            if j:
                j2=i+1 if k<25 else i-25
                m.quad(i-26,i,j2,j2-26)
    # Worn leather binding on the working hand, cord and brass on the off hand.
    for i in range(4):
        start=-3.38+i*(.91 if left else 1.15)
        col=tint([0x5a351b,0x925829,0x6d4528,0x583926][i%4] if not left else [0x294d4a,0xae9258,0x77452a][i%3])
        radius=.54 if left else .64
        points=[np.array([start+.194*sin(a*2+i)+.064*sin(7*a+i*.53),2.67*cos(a),3.59*sin(a)]) for a in np.linspace(0,tau,46)]
        m.tube(points,[radius]*len(points),col,FIBRE,7)
    # The leather wrap has a recessed seam and fine contrasting thread along its edge.
    if not left:
        for j in range(3):
            a0=-2.82+j*1.15
            pts=[np.array([a0+.17*sin(a*2+j),3.14*cos(a),4.02*sin(a)]) for a in np.linspace(0,tau,48)]
            m.tube(pts,[.118]*len(pts),tint(0x362215),FIBRE,6)
        for j in range(16):
            a=tau*j/16
            pts=[np.array([-3.48+.17*sin(a*2),3.43*cos(a+t),4.33*sin(a+t)]) for t in (0,.177)]
            m.tube(pts,[.068,.068],tint(0xbe9564),FIBRE,5)
    if left:
        m.ellipsoid(np.array([-1.8,3.33,.1]),[1.52,.43,1.46],tint(0xb98e40),FIBRE)
        m.ellipsoid(np.array([-1.8,3.62,.1]),[1.13,.32,1.12],tint(0x27666a))
    return transform(m,grip,left)

def basis(z,x):
    z=unit(np.array(z,dtype=float))
    y=unit(np.cross(z,x))
    return np.column_stack((np.cross(y,z),y,z))

def transform(m,grip,left=False,fixed_tool=False):
    # The shaft stays rigid over its entire length, including the second grip.
    mirror=np.diag([1,-1,1]) if left else np.eye(3)
    if grip=='Spear':
        center,axis,_=grip_space(grip)
        heading=unit(np.array([.932,-.832,.174]))
        pos=np.array([42.4,18.3,-13.46])+heading*(37.8 if left else 0)
        forward=[.34,.92,.36] if left else [.12,-.79,.57]
        matrix=basis(heading,forward)@basis(mirror@axis,X).T@mirror
        # Supporting left palm faces up. The rear hand rolls around the
        # shaft into a pronated grip; never twist about the camera origin.
        matrix=rotate(heading,-.142 if left else -.894)@matrix
        wrist=pos-matrix@center
    elif grip=='Coconut':
        matrix=mirror@rotate(Y,-.18)
        wrist=np.array([40.,0.,-13.85])-matrix@grip_space(grip)[0]
    elif grip:
        yaw,tilt,roll={'Axe':(-.21,.087,.204),'Hammer':(-.174,-.123,.302),
                       'Cooked':(-.21,-.061,.27)}[grip]
        matrix=rotate(Z,yaw)@rotate(Y,tilt)@rotate(X,roll)
        wrist=np.array([38.8,22.3,-14.13]) if grip=='Axe' else np.array([36.4,22.2,-13.8])
        if grip=='Axe':
            # Carry the blade and wrist in the same relaxed frame. Keep the index
            # knuckle directly over the palm and the shaft close to vertical.
            center,axis,_=grip_space(grip)
            pivot=wrist+matrix@center
            matrix=rotate(Y,-.294)@rotate(X,-.036)@matrix
            wrist=pivot-matrix@center
        if grip=='Axe' and not fixed_tool:
            # Turn the wrist around the centre of the handle so the index
            # supports the thumb without rotating the cutting edge or pivot.
            center,axis,_=grip_space(grip)
            pivot=wrist+matrix@center
            matrix=matrix@rotate(axis,-.363)
            wrist=pivot-matrix@center
    else:
        matrix=mirror@rotate(Z,-.29)@rotate(Y,-.034)@rotate(X,.67)
        wrist=mirror@np.array([30.8,25.,-27.8])
    if grip in ('Spear','Axe'):
        # Rotate, then translate the arm rings toward the elbow. A simple shear
        # used to turn the wrist band into a flattened ellipse on a deep grip.
        root=wrist+matrix@(-3.8*X)
        elbow=np.array([27.,-34.8,-29.6] if left else ([17.,34.,-31.7] if grip=='Spear' else [16.4,38.1,-25.7]))
        back=matrix@(-X)
        desired=unit(elbow-root)
        cross=unit(np.cross(back,desired))
        bend=np.arccos(np.clip(back@desired,-1.,1.))
    if left: m.indices=[(a,c,b) for a,b,c in m.indices]
    for v in m.vertices:
        q=np.array(v[:3])
        pt=wrist+matrix@q
        if not fixed_tool and q[0]<-3.8 and grip in ('Spear','Axe'):
            t=np.clip((-q[0]-3.8)/28.2,0.,1.)
            # Distribute the remaining deviation across the forearm. Keep
            # both the wrist wrap and the elbow tangent to the centreline.
            ease=t*t*(3.-2.*t)
            turn=rotate(cross,bend*(ease if grip=='Axe' else 1.-(1.-t)**2.3))
            offset=q-q[0]*X-max(0.,(-q[0]-.67)/31.33-.18)*(Y*5.7-Z*3.8)
            tangent=np.linalg.norm(elbow-root)*(.93 if grip=='Axe' else .68)
            pt=root+turn@matrix@offset+(elbow-root)*t+tangent*(back-desired)*t*(1-t)**2
        elif not fixed_tool and q[0]<-3.8:
            # Redirect the forearm below the frame while preserving the contact frame.
            end=np.array([10.,-26. if left else 26.,-35.])
            t=np.clip((-q[0]-3.8)/28.2,0.,1.)
            pt+=(end-wrist-matrix@np.array([-32.,4.674,-3.116]))*(t*(1.09-.09*t))
        v[:3]=pt
    return m

def pair(name):
    m=hand(name)
    other=hand(name,True)
    n=len(m.vertices)
    m.indices.extend(np.array(other.indices)+n)
    m.vertices.extend(other.vertices)
    return m

def shaft(m,name,reach):
    center,axis,r=grip_space(name)
    frame=basis(axis,X)
    def along(t): return center+axis*t
    times=np.linspace(-22 if name=='Spear' else -14,reach,44)
    def radius(t):
        return r+.21*min(1.,max(0.,(-t-7)/5))**2+.13*min(1.,max(0.,(t-reach+10)/7))
    m.tube([along(t) for t in times],[radius(t) for t in times],tint(0xb58457),WOOD,32,repeat=.46,cap=True)
    # Wrapped grip stops, with a lighter strand twisted over the darker binding.
    def cord(t,turns,size):
        pts=[]; edge=[]
        for angle in np.linspace(0,tau*turns,turns*36+1):
            y=t+angle/tau*size*1.86
            d=frame@direction(angle)
            pts.append(along(y)+d*(radius(y)+.66*size))
            edge.append(pts[-1]+.89*size*(d*cos(9*angle)+axis*sin(9*angle)))
        m.tube(pts,[size]*len(pts),tint(0x755033),FIBRE,7)
        m.tube(edge,[size*.28]*len(edge),tint(0xb29061),FIBRE,4)
    cord(-10.5,5,.24)
    if name!='Cooked': cord(reach-12,6,.26)
    if name=='Spear': cord(46.7,3,.23)
    if name=='Spear':
        # Remnants of a split rattan ferrule on either side of the support.
        cord(28.8,4,.169)
        cord(56.4,3,.146)
    return along,axis,frame

def tool(kind,local=False):
    m=Shape()
    reach=89 if kind=='Spear' else (22 if kind=='Hammer' else 24.8)
    along,axis,frame=shaft(m,kind,reach)
    head=along(reach-(3.05 if kind=='Axe' else 4.))
    blade=frame@rotate(Z,-.77 if kind=='Axe' else -.38)
    head_start=len(m.vertices)
    rand=Random(317).uniform
    if kind=='Axe':
        # Tapered stone wedge, flaked edge and a thick poll.
        cuts=[(-12,.16,5.7),(-11,.56,5.78),(-9.25,1.18,5.41),(-5,2.56,4.53),(-2,3.17,4.21),(1,3.25,4.06),(4,2.74,3.63),(6,.84,2.54)]
        for j,(x,w,h) in enumerate(cuts):
            for i in range(22):
                a=i/22*tau
                q=head+blade@np.array([-x-.026*(h*sin(a))**2,-cos(a)*w,-.07*x+h*sin(a)])*rand(.955,1.055)
                idx=m.v(q,tint(0x737470 if j>1 else (0x95978c if j else 0xe4d5bc))*rand(.64,1.18),STONE,(x*.17,a))
                if j:
                    l=idx+1 if i<21 else idx-21
                    m.quad(idx-22,l-22,l,idx)
            if j in [0,len(cuts)-1]:
                for i in range(1,21):
                    a=idx-21
                    m.indices.append((a,a+i+1,a+i) if j==0 else (a,a+i,a+i+1))
    elif kind=='Hammer':
        m.ellipsoid(head,[8.3,4.25,4.7],tint(0x776c5b),STONE,24,15,blade,jitter=.067)
    else:
        for j,(h,w) in enumerate([(-4.,1.8),(0.,3.6),(6.,2.65),(19.,.065)]):
            for i in range(10):
                a=tau*i/10
                idx=m.v(head+h*axis+frame@(X*w*.39*cos(a)+Y*w*sin(a)),tint(0xaaa79b if i%5 in [2,3] else 0x5c605e),STONE,(i/10,h*.1))
                if j:
                    k=idx+1 if i<9 else idx-9
                    m.quad(idx-10,k-10,k,idx)
    # Cross-lash the head with paired, slightly uneven sisal strands.
    if kind!='Spear':
        for j in range(8):
            points=[]
            for a in np.linspace(0,tau,66):
                y,z=(3.14,4.03) if kind=='Axe' else (4.18,4.64)
                points.append(head+blade@np.array([(j//2-1.5)*.68+sin(a)*(-2.4 if j%2 else 2.4),
                   cos(a)*(y+.19*(j%2)),sin(a)*(z+.19*(j%2))]))
            m.tube(points,[.326]*len(points),tint(0xa27a49)*rand(.69,1.09),FIBRE,8)
            for strand in range(2):
                path=[p+blade@np.array([.195*(-1)**strand,.28*cos(a),.28*sin(a)]) for p,a in zip(points,np.linspace(0,tau,66))]
                m.tube(path,[.067]*len(path),tint(0xd1ad78)*rand(.68,1.),FIBRE,5)
    else:
        for h in range(5):
            pts=[along(reach-7+.51*h)+frame@direction(a)*(2.17+.18*h) for a in np.linspace(0,tau,30)]
            m.tube(pts,[.29]*len(pts),tint(0x735236),FIBRE,6)
    if kind=='Axe':
        # Grooved base and tool wear on the two faces of the basalt wedge.
        for index,v in enumerate(m.vertices[head_start:head_start+22*8]):
            band=index//22
            if band<2: v[-3:]=tint(0xc2bca9 if band==0 else 0x999688)
            if band in (2,3,4,5):
                local_point=blade.T@(np.array(v[:3])-head)
                local_point[1]*=.96+.109*sin(2.4*index)
                v[:3]=head+blade@local_point
        # A lighter stone head, including its lashings. Keep the eye at
        # the end of the unscaled shaft and preserve the bevel angle.
        for v in m.vertices[head_start:]:
            local_head=blade.T@(np.array(v[:3])-head)
            v[:3]=head+blade@(local_head*[.732,.86,.705])
    return m if local else transform(m,kind,fixed_tool=True)

def food(fruit,local=False):
    m=Shape()
    if fruit:
        p,_,r=grip_space('Coconut')
        # A pared crown, contrasting coconut flesh, and a recessed drinking hole.
        profile=[(-8.15,.09),(-7.77,2.16),(-7.1,3.63),(-6.,4.97),(-4.,6.39),(-2.,7.12),(0.,r),
            (2.,7.12),(4.,6.39),(5.27,5.59),(6.77,3.24),(7.16,2.33),(7.2,1.67),(6.3,1.55),(6.27,.01)]
        for j,(z,radius) in enumerate(profile):
            for i in range(48):
                a=tau*i/48
                hue=[0x878626,0x8c912d,0x899536,0x718022,0x88922c][i%5]
                if j>=10: hue=0xe4c689 if j==10 else (0xf1dfb5 if j<=12 else 0x43321d)
                pt=p+Z*z+direction(a)*radius
                k=m.v(pt,tint(hue)*(.89+.11*cos(5*a+.4*z)),FIBRE,(i/48,j/14))
                if j:
                    other=k+1 if i<47 else k-47
                    m.quad(k-48,other-48,other,k)
    else:
        along,axis,frame=shaft(m,'Cooked',23.)
        # Three browned pieces on a peeled stick, with char marks and a lime leaf.
        for j in range(3):
            loc=along(9.65+4.32*j)
            form=frame@rotate(Z,.56*j)
            m.ellipsoid(loc,[3.9,2.94,2.72],tint([0xb55928,0xe08749,0xc96534][j]),STONE,23,13,form,jitter=.054)
            for k in range(2):
                h=(k-.5)*.97
                pts=[loc+form@np.array([3.82*cos(a),2.88*sin(a),h+.21*sin(a*3+j)]) for a in np.linspace(0,tau,52)]
                m.tube(pts,[.135]*len(pts),tint(0x532713),FIBRE,5)
        m.leaf(along(7.46),frame@(X*6+Z*3),frame@Y,Z*1.3,1.65,tint(0x7e912e),9,0,0)
    return m if local else transform(m,'Coconut' if fruit else 'Cooked')
