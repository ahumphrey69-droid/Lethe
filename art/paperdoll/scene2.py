import sys; sys.path.insert(0,'/home/claude/doll')
from base import *; import mats, bmesh, random
from mats import mat
Y=Vector((0,1,0)); X=Vector((1,0,0)); Z=Vector((0,0,1)); random.seed(4)
# ---- stance: weight on one leg, sword low in the right hand
rot('root',Y,3.2)
for q in 'LR': rot('upperleg01.'+q,Y,-3.2)
rot('spine04',Y,-4); rot('spine03',Z,-7); rot('spine02',Y,-4.5); rot('spine02',X,4); rot('spine01',Z,-3)
rot('neck01',X,6); rot('neck02',Y,3); rot('head',Z,16); rot('head',X,8); rot('head',Y,2)
rot('clavicle.L',Y,3); rot('clavicle.R',Y,-4)
rot('upperarm01.R',Y,-19); rot('upperarm01.R',X,10); rot('lowerarm01.R',X,-14); rot('lowerarm01.R',Y,4); rot('wrist.R',X,6)
rot('upperarm01.L',Y,23); rot('upperarm01.L',X,15); rot('lowerarm01.L',Y,14); rot('lowerarm01.L',X,-6); rot('wrist.L',Y,8)
rot('upperleg01.L',Y,-7); rot('upperleg01.L',X,-13); rot('upperleg01.L',Z,14); rot('lowerleg01.L',X,17); rot('foot.L',Z,8); rot('foot.L',X,-3)
rot('upperleg01.R',Y,3); rot('upperleg01.R',Z,-6); rot('foot.R',Z,-7)
curl('R',(62,68,40),26); curl('L',(30,36,22),12)
# ---- the posed body as plain geometry
for m in list(H.modifiers):
    if m.type=='MASK': m.show_viewport=m.show_render=False
upd(); dg=bpy.context.evaluated_depsgraph_get(); ev=H.evaluated_get(dg)
B=bpy.data.meshes.new_from_object(ev,preserve_all_data_layers=True,depsgraph=dg); B.transform(H.matrix_world)
names=[g.name for g in H.vertex_groups]; W=[{names[g.group]:g.weight for g in v.groups} for v in B.vertices]
COL=bpy.context.scene.collection
def fam(w,keys): return sum(x for n,x in w.items() if any(n.startswith(k) for k in keys))
def piece(name,helper,keys,thr=.5,offset=0,cond=None,smooth=0):
    keep=[i for i,w in enumerate(W) if helper in w and (keys is None or fam(w,keys)>=thr) and (cond is None or cond(B.vertices[i].co))]
    ks=set(keep); mp={o:n for n,o in enumerate(keep)}
    faces=[[mp[v] for v in p.vertices] for p in B.polygons if all(v in ks for v in p.vertices)]
    me=bpy.data.meshes.new(name); me.from_pydata([B.vertices[i].co for i in keep],[],faces); me.update()
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    for _ in range(smooth): bmesh.ops.smooth_vert(bm,verts=[v for v in bm.verts if not v.is_boundary],factor=.5,use_axis_x=True,use_axis_y=True,use_axis_z=True)
    bm.normal_update()
    if offset:
        n={v:v.normal.copy() for v in bm.verts}
        for v in bm.verts: v.co+=n[v]*offset
    bm.to_mesh(me); bm.free(); return obj(name,me)
def obj(name,me): o=bpy.data.objects.new(name,me); COL.objects.link(o); return o
def dress(o,m,thick=.004,sub=2,wr=None,bevel=0):
    for p in o.data.polygons: p.use_smooth=True
    o.data.materials.append(m)
    if thick: s=o.modifiers.new('s','SOLIDIFY'); s.thickness=thick; s.offset=1
    if bevel: b=o.modifiers.new('b','BEVEL'); b.width=bevel; b.segments=2; b.limit_method='ANGLE'
    if sub: s=o.modifiers.new('u','SUBSURF'); s.levels=1; s.render_levels=sub
    if wr:
        for scale,st in wr:
            t=bpy.data.textures.new('w','CLOUDS'); t.noise_scale=scale; t.noise_depth=3; d=o.modifiers.new('d','DISPLACE'); d.texture=t; d.strength=st; d.mid_level=.5; d.texture_coords='GLOBAL'
    return o
def cut(o,z0=None,z1=None):
    bm=bmesh.new(); bm.from_mesh(o.data)
    for z,no in ((z0,(0,0,-1)),(z1,(0,0,1))):
        if z is not None: bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,z),plane_no=no,clear_outer=True)
    bm.to_mesh(o.data); bm.free(); return o
