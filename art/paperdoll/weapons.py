import sys; KW=int(sys.argv[1]); sys.argv=[sys.argv[0],'0']
exec(open('/home/claude/doll/kit.py').read())
MW=D['blade'].matrix_world.copy(); G=MW.translation.copy(); dn=MW.col[2].to_3d().normalized()
STEEL=mat('wsteel',(.31,.32,.345),.33,1,bump=(90,.02),var=.035,wear=(.9,.9,.93)); IRON=mat('wiron',(.13,.128,.135),.45,1,bump=(45,.25),var=.3,wear=(.6,.58,.56)); BRASS=mat('wbrass',(.46,.30,.12),.38,1,bump=(40,.2),var=.3); GRIP=mat('wgrip',(.030,.019,.014),.55,bump=(60,.4),wear=(.14,.09,.06)); WOOD=mat('wwood',(.085,.045,.022),.55,bump=(30,.4),var=.4,wear=(.25,.15,.08)); LEAT=mat('wleat',(.075,.035,.018),.5,voro=(160,.3),bump=(40,.4),wear=(.28,.16,.08)); RED=mat('wred',(.16,.012,.012),.8,weave=90,sheen=.3)
def plain(name,c,ro,me=1.0,br=0):
    m=bpy.data.materials.new(name); m.use_nodes=True; N,L=m.node_tree.nodes,m.node_tree.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Roughness'].default_value=ro; b.inputs['Metallic'].default_value=me
    t=N.new('ShaderNodeTexCoord'); n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=30; mp=N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(9,9,.8); L.new(t.outputs['Object'],mp.inputs[0]); L.new(mp.outputs[0],n.inputs[0]); bp=N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=.10; bp.inputs['Distance'].default_value=.001; L.new(n.outputs[0],bp.inputs['Height']); L.new(bp.outputs[0],b.inputs['Normal'])
    g=N.new('ShaderNodeNewGeometry'); r=N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.50; r.color_ramp.elements[1].position=.56; r.color_ramp.elements[0].color=(*c,1); r.color_ramp.elements[1].color=(*[min(1,x*2+.15) for x in c],1); L.new(g.outputs['Pointiness'],r.inputs[0]); L.new(r.outputs[0],b.inputs['Base Color']); return m
STEEL=plain('wsteel2',(.27,.28,.31),.36,.85); IRON=plain('wiron2',(.15,.15,.16),.45,.85)
new=[]
def keep(o): new.append(o); return o
def place(o,M=None): o.matrix_world=(M or MW)@o.matrix_world; upd(); return keep(o)
def cyl(z0,z1,r0,r1,m,x=0,y=0,M=None,seg=24,bev=.002):
    bpy.ops.mesh.primitive_cone_add(vertices=seg,radius1=r0,radius2=r1,depth=abs(z1-z0),location=(x,y,(z0+z1)/2)); c=bpy.context.object; c.data.materials.append(m)
    for p in c.data.polygons: p.use_smooth=True
    if bev: b=c.modifiers.new('b','BEVEL'); b.width=bev; b.segments=2
    return place(c,M)
