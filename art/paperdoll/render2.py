import bpy,sys,math,time,bmesh,random
from mathutils import Vector
sys.path.insert(0,'/home/claude/doll'); from mats import mat
a=sys.argv[1:]; out,w,h,s,style=a[0],int(a[1]),int(a[2]),int(a[3]),a[4]; flag=a[5] if len(a)>5 else ''; src=a[6] if len(a)>6 else 'figure2'
bpy.ops.wm.open_mainfile(filepath=f'/home/claude/doll/{src}.blend'); sc=bpy.context.scene; random.seed(3)
for o in list(bpy.data.objects):
    if o.type=='ARMATURE' or o.name=='Human': o.hide_render=True
NC=__import__('os').environ.get('CLOAK','')
if NC=='none': bpy.data.objects['cloak'].hide_render=True
def look(o,t): o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); cam.data.lens=98; cam.location=(-.62,-5.6,.80); look(cam,(-.03,0,1.06)); sc.camera=cam; cam.data.dof.use_dof=False
def area(loc,to,e,col,size):
    l=bpy.data.lights.new('l','AREA'); l.energy=e; l.color=col; l.size=size; o=bpy.data.objects.new('l',l); sc.collection.objects.link(o); o.location=loc; look(o,to)
L={'gothic':[((-1.25,-2.0,2.75),(0,-.1,1.25),92,(1,.64,.38),.22),((1.15,.62,2.2),(0,0,1.25),58,(.36,.5,1),.35),((-1.15,.62,1.7),(0,0,1.15),30,(1,.5,.25),.25),((1.0,-3,.9),(0,0,1.0),9,(.5,.55,.9),2.5),((-.9,-1.9,.75),(0,-.05,.22),13,(1,.62,.36),.5),((.95,.45,.5),(.1,0,.25),9,(.36,.5,1),.3)],
 'shadow':[((-1.35,.75,2.3),(0,0,1.25),95,(1,.55,.28),.22),((1.4,.8,2.1),(0,0,1.15),70,(.35,.5,1),.3),((-1.9,-1.5,1.7),(-.1,0,1.1),7,(1,.6,.35),.2)],
 'ink':[((-1.8,-2.2,2.6),(0,0,1.25),120,(1,1,1),.25),((1.6,1.2,2),(0,0,1.2),40,(1,1,1),.4),((1.2,-3,1),(0,0,1),6,(1,1,1),2.5)]}
for l in L[style]: area(*l)
if style!='ink':
    ST=mat('stone',(.026,.026,.031),.85,bump=(7,.9),voro=(16,.25),var=.35,wear=(.06,.06,.065)); bricks=[]
    z=0; row=0
    while z<2.5:
        hh=random.uniform(.17,.23); x=-1.6+(row%2)*.2
        while x<1.6:
            ww=random.uniform(.30,.50); bpy.ops.mesh.primitive_cube_add(size=1,location=(x+ww/2,1.05+random.uniform(-.018,.018),z+hh/2)); o=bpy.context.object; o.scale=(ww-.014,.3,hh-.014); bpy.ops.object.transform_apply(location=False,rotation=False)
            b=o.modifiers.new('b','BEVEL'); b.width=.018; b.segments=3; sb=o.modifiers.new('s','SUBSURF'); sb.subdivision_type='SIMPLE'; sb.render_levels=4; t=bpy.data.textures.new('t','CLOUDS'); t.noise_scale=.11; t.noise_depth=4; d=o.modifiers.new('d','DISPLACE'); d.texture=t; d.strength=.035; d.texture_coords='GLOBAL'; o.data.materials.append(ST)
            for q in o.data.polygons: q.use_smooth=True
            x+=ww
        z+=hh; row+=1
    bpy.ops.mesh.primitive_plane_add(size=6,location=(0,1.09,1)); p=bpy.context.object; p.rotation_euler=(math.pi/2,0,0); p.data.materials.append(mat('mortar',(.012,.011,.011),.95))
    bpy.ops.mesh.primitive_plane_add(size=12); p=bpy.context.object; p.data.materials.append(mat('ground',(.035,.032,.032),.62,bump=(9,.7),voro=(5,.5),var=.35))
