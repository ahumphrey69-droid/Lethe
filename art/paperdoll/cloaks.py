# The seven cloaks, each as two layers: what hangs behind him, and what lies over his shoulders.  cloaks.py kind b|f out w h samples
import sys,os
kind,layer,out,w,h,s=int(sys.argv[1]),sys.argv[2],sys.argv[3],sys.argv[4],sys.argv[5],sys.argv[6]
src=open('/home/claude/doll/render2.py').read().replace("bpy.ops.render.render(write_still=True)","")
os.environ['CLOAK']=''
sys.argv=['x',out,w,h,s,'gothic','mask','arm-1']; exec(src)
from mathutils import noise
D=bpy.data.objects; ck=D['cloak']; hd=D['hood']; random.seed(11+kind)
ck.modifiers.clear() if False else None
def edit(o,f,kill=None):
    bm=bmesh.new(); bm.from_mesh(o.data)
    if f:
        for v in bm.verts: f(v.co)
    if kill: bmesh.ops.delete(bm,geom=[x for x in bm.faces if kill(x.calc_center_median())],context='FACES')
    bm.to_mesh(o.data); bm.free()
zs=[v.co.z for v in ck.data.vertices]; z0,z1=min(zs),max(zs); H=z1-z0
nz=lambda c,a,b,sd: noise.noise(Vector((c.x*a,c.y*b,sd)))*.5+.5
# what is left of the hem; the mesh has a torn one already, a little above z0
def put(o,m): o.data.materials.clear(); o.data.materials.append(m)
def drop(d): return lambda c: setattr(c,'z',z1-(z1-c.z)*d)
def wide(k,swing=0,wave=0,n=17): 
    def f(c):
        t=max(0,min(1,(z1-.10-c.z)/(H-.10))); c.x*=1+k*t; c.y+=wave*t*math.sin(c.x*n+1); c.x+=swing*t*t
    return f
def both(*fs):
    def f(c):
        for g in fs: g(c)
    return f
def coal(m,col,scale,thr,power):       # glowing where the noise says so
    N,Lk=m.node_tree.nodes,m.node_tree.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]
    tc=N.new('ShaderNodeTexCoord'); n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=scale; n.inputs['Detail'].default_value=6; Lk.new(tc.outputs['Object'],n.inputs[0]); a=N.new('ShaderNodeAttribute'); a.attribute_name='ember'
    ad=N.new('ShaderNodeMath'); ad.operation='MULTIPLY'; Lk.new(n.outputs[0],ad.inputs[0]); Lk.new(a.outputs['Fac'],ad.inputs[1]); r=N.new('ShaderNodeMapRange'); r.inputs[1].default_value=thr; r.inputs[2].default_value=thr+.16; r.inputs[4].default_value=power; Lk.new(ad.outputs[0],r.inputs[0]); Lk.new(r.outputs[0],b.inputs['Emission Strength']); b.inputs['Emission Color'].default_value=col
tight=1.0
if kind==0:                             # plain wool: the cloak he always had
    M_=D['hood'].data.materials[0]; f=None; kill=None
elif kind==1:                           # ashes
    M_=mat('ash',(.030,.029,.030),.97,weave=70,sheen=.25,bump=(14,.8),var=.44); f=wide(.05,.02,.02)
    kill=lambda c: c.z<z0+.10+.30*nz(c,9,9,5)**1.6+.16*nz(c,31,27,2)
    for v in ck.data.vertices: pass
elif kind==2:                           # silver mantle, to the hips
    M_=mat('silver',(.23,.255,.31),.52,.35,weave=150,sheen=.35,bump=(5,.12),var=.10); f=both(drop(.60),wide(.10,0,.018,23)); kill=lambda c: False
elif kind==3:                           # the ferryman's: wet, to the ground and along it
    M_=mat('ferry',(.0085,.021,.017),.42,0,weave=60,bump=(9,.5),var=.40,spec=.6); f=both(drop(1.055),wide(.16,.05,.02,13)); kill=lambda c: c.z<.012+.05*nz(c,12,12,8)
elif kind==4:                           # shroud
    M_=mat('shroud',(.050,.049,.055),.98,weave=45,sheen=.6,bump=(30,.9),var=.40); f=wide(-.06,-.03,.03,29)
    kill=lambda c: c.z<z0+.02+.62*nz(c,15,6,1)**2.2+.12*nz(c,55,40,3) or nz(c,26,30,9+c.z*5)>.80 and c.z<z0+.75*H