J=lambda b,t=False: (rig.matrix_world@(rig.pose.bones[b].tail if t else rig.pose.bones[b].head)).copy()
LEA=mat('leather',(.105,.05,.026),.46,voro=(95,.5),wear=(.34,.2,.1),bump=(30,.35)); DARK=mat('dark',(.028,.021,.018),.5,voro=(120,.45),wear=(.14,.1,.075),bump=(35,.3))
WOOL=mat('wool',(.035,.034,.04),.92,weave=95,sheen=.35,bump=(16,.4)); LINEN=mat('linen',(.06,.055,.052),.9,weave=130,sheen=.2,bump=(14,.4)); CLOAK=mat('cloak',(.028,.024,.027),.95,weave=80,sheen=.4,bump=(9,.5))
STEEL=mat('steel',(.42,.42,.44),.27,1,bump=(70,.06),var=.16,wear=(.8,.8,.82)); IRON=mat('iron',(.16,.155,.155),.42,1,bump=(45,.25),var=.3,wear=(.55,.53,.5)); BRASS=mat('brass',(.5,.33,.13),.36,1,bump=(40,.2),var=.3)
SKIN=mats.skin()
WAIST=J('spine04').z+.0
TORSO=('spine','breast','clavicle','shoulder01'); ARM=('upperarm','lowerarm','shoulder01','clavicle'); LEG=('upperleg','lowerleg','pelvis')
head=piece('headskin','body',('head','jaw','neck','oculi','orbicularis','levator','temporalis','risorius','oris','special','tongue','eye','spine01','spine02','clavicle'),.3); dress(head,SKIN,0,2)
dress(piece('trousers','helper-tights',LEG+('spine05','foot'),.4,.006),WOOL,.003,2,[(.09,.02),(.03,.006)])
dress(piece('sleeves','helper-tights',ARM+('spine','breast'),.4,.007),LINEN,.003,2,[(.07,.022),(.025,.006)])
jer=piece('jerkin','helper-tights',TORSO+('pelvis','upperleg01'),.45,.021,lambda c:c.z>WAIST-.16,3); dress(jer,LEA,.007,2,[(.16,.008)])
print('waist',WAIST,'verts',len(jer.data.vertices))
# ---- under the armor, a wool skirt; over it, hanging leather plates
BASE=piece('collide','helper-tights',None,0,.010); BASE.data.materials.clear()
from mathutils.bvhtree import BVHTree
TRUNK=piece('trunk','helper-tights',TORSO+LEG,.5,.012); TRUNK.hide_render=True
bv=BVHTree.FromPolygons([v.co.copy() for v in TRUNK.data.vertices],[tuple(p.vertices) for p in TRUNK.data.polygons])
hips=[v.co for v in TRUNK.data.vertices if abs(v.co.z-(WAIST-.12))<.05]; cx=sum(c.x for c in hips)/len(hips); cy=sum(c.y for c in hips)/len(hips)
def around(a,z):          # the body's surface at an angle round the hips; 0 is the front
    d=Vector((math.sin(a),-math.cos(a),0)); p,n,_,_=bv.ray_cast(Vector((cx,cy,z))+d*.6,-d,.58); return (p-Vector((cx,cy,z))).dot(d) if p else .12
def wide(a,z): return max(around(a+k*.12,zz) for k in (-1,0,1) for zz in (z,WAIST-.10,WAIST-.14) if zz>=z-.001 or zz==z)
for s in 'LR':
    dress(piece('hand'+s,'body',('wrist.'+s,'metacarpal','finger'),.5,.003,lambda c,s=s:(c.x>0)==(s=='L')),DARK,.0015,2)
    a,b=J('lowerarm01.'+s),J('wrist.'+s)
    dress(piece('bracer'+s,'helper-tights',('lowerarm',),.6,.017,lambda c,s=s,a=a,b=b:(c.x>0)==(s=='L') and .22<(c-a).dot(b-a)/(b-a).length_squared<1.02,1),DARK,.006,2)
    dress(piece('boot'+s,'helper-tights',('lowerleg','foot','toe'),.6,.013,lambda c,s=s:(c.x>0)==(s=='L') and c.z<.47,1),DARK,.007,2,[(.06,.014)])
    dress(cut(piece('cuff'+s,'helper-tights',('lowerleg',),.6,.024,lambda c,s=s:(c.x>0)==(s=='L'),1),.40,.47),LEA,.006,2)
    a,b=J('upperarm01.'+s),J('lowerarm01.'+s)
    for k,(lo,hi,of) in enumerate(((-.35,.24,.040),(.05,.5,.030))):
        dress(piece(f'spaul{k}{s}','helper-tights',('upperarm','shoulder01','clavicle'),.35,of,lambda c,s=s,a=a,b=b,lo=lo,hi=hi:(c.x>0)==(s=='L') and lo<(c-a).dot(b-a)/(b-a).length_squared<hi and (c.x if s=='L' else -c.x)>abs(a.x)-.03,3),LEA,.008,2)