def loft(rings,prof,m,M=None):
    bm=bmesh.new(); R=[[bm.verts.new((x+cx_,y,z)) for x,y in prof(w,t)] for z,w,t,cx_ in rings]; n=len(R[0])
    for r,q in zip(R,R[1:]):
        for i in range(n): bm.faces.new((r[i],r[(i+1)%n],q[(i+1)%n],q[i]))
    bm.faces.new(R[0]); bm.faces.new(R[-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('w'); bm.to_mesh(me); bm.free(); o=obj('w',me); me.materials.append(m); return place(o,M)
FULL=lambda w,t:[(-w,0),(-w*.35,-t),(0,-t*.55),(w*.35,-t),(w,0),(w*.35,t),(0,t*.55),(-w*.35,t)]
DIA=lambda w,t:[(-w,0),(0,-t),(w,0),(0,t)]
def slab(outline,t,m,M=None,bev=.004,edge=None):
    """A flat shape in x,z with a thickness, thinner toward its edge."""
    bm=bmesh.new(); a=[bm.verts.new((x,-t,z)) for x,z in outline]; b=[bm.verts.new((x,t,z)) for x,z in outline]; bm.faces.new(a); bm.faces.new(b[::-1]); n=len(a)
    for i in range(n): bm.faces.new((a[i],b[i],b[(i+1)%n],a[(i+1)%n]))
    if edge:
        for i in edge:
            for v in (a[i],b[i]): v.co.y*=.08
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('w'); bm.to_mesh(me); bm.free(); o=obj('w',me); me.materials.append(m); x=o.modifiers.new('b','BEVEL'); x.width=bev; x.segments=2; x.limit_method='ANGLE'; return place(o,M)
def bx(loc,size,m,M=None,bev=.004): return place(box('w',loc,size,m,bev),M)
def orb(loc,r,m,sc=(1,1,1),M=None):
    o=ball((0,0,0),r,m,sc,'w'); upd(); o.matrix_world=(M or MW)@Matrix.Translation(loc)@Matrix.Diagonal((*sc,1)); return keep(o)
def tb_(pts,r,m,M=None): o=tube('w',[(M or MW)@Vector(p) for p in pts],r,m); return keep(o)
def grip(z0=-.10,z1=.065,r=.0145,rings=True,m=GRIP):
    cyl(z0,z1,r,r+.001,m); n=int((z1-z0)/.013)
    if rings:
        for i in range(n): cyl(z0+.006+i*.013,z0+.0095+i*.013,r+.0022,r+.0022,IRON if i in(0,n-1) else m)
# a shaft that stands beside him, through the same fist
up=Vector((-.085,-.06,1)).normalized(); sx=(X-up*X.dot(up)).normalized(); MP=Matrix((sx,up.cross(sx),up)).transposed().to_4x4(); MP.translation=G; low=-(G.z-.012)/up.z
def shaft(top,r=.0125,m=WOOD): cyl(low+.02,top,r,r*.94,m,M=MP); cyl(low,low+.07,r*.6,r*1.18,IRON,M=MP); cyl(-.13,.13,r+.0018,r+.0018,GRIP,M=MP)
if KW==0:
    grip(-.085,.055,.0125); loft([(.06,.0185,.0036,0),(.20,.0165,.0032,0),(.33,.010,.0024,0),(.385,.0006,.0005,0)],FULL,STEEL); bx((0,0,.058),(.085,.018,.012),IRON); orb((0,0,-.095),.017,IRON,(1,.8,.8))
if KW==1:
    grip(); loft([(.075,.026,.0042,0),(.3,.0245,.0038,0),(.62,.0215,.0034,0),(.80,.017,.003,0),(.88,.009,.002,0),(.915,.0008,.0006,0)],FULL,STEEL); bx((0,0,.07),(.20,.02,.015),IRON,bev=.005); orb((0,0,-.122),.026,IRON,(1,.62,1))
if KW==2:
    grip(-.21,.065,.0155); loft([(.075,.042,.0055,0),(.35,.040,.005,0),(.62,.037,.0046,0),(.76,.033,.004,0),(.85,.018,.003,0),(.89,.001,.0008,0)],FULL,STEEL); bx((0,0,.07),(.30,.026,.020),IRON,bev=.006)
    for x in(-.15,.15): orb((x,0,.07),.018,IRON)
    orb((0,0,-.235),.033,IRON,(1,.7,1)); loft([(.075,.024,.010,0),(.15,.022,.008,0),(.19,.002,.006,0)],DIA,IRON)
if KW==3:
    grip(-.10,.10,.014); orb((0,0,-.105),.018,BRASS); cyl(.10,.13,.016,.009,BRASS)
    W0=(MW@Vector((0,0,.13))); pts=[W0]; fl=.012
    for i in range(1,86):            # loose coils hanging from the hand, the tail along the floor
        t=i/85; a=t*2*math.pi*2.6
        if t<.80: u=t/.80; a=u*2*math.pi*2.75; r=.115+.03*math.sin(u*7); pts.append(G+Vector((-.045-.02*u+math.sin(a)*r*.80,-.03-.035*u+.02*math.cos(a*1.3),-.24+math.cos(a)*r*1.35-.04*u)))
        else: u=(t-.80)/.20; e=G+Vector((-.065,-.065,-.24+.15-.04)); pts.append(Vector((G.x-.17-.05*math.sin(u*6),G.y-.07-.10*u,max(fl,(G.z-.20)*(1-u)**1.4))))
    tb_([MW.inverted()@p for p in pts],.0082,LEAT); new[-1].data.bevel_factor_end=1
    cu=new[-1].data.splines[0]
    for i,p in enumerate(cu.points): p.radius=1.15-.75*(i/len(cu.points))
if KW==4:
    grip(-.10,.05,.0125); loft([(.06,.0105,.0050,0),(.45,.0085,.0040,0),(.85,.0055,.0028,0),(.985,.0006,.0005,0)],DIA,STEEL); orb((0,0,-.118),.021,STEEL,(1,1,1.2)); bx((0,0,.058),(.23,.010,.010),STEEL)
    for q in range(3):
        a=q*1.1-1.1; tb_([(.0,.0,-.105),(-.045*math.cos(a)-.012,-.045+.03*math.sin(a),-.06),(-.062*math.cos(a)-.01,-.055+.045*math.sin(a),.0),(-.04*math.cos(a),-.045+.05*math.sin(a),.05),(0,-.02,.066)],.0034,STEEL)
    cup=ball((0,0,0),.052,STEEL,(1,1,.55),'w'); bm=bmesh.new(); bm.from_mesh(cup.data); bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,0),plane_no=(0,0,1),clear_inner=True); bm.to_mesh(cup.data); bm.free(); cup.modifiers.new('s','SOLIDIFY').thickness=.003; upd(); cup.matrix_world=MW@Matrix.Translation((0,0,.050))@Matrix.Diagonal((1,1,.55,1)); keep(cup)