else:
    bpy.ops.mesh.primitive_plane_add(size=30); p=bpy.context.object; p.data.materials.append(mat('ground',(.3,.3,.3),.9))
env=[o for o in bpy.data.objects if o.data and o.type=='MESH' and any(m and m.name.split('.')[0] in('stone','mortar','ground') for m in o.data.materials)]
if flag=='wall':
    for o in bpy.data.objects:
        if o.type in('MESH','CURVE') and o not in env: o.hide_render=True
if flag=='mask':
    for o in env: o.hide_render=True
    sc.render.film_transparent=True
if flag=='glow':
    for nm,power in (('jerkin',1),('skirt',1),('spaul0L',1),('spaul0R',1),('blade',1.6)):
        o=bpy.data.objects[nm]; m=o.data.materials[0].copy(); m.name='g_'+nm; o.data.materials[0]=m; N,Lk=m.node_tree.nodes,m.node_tree.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]
        fr=N.new('ShaderNodeLayerWeight'); fr.inputs[0].default_value=.35; v=N.new('ShaderNodeTexVoronoi'); v.feature='DISTANCE_TO_EDGE'; v.inputs['Scale'].default_value=11 if nm!='blade' else 26; tc=N.new('ShaderNodeTexCoord'); wn=N.new('ShaderNodeTexNoise'); wn.inputs['Scale'].default_value=6; Lk.new(tc.outputs['Object'],wn.inputs[0]); ad=N.new('ShaderNodeVectorMath'); ad.operation='MULTIPLY_ADD'; ad.inputs[1].default_value=(.12,.12,.12); Lk.new(wn.outputs[1],ad.inputs[0]); Lk.new(tc.outputs['Object'],ad.inputs[2]); Lk.new(ad.outputs[0],v.inputs['Vector'])
        r=N.new('ShaderNodeMapRange'); r.inputs[1].default_value=0; r.inputs[2].default_value=.035; r.inputs[3].default_value=1; r.inputs[4].default_value=0; Lk.new(v.outputs[0],r.inputs[0]); pw=N.new('ShaderNodeMath'); pw.operation='MULTIPLY'; Lk.new(fr.outputs[1],pw.inputs[0]); pw.inputs[1].default_value=.55; su=N.new('ShaderNodeMath'); su.operation='ADD'; Lk.new(r.outputs[0],su.inputs[0]); Lk.new(pw.outputs[0],su.inputs[1]); mu=N.new('ShaderNodeMath'); mu.operation='MULTIPLY'; mu.inputs[1].default_value=5*power; Lk.new(su.outputs[0],mu.inputs[0]); Lk.new(mu.outputs[0],b.inputs['Emission Strength']); b.inputs['Emission Color'].default_value=(.08,.42,1,1)
    for loc in ((0,.55,1.35),(-.55,.35,.9),(.55,.35,.9)):
        l=bpy.data.lights.new('b','POINT'); l.energy=38; l.color=(.12,.45,1); l.shadow_soft_size=.15; o=bpy.data.objects.new('b',l); sc.collection.objects.link(o); o.location=loc
wd=bpy.data.worlds.new('w'); sc.world=wd; wd.use_nodes=True; wd.node_tree.nodes['Background'].inputs[0].default_value=(.004,.0035,.006,1) if style!='ink' else (.03,.03,.03,1)
r=sc.render; r.engine='CYCLES'; r.resolution_x=w; r.resolution_y=h; r.filepath=out; sc.cycles.samples=s; sc.cycles.use_denoising=True; sc.cycles.denoiser='OPENIMAGEDENOISE'; sc.cycles.max_bounces=5; sc.view_settings.view_transform='AgX'; sc.view_settings.look='AgX - Medium High Contrast'; sc.view_settings.exposure=.9
bpy.ops.render.render(write_still=True)