def band(name,z,h,of,m,thick=.005):
    o=cut(piece(name,'helper-tights',TORSO+('pelvis','upperleg01'),.4,of,lambda c:abs(c.z-z)<.14,6),z-h/2,z+h/2); return dress(o,m,thick,2)
band('belt',WAIST-.01,.05,.036,DARK)
PL=[]
# a tube along points
def tube(name,pts,r,m,flat=None):
    cu=bpy.data.curves.new(name,'CURVE'); cu.dimensions='3D'; sp=cu.splines.new('NURBS'); sp.points.add(len(pts)-1)
    for p,q in zip(sp.points,pts): p.co=(*q,1)
    sp.use_endpoint_u=True; sp.order_u=3; cu.bevel_depth=r; cu.bevel_resolution=4
    o=bpy.data.objects.new(name,cu); COL.objects.link(o); cu.materials.append(m); return o
def front(x,z):       # the front of the jerkin at x,z
    dgx=bpy.context.evaluated_depsgraph_get(); best=None
    for o in (jer,):
        ok,p,n,_=o.evaluated_get(dgx).ray_cast(Vector((x,-1.5,z)),Vector((0,1,0)))
        if ok and (best is None or p.y<best.y): best=p
    return best or Vector((x,-.2,z))
upd()
# lacing down the chest, buckle, strap with pouch
for i in range(7):
    z=WAIST+.10+i*.043
    for sx in (-1,1): p=front(.016*sx,z); q=front(-.016*sx,z+.036); tube('lace',[p+Vector((0,-.003,0)),(p+q)/2+Vector((0,-.012,0)),q+Vector((0,-.003,0))],.0026,LINEN)
def box(name,loc,size,m,bev=.004,rotz=0):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc); o=bpy.context.object; o.name=name; o.scale=size; bpy.ops.object.transform_apply(location=False,rotation=False); b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=3; o.data.materials.append(m); o.rotation_euler.z=rotz
    for p in o.data.polygons: p.use_smooth=True
    return o