if KW==5:
    grip(-.14,.10,.0145,False,WOOD); cyl(.09,.135,.018,.018,IRON); cyl(-.16,-.13,.018,.017,IRON); W0=MW@Vector((0,0,.145)); L=.30; n=11
    for i in range(n):
        p=W0+Vector((-.02*math.sin(i*.5),-.012*i/n,-(i+.5)*L/n)); bpy.ops.mesh.primitive_torus_add(major_radius=.0155,minor_radius=.0042,major_segments=20,minor_segments=8,location=p,rotation=(math.pi/2,0,(i%2)*math.pi/2+.5)); o=bpy.context.object; o.scale=(1,1.35,1); o.data.materials.append(IRON); keep(o)
        for q in o.data.polygons: q.use_smooth=True
    c=W0+Vector((-.012,-.014,-L-.062)); I=Matrix.Translation(c); orb((0,0,0),.062,IRON,M=I)
    for i in range(46):
        z=1-2*(i+.5)/46; a=i*2.39996; d=Vector((math.sqrt(1-z*z)*math.cos(a),math.sqrt(1-z*z)*math.sin(a),z)); Q=d.to_track_quat('Z','Y').to_matrix().to_4x4()
        if i%2==0: cyl(.055,.096,.0115,.0008,STEEL,M=I@Q,seg=10,bev=0)
def haft(end,r=.0145): cyl(-.17,end,r,r,WOOD); cyl(-.185,-.165,r+.004,r+.003,IRON); cyl(-.09,.075,r+.0018,r+.0018,GRIP)
if KW==6:
    haft(.50); cyl(.36,.385,.020,.020,IRON); cyl(.40,.56,.024,.026,IRON); orb((0,0,.57),.026,IRON); cyl(.58,.63,.012,.001,STEEL,bev=0)
    for i in range(7):
        a=2*math.pi*i/7+.2; R=MW@Matrix.Rotation(a,4,'Z'); slab([(.018,.395),(.040,.41),(.068,.47),(.060,.52),(.036,.56),(.018,.565)],.0052,STEEL,R,.003,[2,3])
if KW==7:
    haft(.62,.0165); H_=.60; bx((.0,0,H_),(.075,.075,.10),IRON,bev=.008); bx((-.085,0,H_),(.10,.088,.108),STEEL,bev=.012); bx((-.142,0,H_),(.022,.098,.118),IRON,bev=.006)
    loft([(0,.036,.040,0),(.05,.030,.032,0),(.14,.003,.004,0)],DIA,STEEL,MW@Matrix.Translation((.035,0,H_))@Matrix.Rotation(math.pi/2,4,'Y')); cyl(.65,.70,.020,.004,IRON); 
    for z in(.40,.46): cyl(z,z+.014,.021,.021,IRON)
if KW==8:
    shaft(.78,.0115); loft([(.76,.012,.012,0),(.80,.014,.012,0),(.835,.030,.0065,0),(.90,.026,.0055,0),(1.0,.0008,.0008,0)],DIA,STEEL,MP); cyl(.72,.80,.0145,.0165,IRON,M=MP); 
    for z in(.695,.708): cyl(z,z+.008,.0142,.0142,LEAT,M=MP)
def arc(s_,x,z,h,r,n=9):   # the curved edge of an axe, from the top corner to the bottom one
    a=math.asin(h/r); return [(s_*(x+r*(math.cos(a*(2*q/(n-1)-1))-math.cos(a))),z+h*math.sin(a*(2*q/(n-1)-1))/math.sin(a)) for q in range(n)]
def axehead(s_,x0,xe,z,neck,h,r,t,m,M=None):
    top=[(s_*(x0+(xe-x0)*u),z-neck-(h-neck)*u**2.2) for u in(0,.35,.6,.8,.93)]; bot=[(x,2*z-q) for x,q in top[::-1]]; e=arc(s_,xe,z,h,r); slab(top+e+bot,t,m,M,.0025,list(range(5,14)))
if KW==9:
    shaft(.80,.0130,plain('pole',(.13,.13,.14),.42,.85)); cyl(.70,.84,.0165,.0190,IRON,M=MP); loft([(.82,.015,.013,0),(.86,.024,.0095,0),(1.00,.015,.007,0),(1.10,.0008,.0008,0)],DIA,STEEL,MP)
    for s_ in(-1,1): slab([(s_*.012,.80),(s_*.045,.815),(s_*.085,.865),(s_*.050,.835),(s_*.012,.835)],.005,STEEL,MP,.002,[2])
    for z in(.60,.66): cyl(z,z+.012,.0165,.0165,BRASS,M=MP)
if KW==10:
    haft(.55); axehead(-1,.012,.105,.465,.036,.088,.115,.011,STEEL); bx((.030,0,.465),(.045,.030,.066),IRON,bev=.006); cyl(.40,.53,.021,.021,IRON); cyl(.545,.57,.018,.010,IRON)
if KW==11:
    haft(.64,.016)
    for s_ in(-1,1): axehead(s_,.012,.135,.505,.046,.125,.150,.011,STEEL)
    cyl(.43,.58,.024,.024,IRON); cyl(.63,.74,.016,.001,STEEL,bev=0); 
    for z in(.33,.37): cyl(z,z+.012,.0205,.0205,IRON)
