import bpy,bmesh,math,random,sys
from mathutils import Vector,noise
sys.path.insert(0,'/home/claude/doll'); from mats import mat
bpy.ops.wm.open_mainfile(filepath='/home/claude/doll/figure.blend'); D=bpy.data.objects; random.seed(7)
def remat(names,m):
    for n in names:
        o=D[n]; o.data.materials.clear(); o.data.materials.append(m)
LEA=mat('leather2',(.052,.027,.016),.56,voro=(140,.22),wear=(.20,.115,.06),bump=(26,.5),var=.34); DARK=mat('dark2',(.017,.0135,.012),.55,voro=(150,.22),wear=(.10,.07,.05),bump=(30,.4),var=.3)
IRON=mat('iron2',(.11,.108,.11),.44,1,bump=(40,.35),var=.35,wear=(.5,.48,.46)); STEEL=mat('steel2',(.46,.47,.49),.30,1,bump=(120,.02),var=.02); CLOAK=mat('cloak2',(.030,.012,.013),.95,weave=80,sheen=.35,bump=(9,.5),var=.35); WOOL=mat('wool2',(.020,.020,.023),.93,weave=95,sheen=.25,bump=(16,.5))
BONE=mat('bone',(.42,.35,.25),.55,bump=(40,.3))
remat([o.name for o in D if o.name.startswith(('plate','hipplate'))]+['jerkin','spaul0L','spaul0R','cuffL','cuffR'],LEA); remat(['spaul1L','spaul1R','belt','bracerL','bracerR','bootL','bootR','handL','handR'],DARK); remat(['trousers','sleeves'],WOOL); remat(['cloak','hood','tabard'],CLOAK); remat(['wskirt'],WOOL); remat(['blade'],STEEL); remat(['guard'],IRON)
C=bpy.context.scene.collection
# cloak: wider toward the ground, torn at the hem
ck=D['cloak']; bm=bmesh.new(); bm.from_mesh(ck.data); zs=[v.co.z for v in bm.verts]; z0,z1=min(zs),max(zs)
for v in bm.verts:
    t=max(0,min(1,(z1-.12-v.co.z)/(z1-z0-.12))); f=1+.62*t**1.2; v.co.x*=f; v.co.y+=.05*t+.05*t*math.sin(v.co.x*17+1)
tear=lambda c: z0+.05+.17*(noise.noise(Vector((c.x*7,c.y*7,3)))*.5+.5)+.10*(noise.noise(Vector((c.x*24,1,c.y*20)))*.5+.5)
bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.calc_center_median().z<tear(f.calc_center_median())],context='FACES'); bm.to_mesh(ck.data); bm.free()
# hood: pulled forward and down over the eyes
hd=D['hood']; me=hd.data; top=max(v.co.z for v in me.vertices); hy=sum(v.co.y for v in me.vertices if v.co.z>top-.1)/len([1 for v in me.vertices if v.co.z>top-.1])
for v in me.vertices:
    up=max(0,min(1,(v.co.z-(top-.30))/.16)); fr=max(0,min(1,(hy+.02-v.co.y)/.12)); k=up*fr
    v.co.y-=.100*k; v.co.z-=.062*k*max(0,min(1,(v.co.z-(top-.14))/.1)); v.co.x*=1+.05*k
# a beard, and grime
hs=D['headskin']; mm=hs.data.materials[0]; nt=mm.node_tree; N,L=nt.nodes,nt.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]; src=b.inputs['Base Color'].links[0].from_socket
z=hs.data; zz=[v.co for v in z.vertices]; htop=max(c.z for c in zz); fy=min(c.y for c in zz if c.z>htop-.25)
att=z.attributes.new('beard','FLOAT','POINT')
for i,v in enumerate(z.vertices):
    c=v.co; h=htop-c.z; jaw=max(0,min(1,(h-.148)/.018))*max(0,min(1,(.262-h)/.03)); lips=math.exp(-((h-.177)/.008)**2)*math.exp(-(c.x/.026)**2); att.data[i].value=jaw*(1-.85*lips)*max(0,min(1,(fy+.115-c.y)/.03))