p=front(0,WAIST-.01); y=p.y-.018
for d in ((-.032,0,.008,.062),(.032,0,.008,.062),(0,.028,.07,.008),(0,-.028,.07,.008)): box('buckle',(p.x+d[0],y,WAIST-.01+d[1]),(d[2],.009,d[3]),BRASS)
box('tongue',(p.x+.012,y-.004,WAIST-.01),(.05,.005,.006),BRASS)
# ---- sword
def sword():
    a=J('finger2-1.R'); b=J('finger5-1.R'); mid=(J('finger3-1.R')+J('finger3-2.R',True)+J('finger4-1.R')+J('finger4-2.R',True))/4
    d=(a-b).normalized()                      # along the fist, toward the thumb
    d=(d+Vector((-.10,-.12,-.55))).normalized() if d.z<0 else (Vector((d.x,d.y,-abs(d.z)))+Vector((-.1,-.1,-.4))).normalized()
    side=d.cross(Vector((0,1,0))).normalized(); up=side.cross(d).normalized()
    M=Matrix((side,up,d)).transposed().to_4x4(); M.translation=mid
    bm=bmesh.new(); prof=lambda w,t:[(-w,0),(-w*.35,-t),(0,-t*.55),(w*.35,-t),(w,0),(w*.35,t),(0,t*.55),(-w*.35,t)]
    rings=[]
    for z,w,t in ((.075,.026,.0042),(.3,.0245,.0038),(.62,.0215,.0034),(.82,.017,.003),(.90,.009,.002),(.935,.0008,.0006)): rings.append([bm.verts.new((x,y,z)) for x,y in prof(w,t)])
    for r,q in zip(rings,rings[1:]):
        for i in range(8): bm.faces.new((r[i],r[(i+1)%8],q[(i+1)%8],q[i]))
    bm.faces.new(rings[0]); bm.faces.new(rings[-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('blade'); bm.to_mesh(me); bm.free(); o=obj('blade',me); me.materials.append(STEEL); o.matrix_world=M
    def cyl(z0,z1,r0,r1,m,seg=24):
        bpy.ops.mesh.primitive_cone_add(vertices=seg,radius1=r0,radius2=r1,depth=abs(z1-z0),location=(0,0,(z0+z1)/2)); c=bpy.context.object; c.data.materials.append(m); c.matrix_world=M@c.matrix_world
        for p in c.data.polygons: p.use_smooth=True
        b=c.modifiers.new('b','BEVEL'); b.width=.002; b.segments=2; return c
    cyl(-.10,.065,.0135,.0155,DARK)
    for i in range(12): cyl(-.09+i*.013,-.0865+i*.013,.0162,.0162,IRON if i in(0,11) else DARK)
    g=box('guard',(0,0,.07),(.20,.02,.015),IRON,.005); g.matrix_world=M@g.matrix_world
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.026,location=(0,0,-.122)); s=bpy.context.object; s.scale=(1,.62,1); s.data.materials.append(IRON); s.matrix_world=M@Matrix.Translation((0,0,-.122))@Matrix.Diagonal((1,.62,1,1))
    for p in s.data.polygons: p.use_smooth=True
sword()
# ---- hood and cloak, dropped on as real cloth
def collider(o,t=.006): o.modifiers.new('c','COLLISION'); o.collision.thickness_outer=t; o.collision.cloth_friction=22
collider(BASE,.012); headc=piece('headc','body',('head','jaw','neck'),.3,.006); collider(headc,.012)
hc=J('head'); top=max(v.co.z for v in head.data.vertices); hx,hy=hc.x,(min(v.co.y for v in head.data.vertices if v.co.z>hc.z)+max(v.co.y for v in head.data.vertices if v.co.z>hc.z))/2
def grid(name,fn,nu,nv,closed=False):
    vs=[fn(i/(nu-1),j/(nv-1)) for j in range(nv) for i in range(nu)]; fs=[(j*nu+i,j*nu+i+1,(j+1)*nu+i+1,(j+1)*nu+i) for j in range(nv-1) for i in range(nu-1)]
    me=bpy.data.meshes.new(name); me.from_pydata(vs,[],fs); me.update(); return obj(name,me)
sh=J('shoulder01.L').z
def hood(u,v):
    a=math.radians(-180+360*u); 
    # v from the crown to the hem on the shoulders; the opening is where the face is
    prof=((0,.02,top+.095),(.1,.095,top+.06),(.25,.150,top-.03),(.45,.165,top-.14),(.6,.160,top-.235),(.72,.170,top-.30),(.88,.205,sh+.105),(1,.262,sh+.055))
    for (v0,r0,z0),(v1,r1,z1) in zip(prof,prof[1:]):
        if v<=v1: t=(v-v0)/(v1-v0); r=r0+(r1-r0)*t; z=z0+(z1-z0)*t; break
    x,y=math.sin(a)*r*(1 if v>.75 else .93),-math.cos(a)*r*(1.12 if v<.7 else 1)
    if v<.7: y-=.018
    return (hx*(1-v)+x,hy+y+(.02 if v<.7 else .045*v),z)
hd=grid('hood',hood,97,64)
bm=bmesh.new(); bm.from_mesh(hd.data)
fz0,fz1=top-.245,top-.012
bmesh.ops.delete(bm,geom=[f for f in bm.faces if (lambda c: c.y<hy-.015 and fz0<c.z<fz1 and abs(c.x-hx)<.095*math.sqrt(max(0,1-((c.z-(fz0+fz1)/2)/((fz1-fz0)/2))**2))**.6)(f.calc_center_median())],context='FACES')
bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.0005); bm.to_mesh(hd.data); bm.free()
def cloak(u,v):
    a=math.radians(-118+236*u); r=.20+.10*min(1,v*5)+.26*v; k=1+.05*math.sin(a*11+2)*v
    return (math.sin(a)*r*k*1.0,.045+math.cos(a)*r*k*.62+.03*v, sh+.05-.03*abs(math.sin(a))-v*(sh-.10))
ck=grid('cloak',cloak,121,110)
def cloth(o,pin=None,frames=70,mass=.35,bend=.6):
    if pin: g=o.vertex_groups.new(name='pin'); g.add(pin,1,'REPLACE')
    c=o.modifiers.new('cloth','CLOTH'); s=c.settings; s.quality=7; s.mass=mass; s.tension_stiffness=18; s.compression_stiffness=18; s.shear_stiffness=6; s.bending_stiffness=bend; s.air_damping=2
    if pin: s.vertex_group_mass='pin'
    c.collision_settings.distance_min=.005; c.collision_settings.use_self_collision=False; c.collision_settings.collision_quality=4; c.point_cache.frame_end=frames; return c
