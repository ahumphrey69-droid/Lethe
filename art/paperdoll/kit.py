# Opens the approved figure and offers the tools the six armors are made with.
import bpy,bmesh,math,random,sys
from mathutils import Vector,Matrix
from mathutils.bvhtree import BVHTree
sys.path.insert(0,'/home/claude/doll'); from mats import mat; import mats
bpy.ops.wm.open_mainfile(filepath='/home/claude/doll/figure2.blend'); random.seed(4)
D=bpy.data.objects; H=D['Human']; rig=D['Human.rig']; COL=bpy.context.scene.collection
M_={m.name:m for m in bpy.data.materials}
for m in list(H.modifiers):
    if m.type=='MASK': m.show_viewport=m.show_render=False
H.hide_viewport=False; H.hide_set(False); bpy.context.view_layer.update()
src=open('/home/claude/doll/scene2.py').read()
def part(a,b): i=src.index(a); return src[i:src.index(b,i)]
Y=Vector((0,1,0)); X=Vector((1,0,0)); Z=Vector((0,0,1))
upd=lambda: bpy.context.view_layer.update()
exec(part("upd(); dg=bpy.context","J=lambda").replace("COL=bpy.context.scene.collection","")); exec(part("J=lambda","LEA=mat"))
TORSO=('spine','breast','clavicle','shoulder01'); ARM=('upperarm','lowerarm','shoulder01','clavicle'); LEG=('upperleg','lowerleg','pelvis')
exec(part("def tube(","def front(")); exec(part("def box(","p=front(0,WAIST"))
WAIST=J('spine04').z
TRUNK=D['trunk']; bv=BVHTree.FromPolygons([v.co.copy() for v in TRUNK.data.vertices],[tuple(p.vertices) for p in TRUNK.data.polygons])
import json; J_=json.load(open('/home/claude/doll/fig.json')); cx,cy=J_['c']
exec(part("def around(","for s in 'LR':")); ws=D['wskirt']; sm=BVHTree.FromObject(ws,bpy.context.evaluated_depsgraph_get()); exec(part("def out(","for a0,a1,zz,l in").replace("DARK","M_['dark2']"))
A=math.radians
def bvh(o): return BVHTree.FromPolygons([v.co.copy() for v in o.data.vertices],[tuple(p.vertices) for p in o.data.polygons])
def gone(*names):
    for o in list(D):
        if any(o.name==n or o.name.startswith(n+'.') or (n.endswith('*') and o.name.startswith(n[:-1])) for n in names): D.remove(o)
def re_mat(names,m):
    for n in names:
        o=D[n]; o.data.materials.clear(); o.data.materials.append(m)
tb=piece('tb','helper-tights',TORSO+('pelvis',),.45,0,None,2); tb.hide_render=True; TB=bvh(tb)
sl=lambda z:[v.co for v in tb.data.vertices if abs(v.co.z-z)<.025]
def mid(z): s=sl(z); return Vector(((min(c.x for c in s)+max(c.x for c in s))/2,(min(c.y for c in s)+max(c.y for c in s))/2,z))
CHEST=WAIST+.30; Tlo,Thi=mid(WAIST-.08),mid(CHEST)
limb={}
for s in 'LR':
    k=lambda c,s=s:(c.x>0)==(s=='L')
    a=piece('ab'+s,'helper-tights',('upperarm','lowerarm','shoulder01'),.6,0,k,1); l=piece('lb'+s,'helper-tights',('upperleg','lowerleg','foot'),.6,0,k,1)
    a.hide_render=l.hide_render=True; limb['a'+s],limb['l'+s]=bvh(a),bvh(l)
def frame(P,Q):
    ax=(Q-P).normalized(); F=(-Y-ax*(-Y).dot(ax)).normalized(); return ax,F,ax.cross(F).normalized()      # front, and one side
def radius(b,P,d,default):
    p=b.ray_cast(P+d*.45,-d,.45)[0]; return (p-P).dot(d) if p else default
