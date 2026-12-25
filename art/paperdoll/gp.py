# passes for the aura: which pixels belong to weapon / armor, and the light each throws on the scene
import re,sys
which=sys.argv[1]
src=open('/home/claude/doll/render.py').read().split("wd=bpy.data.worlds.new")[0]
sys.argv=['x',f'/home/claude/doll/p_{which}.exr','720','1040','48','gothic']
exec(src)
D=bpy.data.objects
bl=D['blade']; from mathutils import Vector as V
wc=[o for o in D if o.type=='MESH' and o.name in('blade','guard')]
g=sum((D['guard'].matrix_world@V(c) for c in D['guard'].bound_box),V())/8
for o in D:
    if o.name.startswith(('Cone','Sphere')):
        c=sum((o.matrix_world@V(q) for q in o.bound_box),V())/8
        if (c-g).length<.32 and o.name not in('blade','guard') and (o.name.startswith('Cone') or o.name=='Sphere'): wc.append(o); print('W',o.name,[round(x,2) for x in c-g])
arm=[o for o in D if o.name.startswith(('jerkin','spaul','plate','hipplate','bracer','rim','lace'))]
def em(name,node):
    m=bpy.data.materials.new(name); m.use_nodes=True; N,L=m.node_tree.nodes,m.node_tree.links; N.clear(); e=N.new('ShaderNodeEmission'); o=N.new('ShaderNodeOutputMaterial'); L.new(e.outputs[0],o.inputs[0]); node(N,L,e); return m
for l in list(D):
    if l.type=='LIGHT': D.remove(l)
r=sc.render; r.engine='CYCLES'; r.resolution_x=w; r.resolution_y=h; r.filepath=out; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'
wd=bpy.data.worlds.new('w'); sc.world=wd; wd.use_nodes=True; wd.node_tree.nodes['Background'].inputs[1].default_value=0
sc.cycles.use_denoising=True; sc.cycles.max_bounces=3; sc.view_settings.view_transform='Raw'
if which=='id':
    sc.cycles.samples=12; sc.cycles.use_denoising=False
    def f(col):
        def n(N,L,e):
            lw=N.new('ShaderNodeLayerWeight'); lw.inputs[0].default_value=.45; c=N.new('ShaderNodeCombineColor'); c.inputs[0].default_value,c.inputs[1].default_value=col
            if any(col): L.new(lw.outputs[1],c.inputs[2])
            L.new(c.outputs[0],e.inputs[0])
        return n
    ma,mw,mk=em('ma',f((1,0))),em('mw',f((0,1))),em('mk',f((0,0)))
    for o in D:
        if o.type in('MESH','CURVE') and not o.hide_render:
            o.data.materials.clear(); o.data.materials.append(mw if o in wc else ma if o in arm else mk)
else:
    sc.cycles.samples=s
    # throws light, but is itself seen only by the light it receives
    for o in (wc if which=='w' else arm):
        if o.type!='MESH' or not o.data.materials: continue
        m=o.data.materials[0].copy(); o.data.materials[0]=m; N,L=m.node_tree.nodes,m.node_tree.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]
        lp=N.new('ShaderNodeLightPath'); mu=N.new('ShaderNodeMath'); mu.operation='MULTIPLY_ADD'; mu.inputs[1].default_value=-1; mu.inputs[2].default_value=1; L.new(lp.outputs[0],mu.inputs[0]); sca=N.new('ShaderNodeMath'); sca.operation='MULTIPLY'; sca.inputs[1].default_value=6 if which=='w' else 2; L.new(mu.outputs[0],sca.inputs[0]); L.new(sca.outputs[0],b.inputs['Emission Strength']); b.inputs['Emission Color'].default_value=(1,1,1,1)
bpy.ops.render.render(write_still=True)
