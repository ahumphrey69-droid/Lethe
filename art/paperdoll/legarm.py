import sys; LK=int(sys.argv[1]); sys.argv=[sys.argv[0],str(LK-6)]
src=open('/home/claude/doll/armors.py').read()
OVER='''
if LK==6:
    LEA=mat('nobody',(.30,.30,.305),.82,bump=(40,.3),var=.18,wear=(.55,.55,.56)); DARK=mat('nobody2',(.17,.17,.178),.85,bump=(40,.3),var=.2); CLOAK=mat('nobody3',(.20,.20,.21),.92,weave=110,sheen=.3,bump=(16,.4))
    for o in D:
        if o.type in('MESH','CURVE'):
            for i,m in enumerate(o.data.materials):
                if m and m.name in('leather2',): o.data.materials[i]=LEA
                elif m and m.name in('dark2','dark','wool2','linen'): o.data.materials[i]=DARK
                elif m and m.name=='cloak2': o.data.materials[i]=CLOAK
if LK==7:
    BRZ=mat('verdi',(.085,.23,.185),.24,.75,bump=(50,.35),var=.42,wear=(.62,.42,.2)); LEA=mat('kelpstrap',(.035,.055,.028),.22,bump=(40,.4),wear=(.09,.14,.07)); BRASS=BRZ
if LK==8:
    _mail=mail
    def mail():
        m=_mail(); 
        for n in m.node_tree.nodes:
            if n.type=='MIX' and n.blend_type=='MULTIPLY' and False: pass
        b=[n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]; c=b.inputs['Base Color'].links[0].from_socket; N,L=m.node_tree.nodes,m.node_tree.links; x=N.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.inputs[7].default_value=(1.0,.52,.32,1); L.new(c,x.inputs[6]); L.new(x.outputs[2],b.inputs['Base Color']); return m
if LK==9:
    DST=mat('coinband',(.20,.125,.035),.36,1,bump=(45,.3),var=.3,wear=(.8,.58,.25)); COIN=mat('coin',(.62,.40,.10),.30,1,bump=(160,.35),var=.25,wear=(1,.8,.42)); COINS=mat('coins',(.42,.42,.40),.32,1,bump=(160,.35),var=.25,wear=(.9,.9,.85))
if LK==10:
    ST=mat('briarplate',(.022,.022,.020),.5,.4,bump=(40,.4),var=.3,wear=(.12,.11,.09)); DST=ST
if LK==11:
    ST=mat('tombstone',(.30,.295,.275),.88,0,bump=(26,.9),voro=(9,.35),var=.3,wear=(.55,.54,.5)); DST=mat('tombdark',(.16,.158,.15),.9,0,bump=(26,.9),var=.3,wear=(.36,.35,.33))
'''
EXTRA='''
rnd=random.Random(5)
def vine(b,P,Q,turns,a0,t0,t1,lift,r,m,thorns,every=3,name='wrapv',n=90,wob=.0,dflt=.12):
    ax,F,S=frame(P,Q); pts=[]
    for i in range(n):
        u=i/(n-1); a=a0+turns*2*math.pi*u; t=t0+(t1-t0)*u+wob*math.sin(u*23); d=F*math.cos(a)+S*math.sin(a); C=P+(Q-P)*t; pts.append(C+d*(radius(b,C,d,dflt)+lift+.004*math.sin(u*41)))
    tube(name,pts,r,m)
    for i in range(2,n-2,every):
        C=P+(Q-P)*((pts[i]-P).dot(ax)/(Q-P).length); d=(pts[i]-C).normalized(); d=(d+ax*rnd.uniform(-.7,.7)+Vector((rnd.uniform(-.5,.5),0,0))).normalized(); L_=thorns*rnd.uniform(.7,1.3)
        bpy.ops.mesh.primitive_cone_add(vertices=8,radius1=r*.85,radius2=.0004,depth=L_,location=pts[i]+d*(L_/2)); o=bpy.context.object; o.name='wrapth'; o.rotation_euler=d.to_track_quat('Z','Y').to_euler(); o.data.materials.append(m)
top=Thi+(Thi-Tlo)*.10
if LK==6:
    D['headskin'].data.materials.clear(); v=mat('void',(.0006,.0006,.0008),1,bump=None,spec=0); D['headskin'].data.materials.append(v)
    for n in('handL','handR'): D[n].data.materials.clear(); D[n].data.materials.append(DARK)
if LK==7:
    W=mat('weed',(.012,.045,.014),.18,bump=(60,.4),var=.4,wear=(.03,.10,.03)); 
    for i in range(34):
        a=rnd.uniform(-math.pi,math.pi) if i>16 else rnd.uniform(-1.2,1.2); t=rnd.uniform(-.02,.34) if i%3 else rnd.uniform(.8,.98); C=top+(Tlo-top)*t; ax,F,S=frame(top,Tlo); d=F*math.cos(a)+S*math.sin(a); p=C+d*(radius(TB,C,d,.15)+.034); ln=rnd.uniform(.10,.34); n=12
        tube('wrapw',[p+Vector((.012*math.sin(q*1.1+i),-.004*math.cos(q*.9+i)-.004*(q%2),-ln*q/n)) for q in range(n+1)],rnd.uniform(.0035,.0075),W)
    for s in 'LR':
        a,b,c=ARMS[s]
        for i in range(5): p=b+(c-b)*(.1+.15*i)+Vector((0,-.058,0)); ln=rnd.uniform(.05,.16); tube('wrapw',[p+Vector((.008*math.sin(q+i),0,-ln*q/8)) for q in range(9)],.004,W)
if LK==8:
    CH=mat('shackle',(.10,.085,.078),.5,1,bump=(45,.4),var=.35,wear=(.5,.4,.34))
    for s in 'LR':
        a,b,c=ARMS[s]; o=wrap(limb['a'+s],b,c,.62,1.0,A(-178),A(178),.030,CH,'wrapcu',30,4,.009,2,6); edge(o,0,CH,.0065); edge(o,-1,CH,.0065); p=b+(c-b)*.86+Vector((-.045 if s=='R' else .045,-.050,-.01))
        for i in range(8 if s=='L' else 5):
            bpy.ops.mesh.primitive_torus_add(major_radius=.0165,minor_radius=.0045,major_segments=20,minor_segments=8,location=p+Vector((.003*math.sin(i),-.002*i,-.012-.027*i)),rotation=(math.pi/2,0,(i%2)*math.pi/2+.4)); o=bpy.context.object; o.name='wrapln'; o.scale=(1,1.35,1); o.data.materials.append(CH)
            for q in o.data.polygons: q.use_smooth=True
    ax,F,S=frame(top,Tlo)            # and one across the chest
    for i in range(26):
        u=i/25; a=A(-52+104*u); C=top+(Tlo-top)*(.12+.62*u); d=F*math.cos(a)+S*math.sin(a); p=C+d*(radius(TB,C,d,.15)+.040); bpy.ops.mesh.primitive_torus_add(major_radius=.0150,minor_radius=.0042,major_segments=18,minor_segments=8,location=p,rotation=(math.pi/2+(i%2)*1.2,.9,0)); o=bpy.context.object; o.name='wrapln'; o.data.materials.append(CH)
        for q in o.data.polygons: q.use_smooth=True
if LK==9:
    def coin(p,n,r): 
        bpy.ops.mesh.primitive_cylinder_add(vertices=22,radius=r,depth=.0035,location=p); o=bpy.context.object; o.name='wrapco'; q=(n+Vector((rnd.uniform(-.22,.22),rnd.uniform(-.1,.1),rnd.uniform(-.22,.22)))).normalized(); o.rotation_euler=q.to_track_quat('Z','Y').to_euler(); o.data.materials.append(COIN if rnd.random()<.8 else COINS); bb=o.modifiers.new('b','BEVEL'); bb.width=.0011; bb.segments=2
    ax,F,S=frame(top,Tlo)
    for i in range(8):
        cnt=34
        for j in range(cnt):
            a=-math.pi+2*math.pi*(j+.5*(i%2))/cnt; C=top+(Tlo-top)*((i+.62)/8); d=F*math.cos(a)+S*math.sin(a)
            if d.y<.35: coin(C+d*(radius(TB,C,d,.15)+.036),d,.0155)
    for i in range(5):
        z=WAIST-.062-.052*i
        for j in range(44):
            a=-math.pi+2*math.pi*(j+.5*(i%2))/44
            if abs(a)<1.9 and abs(a)>.08: d=Vector((math.sin(a),-math.cos(a),0)); coin(Vector((cx,cy,z))+d*(out(a,z)+.026+.004*i),d,.0150)
    for s in 'LR':
        a,b,c=ARMS[s]; a2=a+(a-b)*.20; ax,F,S=frame(a2,b)
        for i in range(4):
            for j in range(9): q=A(-120+30*j); C=a2+(b-a2)*(.12+i*.155); d=F*math.cos(q)+S*math.sin(q); coin(C+d*(radius(limb['a'+s],C,d,.06)+.062-.005*i),d,.0145)
if LK==10:
    VN=mat('briar',(.030,.020,.013),.55,bump=(50,.6),var=.4,wear=(.16,.10,.06)); 
    for q,(tn,a0) in enumerate(((2.6,.3),(-2.2,2.0),(1.7,4.0))): vine(TB,top,Tlo+(Tlo-top)*.10,tn,a0,.02,1.0,.044,.0075-.001*q,VN,.040,3,n=110,wob=.02,dflt=.15)
    for s in 'LR':
        a,b,c=ARMS[s]; a2=a+(a-b)*.18; vine(limb['a'+s],a2,b,2.2,.5,0,.95,.052,.006,VN,.034,3,n=60); vine(limb['a'+s],b,c,2.4,1.5,.1,1.0,.030,.005,VN,.026,3,n=60)
        h,k,f=LEGS[s]; vine(limb['l'+s],h,f,3.1 if s=='L' else -3.1,.2,.30,.97,.034,.0065,VN,.034,3,n=110,dflt=.09)
if LK==11:
    hd=J('head'); HC=Vector((D['headskin'].bound_box[0][0],0,0)); co=[D['headskin'].matrix_world@v.co for v in D['headskin'].data.vertices]; zt=max(v.z for v in co); up_=[v for v in co if v.z>zt-.24]; c0=Vector((sum(v.x for v in up_)/len(up_),sum(v.y for v in up_)/len(up_),zt-.115))
    ball(c0,.122,ST,(.92,1.08,1.22),'cop'); gone('headskin'); D['hood'].data.materials.clear(); D['hood'].data.materials.append(DST); D['cloak'].data.materials.clear(); D['cloak'].data.materials.append(mat('shroud',(.055,.054,.052),.95,weave=110,sheen=.2,bump=(16,.4)))
    # a cross cut into the breast, and lines like an inscription under it
    ax,F,S=frame(top,Tlo); CUT=mat('cutstone',(.03,.03,.028),1,bump=None)
    def line(pts,r):
        o=[]
        for t,a in pts: C=top+(Tlo-top)*t; d=F*math.cos(A(a))+S*math.sin(A(a)); q=bvh(D['wrap']).ray_cast(C+d*.6,-d,.6)[0]; o.append((q if q else C+d*.17)+d*.0005)
        tube('wrapcut',o,r,CUT)
    line([(.16+.02*i,0) for i in range(22)],.0042); line([(.29,-13+2*i) for i in range(14)],.0042)
    for k,w in ((.66,16),(.71,20),(.76,13),(.81,18)): line([(k,-w+2*i) for i in range(w+1)],.0024)
'''
src=src.replace("ARMS={s:",OVER+"\nARMS={s:",1)
src=src.replace("wrap(TB,Thi+(Thi-Tlo)*.30,Tlo,.0,.24",EXTRA+"\nif LK!=11: wrap(TB,Thi+(Thi-Tlo)*.30,Tlo,.0,.24",1)
src=src.replace("arm{K}.blend","arm{LK}.blend")
exec(src)