def wrap(b,P,Q,t0,t1,a0,a1,lift,m,name='wrap',cols=24,rows=4,thick=.004,sub=2,smooth=2,shape=None,bevel=0,default=.05,closed=False,wr=None):
    """A plate bent round a limb or the trunk. t along P-Q, angle from the front, lift(t01,a01) above the body."""
    ax,F,S=frame(P,Q); R=[]
    for j in range(rows):
        t=t0+(t1-t0)*j/(rows-1); C=P+(Q-P)*t; R.append([radius(b,C,F*math.cos(a)+S*math.sin(a),default) for a in (a0+(a1-a0)*i/(cols-1) for i in range(cols))])
    for _ in range(smooth): R=[[ (R[j][max(0,i-1)]+2*R[j][i]+R[j][min(cols-1,i+1)]+R[max(0,j-1)][i]+R[min(rows-1,j+1)][i])/6 for i in range(cols)] for j in range(rows)]
    vs=[];fs=[]
    for j in range(rows):
        for i in range(cols):
            u,v=i/(cols-1),j/(rows-1); a=a0+(a1-a0)*u; t=t0+(t1-t0)*v; dt=shape(u,v) if shape else 0; d=F*math.cos(a)+S*math.sin(a); vs.append(P+(Q-P)*t+ax*dt+d*(R[j][i]+(lift(v,u) if callable(lift) else lift)))
    for j in range(rows-1):
        for i in range(cols-1): k=j*cols+i; fs.append((k,k+1,k+cols+1,k+cols))
    me=bpy.data.meshes.new(name); me.from_pydata(vs,[],fs); bm=bmesh.new(); bm.from_mesh(me)
    if closed: bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.0015)
    n=sum(((f.calc_center_median()-(P+Q)/2)-ax*(f.calc_center_median()-(P+Q)/2).dot(ax)).dot(f.normal) for f in bm.faces)
    if n<0: bmesh.ops.reverse_faces(bm,faces=bm.faces)
    bm.to_mesh(me); bm.free(); o=obj(name,me); dress(o,m,thick,sub,wr,bevel); o['vs']=[c for v in vs for c in v]; o['g']=(cols,rows); return o
def at(o,i,j): c,r=o['g']; k=3*((j%r)*c+(i%c)); return Vector(o['vs'][k:k+3])
def stud(p,n,r,m,flat=.55,name='stud'):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12,ring_count=8,radius=r,location=p); o=bpy.context.object; o.name=name; o.scale=(1,1,flat); o.rotation_euler=n.to_track_quat('Z','Y').to_euler(); o.data.materials.append(m)
    for q in o.data.polygons: q.use_smooth=True
    return o
def edge(o,j,m,r=.0032,name='rimw'):
    c,_=o['g']; n=[at(o,i,j) for i in range(c)]; return tube(name,n,r,m)
def ball(p,r,m,sc=(1,1,1),name='cop'):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=28,ring_count=18,radius=r,location=p); o=bpy.context.object; o.name=name; o.scale=sc; o.data.materials.append(m)
    for q in o.data.polygons: q.use_smooth=True
    return o
def settle(gap=.010,over=()):
    """The mantle lies on whatever is worn, never under it."""
    dg=bpy.context.evaluated_depsgraph_get(); T=[BVHTree.FromObject(o,dg) for o in D if o.type=='MESH' and not o.hide_render and o.name.split('.')[0] in over]
    hd=D['hood']; me=hd.data; low=J('neck01').z+.045
    for _ in range(3):
        for v in me.vertices:
            if v.co.z>low: continue
            for t in T:
                p,n,_i,d=t.find_nearest(v.co,.09)
                if p is None: continue
                s=(v.co-p).dot(n)
                if s<gap: v.co+=n*min(.03,(gap-s))*(1 if v.co.z<low-.03 else (low-v.co.z)/.03)
        bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.smooth_vert(bm,verts=[v for v in bm.verts if v.co.z<low-.01],factor=.35,use_axis_x=True,use_axis_y=True,use_axis_z=True); bm.to_mesh(me); bm.free()