elif kind==5:                           # oilskin
    M_=mat('oil',(.062,.060,.030),.46,0,bump=(5,.6),voro=(9,.25),wear=(.13,.125,.07),var=.25,spec=.5); f=both(drop(.90),wide(.20)); kill=lambda c: c.z<z1-.86*H
    def f(c,g=both(drop(.90),wide(.14))):
        g(c); t=max(0,min(1,(z1-c.z)/H)); c.y+=.035*t*(1 if math.sin(c.x*31)>0 else -1)*abs(math.sin(c.x*31))**.35      # stiff, square folds
else:                                   # lion skin
    M_=mat('hide',(.13,.065,.022),.85,sheen=.3,bump=(20,.6),var=.35); f=both(drop(.93),wide(-.03,0,.02,9)); kill=lambda c: c.z<z0+.12+.42*abs(nz(c,3.1,3,4)-.5)+.10*nz(c,20,20,6)
edit(ck,f,kill); put(ck,M_)
if kind==1:
    at=ck.data.attributes.new('ember','FLOAT','POINT')
    lows={}
    for v in ck.data.vertices:
        k=round(math.atan2(v.co.x,v.co.y)*14); lows[k]=min(lows.get(k,9),v.co.z)
    for i,v in enumerate(ck.data.vertices): k=round(math.atan2(v.co.x,v.co.y)*14); at.data[i].value=max(0,1-(v.co.z-lows[k])/.17)**1.3+.42
    coal(M_,(1,.17,.02,1),46,.56,3.2)
# ---- over the shoulders: the lower part of the hood, once more, a little larger
bpy.ops.object.select_all(action='DESELECT'); co=hd.copy(); co.data=hd.data.copy(); co.name='mantle'; bpy.context.scene.collection.objects.link(co)
hz=[v.co.z for v in co.data.vertices]; lo,hi=min(hz),max(hz); cx=sum(v.co.x for v in co.data.vertices)/len(hz); cy=sum(v.co.y for v in co.data.vertices)/len(hz)
line=.44
grow={0:.010,1:.010,2:.013,3:.012,4:.009,5:.016,6:.020}[kind]
def up(c):
    d=Vector((c.x-cx,c.y-cy,0)); d.normalize(); c.x+=d.x*grow; c.y+=d.y*grow; c.z+=.004
    if kind==5: c.x+=d.x*.012; c.y+=d.y*.012
    if kind==2: c.z-=.05*max(0,1-(c.z-lo)/(.2*(hi-lo)))
edit(co,up,lambda c: c.z>lo+line*(hi-lo) or (kind in(1,4) and c.z<lo+.05*nz(c,30,30,2)))
bm=bmesh.new(); bm.from_mesh(co.data); bm.normal_update(); out_=sum((f.normal.x*(f.calc_center_median().x-cx)+f.normal.y*(f.calc_center_median().y-cy)) for f in bm.faces)
if out_<0: bmesh.ops.reverse_faces(bm,faces=bm.faces)
bm.to_mesh(co.data); bm.free()
put(co,M_); sm=co.modifiers.new('sol','SOLIDIFY'); sm.thickness=.006 if kind!=6 else .012; sm.offset=1
if kind==1: co.data.attributes.new('ember','FLOAT','POINT')
front=[co]
for o in list(D):          # and the flap that hangs from it on his chest
    if o.type=='MESH' and o not in(ck,hd,co) and not o.hide_render and any(m and m.name.startswith('cloak2') for m in o.data.materials):
        q=o.copy(); q.data=o.data.copy(); q.name='flap'; bpy.context.scene.collection.objects.link(q); print('FLAP',o.name); put(q,M_); d=q.modifiers.new('grow','DISPLACE'); d.strength=.005; d.mid_level=0; front.append(q)
def ball(p,r,m,sc=(1,1,1),name='x'):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r,location=p,segments=24,ring_count=16); o=bpy.context.object; o.scale=sc; o.data.materials.append(m); o.name=name
    for q in o.data.polygons: q.use_smooth=True
    front.append(o); return o
def tube(ps,r,m,taper=None):
    cu=bpy.data.curves.new('t','CURVE'); cu.dimensions='3D'; cu.bevel_depth=r; cu.bevel_resolution=5; sp=cu.splines.new('BEZIER'); sp.bezier_points.add(len(ps)-1)
    for i,(b,p) in enumerate(zip(sp.bezier_points,ps)): b.co=p; b.handle_left_type=b.handle_right_type='AUTO'; b.radius=taper[i] if taper else 1
    cu.materials.append(m); o=bpy.data.objects.new('t',cu); bpy.context.scene.collection.objects.link(o); front.append(o); return o
