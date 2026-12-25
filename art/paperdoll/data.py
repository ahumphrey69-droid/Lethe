# two quick passes: which way each point faces, and which points are armor
import sys
k,which=sys.argv[1:3]
src=open('/home/claude/doll/render2.py').read().split("wd=bpy.data.worlds.new")[0]
sys.argv=['x',f'/home/claude/doll/f/{which}{k}.png','720','1040','16','gothic','mask',f'arm{k}']; exec(src)
D=bpy.data.objects
def em(node):
    m=bpy.data.materials.new('e'); m.use_nodes=True; N,L=m.node_tree.nodes,m.node_tree.links; N.clear(); e=N.new('ShaderNodeEmission'); o=N.new('ShaderNodeOutputMaterial'); L.new(e.outputs[0],o.inputs[0]); node(N,L,e); return m
for l in list(D):
    if l.type=='LIGHT': D.remove(l)
def nrm(N,L,e):
    g=N.new('ShaderNodeNewGeometry'); t=N.new('ShaderNodeVectorTransform'); t.vector_type='NORMAL'; t.convert_from='WORLD'; t.convert_to='CAMERA'; L.new(g.outputs['Normal'],t.inputs[0]); a=N.new('ShaderNodeVectorMath'); a.operation='MULTIPLY_ADD'; a.inputs[1].default_value=(.5,.5,-.5); a.inputs[2].default_value=(.5,.5,.5); L.new(t.outputs[0],a.inputs[0]); L.new(a.outputs[0],e.inputs[0])
flat=lambda c:(lambda N,L,e: setattr(e.inputs[0],'default_value',(*c,1)))
isarm=lambda o: k!='-1' and (o.name.split('.')[0] in('jerkin','plate','hipplate','scales') or o.name.startswith(('spaul','wrap','cop','rimw')) or (o.name.split('.')[0] in('tunic','sleeves','wskirt') and any(m and m.name.startswith('mail') for m in o.data.materials)) or (k in('5','11') and o.name.startswith('boot')) or (k in('0','6') and o.name.split('.')[0] in('rim','lace')))
mn=em(nrm); ma,mb=em(flat((1,0,0))),em(flat((0,0,0)))
for o in D:
    if o.type in('MESH','CURVE') and not o.hide_render:
        a=isarm(o); o.data.materials.clear(); o.data.materials.append(mn if which=='n' else ma if a else mb)
r=sc.render; r.engine='CYCLES'; r.resolution_x=w; r.resolution_y=h; r.filepath=out; sc.cycles.samples=s; sc.cycles.use_denoising=False; sc.cycles.max_bounces=0; sc.view_settings.view_transform='Raw'; sc.render.film_transparent=True
bpy.ops.render.render(write_still=True)
