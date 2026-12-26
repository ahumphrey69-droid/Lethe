exec(open('/home/claude/title/base.py').read()); sys.path.insert(0,'/home/claude/doll'); from mats import mat
a=sys.argv[1:]; mode=a[0]; W=int(a[1]); S=int(a[2]); out=a[3]; frames=[int(x) for x in a[4].split(',')]; NF=16
WD=mat('plank',(.050,.034,.024),.62,bump=(26,.6),var=.4,wear=(.20,.15,.11)); IR=mat('iron',(.05,.05,.055),.45,1,bump=(40,.3),wear=(.4,.4,.42)); CL=mat('robe',(.020,.020,.026),.92,weave=120,sheen=.5,bump=(14,.6)); VO=mat('void',(.0006,.0006,.0008),1,bump=None,spec=0); PL=mat('pole',(.075,.050,.032),.6,bump=(30,.5),var=.35,wear=(.25,.17,.11)); HA=mat('hand',(.17,.16,.15),.7,bump=(60,.5)); RP=mat('rope',(.13,.10,.065),.9,bump=(90,.8)); GO=mat('gold',(.55,.36,.10),.3,1,bump=(80,.2))
G=[]
def add(o): G.append(o); return o
def skinm(name,rings,m,closed=True,cap=True,sub=1):
    bm=bmesh.new(); R=[[bm.verts.new(p) for p in r] for r in rings]; n=len(rings[0])
    for x,y in zip(R,R[1:]):
        for j in range(n if closed else n-1): bm.faces.new((x[j],x[(j+1)%n],y[(j+1)%n],y[j]))
    if cap: bm.faces.new(R[0]); bm.faces.new(R[-1])
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o=link(name,me); smooth(o)
    if sub: u=o.modifiers.new('u','SUBSURF'); u.render_levels=sub
    return setmat(o,m)
def tube(pts,r,m,name='t',res=10):
    pts=[Vector(p) for p in pts]; rings=[]
    for i,p in enumerate(pts):
        t=(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]).normalized(); s=t.cross(Vector((0,1,0))); s=(s if s.length>.05 else t.cross(Vector((1,0,0)))).normalized(); u=t.cross(s); q=r(i/(len(pts)-1)) if callable(r) else r
        rings.append([p+(s*math.cos(2*math.pi*j/res)+u*math.sin(2*math.pi*j/res))*q for j in range(res)])
    return skinm(name,rings,m,sub=0)
def ball(p,r,m,s=(1,1,1),seg=24):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg,ring_count=seg//2,radius=r,location=p); o=bpy.context.object; o.scale=s; smooth(o); return setmat(o,m)
# the hull: long, thin, both ends turned up, the front one higher
def sheer(x): return .30+.62*max(0,(-x-.55)/1.05)**2.4+.34*max(0,(x-.70)/.95)**2.2
def keel(x): return -.16+.50*max(0,(-x-.75)/.85)**2.1+.36*max(0,(x-.85)/.80)**2.0
def beam(x): return .36*max(.03,1-abs((x-.03)/1.66)**2.6)
xs=[-1.60+3.25*i/60 for i in range(61)]; rings=[]
for x in xs:
    b,t,k=beam(x),sheer(x),keel(x); o=[(-b,t),(-b*.97,t-.05),(-b*.86,k+(t-k)*.45),(-b*.55,k+.05),(0,k),(b*.55,k+.05),(b*.86,k+(t-k)*.45),(b*.97,t-.05),(b,t)]; i=[(b-.03,t),(b*.8,k+(t-k)*.5+.03),(b*.45,k+.09),(-b*.45,k+.09),(-b*.8,k+(t-k)*.5+.03),(-b+.03,t)]
    rings.append([(x,y,z) for y,z in o+i])
skinm('hull',rings,WD)
for z in(.08,.17,.25):          # planks
    for s in(-1,1): tube([(x,s*(beam(x)*(.90+.05*z/.25)+.012),keel(x)+(sheer(x)-keel(x))*(z+.12)/.5) for x in xs[4:-4]],.007,WD,res=6)