a=N.new('ShaderNodeAttribute'); a.attribute_name='beard'; ns=N.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value=190; ns.inputs['Detail'].default_value=4
mu=N.new('ShaderNodeMath'); mu.operation='MULTIPLY'; L.new(a.outputs['Fac'],mu.inputs[0]); mr=N.new('ShaderNodeMapRange'); mr.inputs[1].default_value=.35; mr.inputs[2].default_value=.6; mr.inputs[3].default_value=.72; mr.inputs[4].default_value=1; L.new(ns.outputs[0],mr.inputs[0]); L.new(mr.outputs[0],mu.inputs[1])
mx=N.new('ShaderNodeMix'); mx.data_type='RGBA'; L.new(mu.outputs[0],mx.inputs[0]); L.new(src,mx.inputs[6]); mx.inputs[7].default_value=(.022,.013,.009,1); L.new(mx.outputs[2],b.inputs['Base Color'])
pt=hs.vertex_groups.new(name='beard')
for i in range(len(z.vertices)):
    w=att.data[i].value
    if w>.12: pt.add([i],w,'REPLACE')
# helper geometry on the armor's surface
dg=bpy.context.evaluated_depsgraph_get(); hit=[D[n].evaluated_get(dg) for n in ('jerkin','belt')]+[o.evaluated_get(dg) for o in D if o.name.startswith(('plate','hipplate'))]
def front(x,zz,way=-1):
    best=None
    for o in hit:
        ok,p,n,_=o.ray_cast(Vector((x,way*1.5,zz)),Vector((0,-way,0)))
        if ok and (best is None or way*(p.y-best[0].y)>0): best=(p.copy(),n.copy())
    return best
def stud(p,n,r,m):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,radius=r,location=p); o=bpy.context.object; o.scale=(1,1,.55); o.rotation_euler=n.to_track_quat('Z','Y').to_euler(); o.data.materials.append(m)
    for q in o.data.polygons: q.use_smooth=True
import json; J_=json.load(open('/home/claude/doll/fig.json')); W=J_['waist']
# strap over the shoulder, with studs and a buckle
pts=[]
for i in range(21):
    t=i/20; x=-.165+.31*t; zz=W+.36-.37*t; h=front(x,zz)
    if h: pts.append((h[0]+Vector((0,-.007,0)),h[1]))
me=bpy.data.meshes.new('strap'); vs=[];fs=[]
for i,(p,n) in enumerate(pts):
    d=(pts[min(i+1,len(pts)-1)][0]-pts[max(i-1,0)][0]).normalized(); s=n.cross(d).normalized()*.021; vs+= [p-s,p+s]
    if i: k=2*i; fs.append((k-2,k-1,k+1,k))
me.from_pydata(vs,[],fs); st=bpy.data.objects.new('strap',me); C.objects.link(st); me.materials.append(DARK); s=st.modifiers.new('s','SOLIDIFY'); s.thickness=.007; s.offset=0; u=st.modifiers.new('u','SUBSURF'); u.render_levels=2
for i in range(1,20,2): stud(pts[i][0]+pts[i][1]*.004,pts[i][1],.0062,IRON)
for p,n in J_['rivets']: stud(Vector(p),Vector(n),.0075,IRON)
# pouch, and a key ring of small bones
def lump(loc,sc,m,rot=0):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc); o=bpy.context.object; o.scale=sc; o.rotation_euler=(0,0,rot); o.data.materials.append(m); a=o.modifiers.new('u','SUBSURF'); a.levels=a.render_levels=3
    for q in o.data.polygons: q.use_smooth=True
    return o
pass
bpy.ops.wm.save_as_mainfile(filepath='/home/claude/doll/figure2.blend')