# where the chest is, just below the collar
ys=[v.co.y for v in co.data.vertices if abs(v.co.x-cx)<.05 and v.co.z<lo+.12*(hi-lo)+.02]; fy=min(v.co.y for v in co.data.vertices if abs(v.co.x-cx)<.06)
if kind==2:
    SI=mat('clasp',(.75,.78,.85),.2,1,bump=(60,.05)); ball((cx,fy-.012,lo+.30*(hi-lo)),.024,SI,(1,.45,1)); ball((cx,fy-.022,lo+.30*(hi-lo)),.011,mat('moon',(.25,.45,.8),.1,0),(1,.6,1))
if kind==3: tube([(cx-.10,fy+.012,lo+.30*(hi-lo)),(cx,fy-.012,lo+.24*(hi-lo)),(cx+.10,fy+.012,lo+.30*(hi-lo))],.0075,mat('rope',(.16,.14,.09),.8,bump=(120,.6)))
if kind==5: 
    for i in range(3): ball((cx+.012,fy-.010+.006*i,lo+(.30-.09*i)*(hi-lo)),.009,mat('horn',(.35,.27,.14),.35),(1,.5,1))
if kind==6:
    PAW=mat('paw',(.115,.060,.022),.92,sheen=.5,bump=(130,1.0),var=.40); CL=mat('claw',(.55,.47,.33),.3); zc=lo+.20*(hi-lo)
    for sx in(-1,1):
        tube([(cx+sx*.17,fy+.09,zc+.10),(cx+sx*.095,fy+.012,zc+.055),(cx+sx*.018,fy-.022,zc+.012),(cx-sx*.034,fy-.030-.012*(sx>0),zc-.050),(cx-sx*.050,fy-.022-.012*(sx>0),zc-.135)],.026,PAW,[1.3,1.1,.85,.85,.95])
        p=(cx-sx*.052,fy-.026-.012*(sx>0),zc-.160); front[-1].name='leg'; ball(p,.035,PAW,(1.05,.72,.85),'pawb')
        for i in range(4): x=p[0]+(i-1.5)*.021; ball((x,p[1]-.018,p[2]-.020),.015,PAW,(.85,1,1.05),'toe'); ball((x,p[1]-.026,p[2]-.036),.0055,CL,(.7,.9,1.9),'claw')
    ball((cx,fy-.040,zc+.005),.030,PAW,(1.05,.7,.9),'knot')
    def fur(o,n,ln,cols,rnd=.35):
        hm=bpy.data.materials.new('fur'); hm.use_nodes=True; nt=hm.node_tree; nt.nodes.clear(); ou=nt.nodes.new('ShaderNodeOutputMaterial'); hb=nt.nodes.new('ShaderNodeBsdfHairPrincipled'); nt.links.new(hb.outputs[0],ou.inputs[0]); hb.parametrization='COLOR'; hb.inputs['Color'].default_value=(*cols,1); hb.inputs['Roughness'].default_value=.45; hb.inputs['Color'].default_value=(*cols,1)
        o.data.materials.append(hm); bpy.context.view_layer.objects.active=o; pm=o.modifiers.new('fur','PARTICLE_SYSTEM'); ps=o.particle_systems[-1].settings; ps.type='HAIR'; ps.count=n; ps.hair_length=ln; ps.hair_step=4; ps.material=len(o.data.materials); ps.root_radius=.9; ps.tip_radius=.1; ps.radius_scale=.0011; ps.brownian_factor=.018; ps.normal_factor=.012; ps.tangent_factor=0; ps.object_align_factor=(0,0,-.030); ps.child_type='SIMPLE'; ps.rendered_child_count=6; ps.child_percent=6; ps.child_radius=.012; ps.clump_factor=.55; ps.length_random=rnd; ps.roughness_2=.004
    fur(ck,5200,.045,(.27,.145,.052)); fur(co,6500,.024,(.055,.027,.010),.5)
body=[o for o in D if o.type in('MESH','CURVE') and not o.hide_render and o not in env and o is not ck and o not in front]
if layer=='b':
    for o in body+front: o.visible_camera=False
    for o in front:
        if o is not co: o.hide_render=True
else:
    ck.hide_render=True
    for o in body: o.is_holdout=True
bpy.ops.render.render(write_still=True)