def skirt(u,v):
    a=math.radians(-172+344*u); z=WAIST-.03-v*.52; r=(around(a,WAIST-.06)+.018)*(1-min(1,v*3))+(.215+.075*v)*min(1,v*3); r*=1+.055*v*math.sin(a*13+1)
    return (cx+math.sin(a)*r*1.08,cy-math.cos(a)*r*.92,z)
ws=grid('wskirt',skirt,150,46)
cloth(ck,list(range(121)),80,.45,.6); cloth(hd,None,46,.28,.7); cloth(ws,list(range(300)),60,.35,.5)
sc=bpy.context.scene; sc.frame_start=1; sc.frame_end=80
import time; t0=time.time(); freeze={}
def snap(o):
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()); me=bpy.data.meshes.new_from_object(e); o.modifiers.clear(); o.data=me
for f in range(1,81):
    sc.frame_set(f)
    if f==46: snap(hd)
    if f==60: snap(ws)
snap(ck); print('cloth',round(time.time()-t0),'s')
dress(hd,CLOAK,.004,1,[(.05,.006)]); dress(ck,CLOAK,.003,1,[(.08,.012)]); dress(ws,WOOL,.004,1,[(.04,.004)])
BASE.hide_render=headc.hide_render=True
# plates of hardened leather, overlapping, over the wool
sm=BVHTree.FromObject(ws,bpy.context.evaluated_depsgraph_get())
def out(a,z):
    d=Vector((math.sin(a),-math.cos(a),0)); o=Vector((cx,cy,z)); p=sm.ray_cast(o+d*.29,-d,.28)[0]; return max((p-o).dot(d) if p else .15,around(a,z) if z>WAIST-.2 else 0)
import json; rivets=[]
def plate(a0,a1,z0,z1,lift,name,m,rows=9,cols=7):
    prof=[]; r=0
    for j in range(rows):
        t=j/(rows-1); z=z0+(z1-z0)*t; r=max(r-.002,max(out(a0+(a1-a0)*k/4,z) for k in range(5))); prof.append((z,r+lift+.012*t))
    vs=[];fs=[]
    for j,(z,r) in enumerate(prof):
        for i in range(cols):
            u=i/(cols-1); a=a0+(a1-a0)*u; edge=abs(2*u-1); drop=(-.018*(1-edge**2)) if j==rows-1 else 0; rr=r-.010*edge**2; vs.append((cx+math.sin(a)*rr,cy-math.cos(a)*rr,z+drop))
    for j in range(rows-1):
        for i in range(cols-1): k=j*cols+i; fs.append((k,k+1,k+cols+1,k+cols))
    me=bpy.data.meshes.new(name); me.from_pydata(vs,[],fs); o=obj(name,me); dress(o,m,.0075,2,[(.10,.007)])
    for i in (1,cols-2):
        for j in (rows-2,): p=Vector(vs[j*cols+i]); a=math.atan2(p.x-cx,cy-p.y); rivets.append((list(p+Vector((math.sin(a),-math.cos(a),0))*.009),[math.sin(a),-math.cos(a),0]))
    rim=[Vector(vs[(rows-1)*cols+i]) for i in range(cols)]; n=lambda p:(p-Vector((cx,cy,p.z))).normalized(); tube('rim',[p+n(p)*.004 for p in rim],.0042,DARK)
A=math.radians
for a0,a1,zz,l in ((-168,-128,.80,.010),(-134,-92,.79,.016),(-98,-54,.775,.022),(-60,-16,.79,.016),(16,60,.79,.016),(54,98,.775,.022),(92,134,.79,.016),(128,168,.80,.010)): plate(A(a0),A(a1),WAIST-.035,zz,l,'plate',LEA)
for a0,a1,zz,l in ((-92,-46,.955,.034),(46,92,.955,.034)): plate(A(a0),A(a1),WAIST-.03,zz,l,'hipplate',LEA,6)
plate(A(-13),A(13),WAIST-.03,.70,.013,'tabard',CLOAK,12)
json.dump({'rivets':rivets,'waist':WAIST,'c':[cx,cy]},open('/home/claude/doll/fig.json','w'))
bpy.ops.wm.save_as_mainfile(filepath='/home/claude/doll/figure.blend'); print('saved',cx,cy)