for s in(-1,1): tube([(x,s*(beam(x)+.004),sheer(x)+.008) for x in xs],.020,WD,res=8)
tube([(-1.55,0,.78),(-1.60,0,.87),(-1.655,0,.97)]+[(-1.555+.155*math.cos(q)*1.05,0,1.19+.155*math.sin(q)) for q in [math.pi*1.05-math.pi*1.02*i/16 for i in range(17)]]+[(-1.398,0,1.19)],lambda u:.034*(1-u)+.012,WD)
for i in range(4): tube([(-1.55-.045*i+.03*math.cos(q*.7),.045*math.sin(q*.7),.80+.05*i) for q in range(10)],.008,RP,res=6)
for x in(-.75,-.1,.62): 
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,0,.22)); o=bpy.context.object; o.scale=(.13,beam(x)*1.8,.025); setmat(o,WD)
for q in range(10): ball((-.42+.05*(q%4)+random.uniform(-.02,.02),-.16+.05*(q//4),.265+.012*(q%3)),.022,GO,(1,1,.25),12)       # fares
# lantern
LX,LZ=-1.40,1.02; tube([(-1.40,0,1.20),(-1.40,0,1.17)],.006,IR,res=6)
for z,r in((1.155,.050),(.905,.068)): bpy.ops.mesh.primitive_cylinder_add(vertices=6,radius=r,depth=.022,location=(LX,0,z)); setmat(bpy.context.object,IR)
bpy.ops.mesh.primitive_cone_add(vertices=6,radius1=.075,radius2=.01,depth=.06,location=(LX,0,1.19)); setmat(bpy.context.object,IR)
for i in range(6): q=math.pi/3*i; tube([(LX+.056*math.cos(q),.056*math.sin(q),1.15),(LX+.066*math.cos(q),.066*math.sin(q),.91)],.0055,IR,res=6)
GL=bpy.data.materials.new('flame'); GL.use_nodes=True; b=[n for n in GL.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(1,.55,.2,1); b.inputs['Emission Color'].default_value=(1,.52,.16,1); b.inputs['Emission Strength'].default_value=60 if mode=='l' else 0
fl=ball((LX,0,1.01),.030,GL,(1,1,1.9)); fl.visible_shadow=False
def ferryman(ph):
    st=len(bpy.data.objects); lean=math.sin(ph); push=math.cos(ph); fx=.98; hip=Vector((fx,0,.30)); tilt=-.10-.085*lean      # leaning into it
    c=lambda z:Vector((fx+tilt*(z/1.55)**1.6*1.6+.02*math.sin(z*3),0,.24+z))
    Z=[0,.05,.16,.32,.52,.74,.95,1.12,1.24,1.32,1.37]; RX=[.31,.30,.27,.245,.225,.205,.19,.185,.165,.11,.07]; RY=[.27,.265,.245,.225,.21,.20,.20,.215,.20,.12,.07]; n=72; rings=[]
    for z,rx,ry in zip(Z,RX,RY):
        f=max(0,1-z/1.15); rings.append([c(z)+Vector((math.cos(q)*rx,math.sin(q)*ry,0))*(1+f*(.13*math.sin(q*9+2.2*math.sin(z*2.2)+lean*.25)+.07*math.sin(q*17+z*3))+.02*math.sin(q*5+z*7))+Vector((.05*f*f*(1 if math.cos(q)>0 else .2)*(1+.25*push),0,(.02*math.sin(q*7) if z==0 else 0))) for q in (2*math.pi*j/n for j in range(n))])
    skinm('robe',rings,CL,sub=2)
    h=c(1.43)+Vector((-.045,0,0)); hr=[]            # the hood: a cowl that hangs forward over nothing
    for i in range(15):
        u=i/14; w=math.sin(math.pi*(.18+.74*u))**.8; p=h+Vector((-.150+.33*u,0,.015+.045*math.sin(u*3)-.05*u*u)); r=.138*w*(1.05 if u<.2 else 1)
        hr.append([p+Vector((-.050*math.cos(q)*(1-u)*1.0+.012*math.sin(q*5)*u,math.sin(q)*r*.92,math.cos(q)*r*1.18)) for q in (2*math.pi*j/36 for j in range(36))])
    o=skinm('hood',hr,CL,cap=False,sub=1); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=.014
    ball(h+Vector((-.035,0,.0)),.112,VO,(.75,.84,1.05))
    sh=c(1.20)
    drape=[[c(z)+Vector((math.cos(q)*rx,math.sin(q)*ry,.012*math.sin(q*8))) for q in (2*math.pi*j/48 for j in range(48))] for z,rx,ry in((1.06,.235,.265),(1.14,.222,.25),(1.24,.185,.215),(1.33,.125,.14),(1.38,.09,.10))]
    o=skinm('cape',drape,CL,cap=False,sub=1); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=.012
    # the pole goes down behind the boat, on the near side
    foot=Vector((1.62+.16*lean,-.44,-.9)); top=Vector((.60-.20*lean,-.30,2.95+.13*push)); ax=(top-foot).normalized(); tube([foot+(top-foot)*i/12+Vector((.012*math.sin(i*1.4),0,0)) for i in range(13)],lambda u:.0235-.006*u,PL,'pole')
    onp=lambda z:foot+(top-foot)*((z-foot.z)/(top.z-foot.z))
    for z,s in((1.44+.05*push,-1),(1.02+.05*push,1)):
        g=onp(z); a0=sh+Vector((.0,-.17 if s<0 else -.12,.0 if s<0 else -.05)); mid=(a0+g)/2+Vector((.03,-.05,-.13)); P=[a0+(mid-a0)*(i/5) for i in range(5)]+[mid+(g-mid)*(i/6) for i in range(7)]; P=[P[0]]+[(P[i-1]+P[i]*2+P[i+1])/4 for i in range(1,len(P)-1)]+[P[-1]]; P=P[:-1]
        nn=len(P); R=[]
        for i,p in enumerate(P):
            u=i/(nn-1); t=(P[min(i+1,nn-1)]-P[max(0,i-1)]).normalized(); sd=t.cross(Vector((0,0,1))).normalized(); up=sd.cross(t); q0=.070+.030*u; hang=.14*u**2.2
            R.append([p+sd*math.cos(q)*q0*.8*(1+.08*math.sin(q*6+u*5))+up*(math.sin(q)*q0-(hang if math.sin(q)<-.2 else 0)*abs(math.sin(q))) for q in (2*math.pi*j/28 for j in range(28))])
        o=skinm('sleeve',R,CL,cap=False,sub=1); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=.010
        ball(g,.036,HA,(1,.95,1.1),14)
        for k in range(4): d=ax*(.030-.019*k); tube([g+d+Vector((.034,0,0)),g+d+Vector((.020,-.034,0)),g+d+Vector((-.020,-.034,0)),g+d+Vector((-.034,-.005,0))],.0085,HA,res=6)
    return [o for o in bpy.data.objects][st:]
if mode=='l': point((LX,-.10,1.01),120,(1,.52,.20),.04); point((LX+.04,.0,.88),26,(1,.50,.18),.05); world((0,0,0))
else:
    area((0,14,4),(0,0,1),2600,(.62,.76,1),14,7); area((-5,2.5,4),(0,0,1),260,(.55,.70,1),2); area((5,2.5,4),(0,0,1),260,(.55,.70,1),2); area((-3,-9,6),(0,0,1),620,(.42,.52,.9),4); world((.010,.013,.022))
camera(3.9,1.45,.9)
for f in frames:
    old=set(bpy.data.objects); ferryman(2*math.pi*f/NF); new=[o for o in bpy.data.objects if o not in old]
    render(out%f if '%' in out else out,W,W,S,True,bounces=3)
    for o in new: bpy.data.objects.remove(o)