if KW==12:
    for i in range(3): x=(i-1)*.017; cyl(-.09,.05,.0042,.0042,WOOD,x=x,y=-.004*i); cyl(.045,.135,.0068,.0008,STEEL,x=x,y=-.004*i,bev=0)
if KW==13:
    shaft(.62,.0095); loft([(.60,.010,.010,0),(.63,.020,.0055,0),(.76,.0008,.0008,0)],DIA,STEEL,MP)

def mk(name,c,ro,me=1.0): return plain(name,c,ro,me)
def em_(name,c,p):
    m=bpy.data.materials.new(name); m.use_nodes=True; b=[n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(*c,1); b.inputs['Emission Color'].default_value=(*c,1); b.inputs['Emission Strength'].default_value=p; return m
rn=random.Random(7)
if KW==14:      # Chiron's Wound: thin, black, always wet
    B=mk('chiron',(.012,.016,.012),.06,.55); G=mat('slime',(.03,.10,.015),.04,0,bump=None,spec=1); grip(-.085,.05,.0115,m=LEAT); loft([(.055,.0150,.0045,0),(.14,.0190,.0040,.005),(.26,.0145,.0034,-.004),(.36,.009,.0026,.005),(.445,.0006,.0005,.012)],FULL,B); bx((0,0,.052),(.062,.015,.010),BRASS); orb((0,0,-.095),.013,BRASS,(1,1,1.4))
    orb((.012,0,.462),.0066,G,(1,1,1.7)); 
    for z,x in((.13,.006),(.21,-.004),(.30,.003),(.38,.004)): orb((x,-.004,z),.0042,G,(.8,.5,2.6))
if KW==15:      # Oathkeeper: white, with writing
    W=mk('oath',(.86,.86,.84),.22,.35); INK=mat('ink',(.05,.035,.02),.8,bump=None); GD=mat('gold15',(.60,.42,.14),.28,1,bump=(60,.15),wear=(1,.85,.5)); grip(m=mat('whitegrip',(.42,.38,.32),.6,bump=(60,.3))); loft([(.075,.029,.0042,0),(.3,.0275,.0038,0),(.62,.0245,.0034,0),(.80,.019,.003,0),(.88,.010,.002,0),(.915,.0008,.0006,0)],lambda w,t:[(-w,0),(-w*.6,-t),(w*.6,-t),(w,0),(w*.6,t),(-w*.6,t)],W)
    for q in(-1,1): loft([(0,.012,.009,0),(.11,.008,.006,0),(.125,.014,.008,0)],DIA,GD,MW@Matrix.Translation((0,0,.07))@Matrix.Rotation(q*math.radians(82),4,'Y'))
    orb((0,0,.07),.017,GD); orb((0,0,-.122),.024,GD,(1,.7,1))
    z=.125
    while z<.74:
        h=rn.uniform(.006,.013); k=rn.randint(0,3)
        bx((0,-.0042,z),(.0022,.0016,h),INK,bev=0)
        if k!=1: bx((.0045,-.0042,z+h*.2),(.008,.0016,.0020),INK,bev=0)
        if k>1: bx((-.0045,-.0042,z-h*.3),(.008,.0016,.0020),INK,bev=0)
        z+=h+rn.uniform(.005,.012)
if KW==16:      # Grief: broken, held together by light
    B=mk('grief',(.20,.21,.25),.34,.9); LG=em_('griefl',(.30,.50,1.0),5); grip(-.21,.065,.0155); bx((-.075,0,.07),(.15,.026,.020),IRON,bev=.006); bx((.055,0,.068),(.11,.026,.020),IRON,bev=.006); orb((-.15,0,.07),.018,IRON); orb((0,0,-.235),.033,IRON,(1,.7,1))
    cuts=[.080,.225,.36,.50,.625,.74]
    JG=[0,.034,-.030,.040,-.026,.030,0]
    prof=lambda z:.042-.008*(z/.75)
    for i,z in enumerate(cuts):
        z1=cuts[i+1]-.007 if i+1<len(cuts) else .885; w0=prof(z); w1=prof(z1) if i+1<len(cuts) else .0008; s0,s1=JG[i],JG[i+1]; dx=rn.uniform(-.003,.003); R=MW@Matrix.Translation((dx,rn.uniform(-.003,.003),0))@Matrix.Rotation(rn.uniform(-.018,.018),4,'Y')
        J0,J1=-s0/2,-s1/2; mid_=lambda j:(.25*j)
        o=[(-w0,z+J0),(-w0*.25,z+J0*.2+.008),(w0*.3,z-J0*.1-.006),(w0,z-J0),(w1,z1-J1),(w1*.3,z1-J1*.1-.006),(-w1*.25,z1+J1*.2+.008),(-w1,z1+J1)] if i<5 else [(-w0,z+J0),(-w0*.25,z+J0*.2+.008),(w0*.3,z-J0*.1-.006),(w0,z-J0),(w0*.75,z+.09),(.0008,z1),(-.0008,z1),(-w0*.75,z+.09)]; slab(o,.0062,B,R,.002,[0,3,4,7])
    loft([(.078,.0085,.0024,0),(.50,.0075,.0022,0),(.78,.005,.0016,0)],DIA,LG)
    for z in cuts[1:]: orb((0,0,z-.004),.011,LG,(3.0,.18,.62))
if KW==17:      # the Leash: a chain, ending in a collar
    CI=mat('chain17',(.17,.165,.17),.40,1,bump=(45,.25),var=.3,wear=(.7,.66,.6)); grip(-.10,.10,.014,m=LEAT); orb((0,0,-.105),.018,BRASS); cyl(.10,.125,.016,.012,IRON)
    n=74; pts=[]
    for i in range(n+1):
        u=i/n
        if u<.74: a=(u/.74)*2*math.pi*1.72; r=.125+.02*math.sin(u*9); pts.append(G+Vector((-.045-.02*u+math.sin(a)*r*.80,-.035-.05*u,-.25+math.cos(a)*r*1.35-.04*u)))
        else: v=(u-.74)/.26; p0=pts[int(.74*n)-1] if len(pts)>int(.74*n)-1 else pts[-1]; pts.append(Vector((p0.x*(1-v)+(G.x-.13)*v,p0.y*(1-v)+(G.y-.17)*v,max(.10,p0.z*(1-v)+.26*v))))
    L_=[0]
    for a_,b_ in zip(pts,pts[1:]): L_.append(L_[-1]+(b_-a_).length)
    def along(s):
        for i in range(n):
            if L_[i+1]>=s: q=(s-L_[i])/max(1e-6,L_[i+1]-L_[i]); return pts[i].lerp(pts[i+1],q),(pts[i+1]-pts[i]).normalized()
        return pts[-1],(pts[-1]-pts[-2]).normalized()
    m_=int(L_[-1]/.0235)
    for i in range(m_):
        p,t=along(i*.0235); Q=t.to_track_quat('X','Z').to_matrix().to_4x4()@Matrix.Rotation(math.pi/2*(i%2)+.4,4,'X'); bpy.ops.mesh.primitive_torus_add(major_radius=.0115,minor_radius=.0034,major_segments=16,minor_segments=7); o=bpy.context.object; o.data.materials.append(CI); o.matrix_world=Matrix.Translation(p)@Q@Matrix.Diagonal((1.45,1,1,1)); keep(o)
        for q in o.data.polygons: q.use_smooth=True
    e=pts[-1]+Vector((0,0,-.075)); C_=Matrix.Translation(e)@Matrix.Rotation(1.15,4,'X')
    bpy.ops.mesh.primitive_torus_add(major_radius=.066,minor_radius=.0105,major_segments=40,minor_segments=10); o=bpy.context.object; o.data.materials.append(LEAT); o.matrix_world=C_@Matrix.Diagonal((1,1,1.9,1)); keep(o)
    for q in o.data.polygons: q.use_smooth=True
    for i in range(9): a=2*math.pi*i/9+.2; d=Vector((math.cos(a),math.sin(a),0)); cyl(.070,.098,.008,.0008,CI,M=C_@d.to_track_quat('Z','Y').to_matrix().to_4x4(),seg=10,bev=0)
if KW==18:      # the Duelist's Vow
    GD=mat('gold18',(.50,.33,.10),.28,1,bump=(60,.15),wear=(1,.8,.45)); RB=mat('ribbon',(.42,.008,.012),.45,weave=140,sheen=.5,bump=(30,.2)); grip(-.10,.05,.0125,m=mat('blackgrip',(.012,.011,.012),.45,bump=(60,.3))); loft([(.06,.0105,.0050,0),(.45,.0085,.0040,0),(.85,.0055,.0028,0),(.985,.0006,.0005,0)],DIA,mk('vow',(.42,.43,.46),.16,.95)); orb((0,0,-.118),.019,GD,(1,1,1.3)); bx((0,0,.058),(.21,.010,.010),GD)
    for q in range(4): a=q*.9-1.4; tb_([(0,0,-.105),(-.050*math.cos(a)-.012,-.05+.03*math.sin(a),-.06),(-.066*math.cos(a)-.01,-.058+.045*math.sin(a),0),(-.042*math.cos(a),-.047+.05*math.sin(a),.05),(0,-.02,.066)],.0032,GD)
    p0=MW@Vector((0,-.012,.075))
    def ribbon(p,dx,L_,ph,w):
        vs=[];n=26
        for i in range(n+1): u=i/n; c=p+Vector((dx*u+.030*math.sin(u*8+ph)*(.3+u),-.045-.05*u+.016*math.cos(u*7+ph),-L_*u)); t=.5+u*4+ph; s=Vector((math.cos(t*.7)*w,math.sin(t*.7)*w*.8,.2*w)); vs+= [c-s,c+s]
        me=bpy.data.meshes.new('r'); me.from_pydata(vs,[],[(2*i,2*i+1,2*i+3,2*i+2) for i in range(n)]); o=obj('w',me); me.materials.append(RB); keep(o); x=o.modifiers.new('s','SOLIDIFY'); x.thickness=.0015; y=o.modifiers.new('u','SUBSURF'); y.render_levels=2
        for q in me.polygons: q.use_smooth=True
    ribbon(p0,-.12,.44,.2,.017); ribbon(p0,.05,.34,2.0,.015); ribbon(p0,-.04,.24,4,.014); orb((0,-.018,.075),.019,RB,(1.2,.9,.9))
if KW==19:      # the Pendulum: a moon on a chain
    MO=mat('moon',(.62,.62,.58),.75,.1,bump=(16,.8),voro=(18,.5),var=.22,wear=(.95,.95,.9)); BR=mat('clock',(.45,.30,.10),.3,1,bump=(40,.2),wear=(1,.8,.45)); grip(-.14,.10,.0145,False,WOOD); cyl(.09,.135,.018,.018,BR); cyl(-.16,-.13,.018,.017,BR); W0=MW@Vector((0,0,.145)); L=.34; n=13
    pt=lambda u:W0+Vector((-.13*u**1.5,-.02*u,-L*u))
    for i in range(n):
        p=pt((i+.5)/n); t=(pt((i+1)/n)-pt(i/n)).normalized(); bpy.ops.mesh.primitive_torus_add(major_radius=.0135,minor_radius=.0036,major_segments=20,minor_segments=8); o=bpy.context.object; o.data.materials.append(BR); o.matrix_world=Matrix.Translation(p)@t.to_track_quat('X','Z').to_matrix().to_4x4()@Matrix.Rotation((i%2)*math.pi/2+.5,4,'X')@Matrix.Diagonal((1.35,1,1,1)); keep(o)
        for q in o.data.polygons: q.use_smooth=True
    c=pt(1)+Vector((-.035,-.012,-.075)); I=Matrix.Translation(c)@Matrix.Rotation(-.45,4,'Y'); r1=.092
    out_=[(r1*math.cos(a),r1*math.sin(a)) for a in [math.pi*.36+(2*math.pi-math.pi*.72)*i/34 for i in range(35)]]; c2=(.052,0); r2=math.hypot(out_[0][0]-c2[0],out_[0][1]); a0=math.atan2(out_[0][1],out_[0][0]-c2[0]); inn=[(c2[0]+r2*math.cos(a),r2*math.sin(a)) for a in [-a0-(2*math.pi-2*a0)*(-i/24)*-1*0+ (2*math.pi-a0) - (2*math.pi-2*a0)*i/24 for i in range(1,24)]]
    slab(out_+inn,.017,MO,I,.009)
if KW==20:      # the Bell
    BZ=mat('bell',(.26,.14,.05),.36,1,bump=(35,.35),var=.35,wear=(.85,.56,.26)); BLK=mat('crack',(.004,.003,.003),1,bump=None); haft(.42); cyl(.36,.385,.020,.020,IRON); cyl(.40,.44,.020,.028,BZ)
    P=[(.035,.430),(.052,.440),(.062,.470),(.068,.52),(.076,.57),(.094,.610),(.104,.628),(.100,.640),(.088,.636),(.070,.60),(.0,.59)]; bm=bmesh.new(); N=40; R=[[bm.verts.new((r*math.cos(2*math.pi*i/N),r*math.sin(2*math.pi*i/N),z)) for i in range(N)] for r,z in P[:-1]]
    for r_,q_ in zip(R,R[1:]):
        for i in range(N): bm.faces.new((r_[i],r_[(i+1)%N],q_[(i+1)%N],q_[i]))
    bm.faces.new(R[0]); bm.faces.new(R[-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('w'); bm.to_mesh(me); bm.free(); o=obj('w',me); me.materials.append(BZ); place(o)
    for q in me.polygons: q.use_smooth=len(q.vertices)==4
    orb((0,0,.645),.030,IRON)
    for z,r in((.455,.0600),(.60,.0915)): bpy.ops.mesh.primitive_torus_add(major_radius=r,minor_radius=.0038,major_segments=40,minor_segments=8,location=(0,0,z)); o=bpy.context.object; o.data.materials.append(BZ); place(o)
    tb_([(-.02+.02*math.sin(i*1.9)*(1-i/9),-(.0995-.0036*i-(.012 if i>3 else 0)*min(1,(i-3)/2)),.632-.018*i) for i in range(10)],.0042,BLK)
if KW==21:      # Gravemaker: a headstone on a haft
    SN=mat('head21',(.27,.265,.25),.9,0,bump=(26,1.0),voro=(9,.4),var=.32,wear=(.5,.49,.45)); CT=mat('cut21',(.03,.03,.028),1,bump=None); MS=mat('moss',(.05,.085,.02),.95,bump=(60,1),var=.4); haft(.70,.0165); H_=.60; w,h=.082,.115
    ol=[(-h,-w),(.030,-w)]+[(.030+w*math.sin(a)*.95,-w*math.cos(a)) for a in [math.pi*i/16 for i in range(1,16)]]+[(.030,w),(-h,w)]; slab([(x-.02,z+H_) for x,z in ol],.036,SN,None,.007)
    for x in(-.012,.012): pass
    bx((-.045,-.0368,H_),(.088,.003,.0065),CT,bev=0); bx((-.020,-.0368,H_),(.0065,.003,.050),CT,bev=0)
    for i in range(3): bx((-.110+.012*i-.004,-.0368,H_),(.0035,.003,.060-.014*(i%2)),CT,bev=0)
    for i in range(26): orb((rn.uniform(-.135,-.095),-.034+rn.uniform(-.004,.004),H_+rn.uniform(-.080,.080)),rn.uniform(.004,.010),MS,(1,.4,1))
    for z in(.40,.46): cyl(z,z+.014,.021,.021,IRON)
    for z in(H_-.05,H_+.05): bx((-.02,0,z),(.013,.080,.012),IRON,bev=.002)
if KW==22:      # the serpent, at his feet
    BZ=mat('serp',(.30,.165,.055),.30,1,voro=(95,.6),bump=(40,.15),var=.3,wear=(1,.70,.34)); EY=em_('eye',(1,.55,.08),6); base=Vector((.47,.02,0)); pts=[];rad=[]; n=150
    for i in range(n+1):
        u=i/n
        if u<.62: v=u/.62; a=v*2*math.pi*2.45+1.0; r=.150-.055*v; pts.append(base+Vector((math.cos(a)*r*1.12,math.sin(a)*r*.75,.026+.060*v))); rad.append(.12+.95*min(1,v*2.2))
        else:
            v=(u-.62)/.38; pe=pts[int(.62*n)-1]; pts.append(Vector((pe.x*(1-v)+(base.x+.03)*v+.075*math.sin(v*5.4),pe.y*(1-v)+(base.y-.05)*v,pe.z+.36*v**1.1))); rad.append(1.07-.42*v)
    o=tube('w',pts,.0265,BZ); keep(o); cu=o.data.splines[0]
    for p,r in zip(cu.points,rad): p.radius=r
    hp_=pts[-1]; HM=Matrix.Translation(hp_+Vector((-.012,-.022,.010)))@Matrix.Rotation(-.35,4,'Z')@Matrix.Rotation(.25,4,'X'); orb((0,0,0),.030,BZ,(.82,1.45,.62),M=HM); orb((0,-.032,-.002),.018,BZ,(.8,1.2,.6),M=HM)
    for q in(-1,1): orb((q*.0165,-.022,.010),.0055,EY,M=HM)
    tb_([HM@Vector((0,-.050,-.004)),HM@Vector((0,-.075,-.010)),HM@Vector((.008,-.092,-.018))],.0014,RED,M=Matrix())
if KW==23:      # the Long Memory: a notch and a tag for each
    TG=mat('tag',(.30,.22,.12),.8,bump=(30,.4),var=.3,wear=(.55,.42,.25)); BN=mat('bone',(.55,.50,.38),.55,bump=(40,.3),var=.2,wear=(.8,.75,.6)); DW=mat('oldwood',(.050,.028,.016),.55,bump=(30,.5),var=.4,wear=(.20,.12,.06)); CT=mat('notch',(.30,.19,.09),.8,bump=None); shaft(.80,.0135,DW); cyl(.70,.84,.0165,.0190,IRON,M=MP); loft([(.82,.015,.013,0),(.86,.027,.0095,0),(.93,.021,.008,0),(.955,.024,.0078,0),(1.03,.013,.0065,0),(1.10,.0008,.0008,0)],DIA,STEEL,MP)
    for s_ in(-1,1): slab([(s_*.012,.80),(s_*.045,.815),(s_*.085,.865),(s_*.050,.835),(s_*.012,.835)],.005,STEEL,MP,.002,[2])
    for i in range(27): z=.17+i*.0155; bx((0,-.0125,z),(.017 if i%5 else .023,.0045,.0040),CT,MP@Matrix.Rotation(rn.uniform(-.25,.25),4,'Y') if False else MP,bev=0)
    for i in range(13):
        z=rn.uniform(.60,.705); a=rn.uniform(-2.7,.0); r=.030; d=Vector((math.cos(a),math.sin(a)*.8,0)); p=MP@Vector((d.x*.016,d.y*.016,z)); e=p+Vector((d.x*rn.uniform(.012,.045),d.y*.03,-rn.uniform(.05,.17))); tb_([p,p.lerp(e,.5)+Vector((d.x*.010,0,.01)),e],.0013,LEAT,M=Matrix())
        T_=Matrix.Translation(e+Vector((0,0,-.016)))@Matrix.Rotation(rn.uniform(-.5,.5),4,'Z')@Matrix.Rotation(rn.uniform(-.25,.25),4,'Y')
        if i%3: slab([(-.011,-.018),(.011,-.018),(.011,.012),(.005,.019),(-.005,.019),(-.011,.012)],.0014,TG if i%2 else IRON,T_,.0008)
        else: loft([(-.030,.0008,.0008,.006),(-.012,.0055,.005,.002),(.014,.007,.006,0)],DIA,BN,T_)
if KW==24:      # the Harvest: a reaping blade, black wheat
    BK=mk('reap',(.055,.055,.062),.24,.9); WH=mat('wheat',(.022,.018,.012),.7,bump=(60,.4),var=.3,wear=(.16,.12,.06)); haft(.58,.0145); cyl(.42,.55,.0205,.0205,IRON); cyl(.565,.585,.018,.010,IRON)
    n=18; top=[];bot=[]
    for i in range(n+1): u=i/n; a=u*2.05; top.append((-.012-.215*math.sin(a)*(1+.10*u),.525+.075*math.sin(u*math.pi*.9)-.30*u**2.1)); 
    for i in range(n+1): u=1-i/n; a=u*2.05; k=.105*(1-u)**.75*(1+.9*math.sin(u*math.pi)); bot.append((-.012-(.200*math.sin(a))*(1+.10*u)+.030*math.sin(u*math.pi),.525+.075*math.sin(u*math.pi*.9)-.30*u**2.1-k))
    slab(top+bot[1:],.0065,BK,None,.002,list(range(n+2,2*n+1)))
    for i in range(11):
        a=rn.uniform(-3.0,-.1); d=Vector((math.cos(a),math.sin(a)*.7,0)); L_=rn.uniform(.10,.20); p=[Vector((d.x*.016,d.y*.02,.33+rn.uniform(-.02,.02))),Vector((d.x*.030,d.y*.034,.33+L_*.55)),Vector((d.x*(.045+.03*rn.random()),d.y*.05,.33+L_))]; tb_([tuple(q) for q in p],.0014,WH); t=(p[2]-p[1]).normalized()
        for j in range(12):
            q=p[2]+t*(.0055*j-.02); s=1 if j%2 else -1; orb(tuple(q+Vector((s*.0042,0,0))),.0040,WH,(.75,.75,1.6))
    for z in(.315,.325,.335): cyl(z,z+.007,.0215,.0215,LEAT)
if KW==25:      # the Headsman, hooded
    HD=mat('hoodcloth',(.010,.007,.009),.95,weave=95,sheen=.04,bump=(16,.5)); CB=mat('cord',(.30,.03,.025),.7,bump=(80,.4)); haft(.66,.016,) ; S2=mk('heads',(.33,.33,.35),.22,.95); axehead(-1,.012,.150,.505,.050,.150,.165,.011,S2); cyl(.43,.58,.024,.024,IRON)
    # a hood drawn over the back of the head and most of the blade
    bm=bmesh.new(); N=40; Rg=[]
    for z,rx,ry,cx_ in((.690,.010,.010,.0),(.672,.040,.028,-.008),(.63,.082,.040,-.026),(.58,.100,.047,-.036),(.52,.102,.050,-.036),(.46,.092,.050,-.028),(.41,.078,.046,-.018),(.365,.052,.038,-.006),(.345,.030,.028,0),(.330,.046,.036,0),(.30,.060,.044,-.004)):
        Rg.append([bm.verts.new((cx_+rx*math.cos(2*math.pi*i/N)*(1+.07*math.sin(i*1.7+z*9)),ry*math.sin(2*math.pi*i/N)*(1+.13*math.sin(i*2.3+z*14)),z+.006*math.sin(i*1.3))) for i in range(N)])
    for r_,q_ in zip(Rg,Rg[1:]):
        for i in range(N): bm.faces.new((r_[i],r_[(i+1)%N],q_[(i+1)%N],q_[i]))
    bm.faces.new(Rg[0]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('w'); bm.to_mesh(me); bm.free(); o=obj('w',me); me.materials.append(HD); place(o); y=o.modifiers.new('u','SUBSURF'); y.render_levels=2
    for q in me.polygons: q.use_smooth=True
    HL=mat('hole',(.0008,.0006,.0006),1,bump=None)
    for x in(-.062,-.018): orb((x,-.0455,.545),.0105,HL,(1.25,.5,.75))
    for z in(.341,.349): bpy.ops.mesh.primitive_torus_add(major_radius=.032,minor_radius=.0048,major_segments=30,minor_segments=8,location=(0,0,z)); o=bpy.context.object; o.data.materials.append(CB); place(o)
    tb_([(.0,-.034,.345),(.012,-.045,.31),(.006,-.046,.26)],.0035,CB); tb_([(.0,-.034,.345),(-.014,-.045,.31),(-.018,-.046,.275)],.0035,CB)
gone('blade','guard','Cone*') if False else None
for o in list(D):
    if o in new: o['weapon']=1
for n in ('blade','guard'): D.remove(D[n])
for o in list(D):
    if o.name.startswith('Cone') or o.name=='Sphere':
        if not o.get('weapon'): D.remove(o)
for o in D:
    if o.name=='tb' or o.name.startswith(('ab','lb')): o.hide_render=True
bpy.ops.wm.save_as_mainfile(filepath=f'/home/claude/doll/wep{KW}.blend'); print('OK',KW,len(new))
