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
