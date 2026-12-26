import bpy,sys,math,random,bmesh,os
from mathutils import Vector,Matrix,noise,Euler
sys.path.insert(0,'/home/claude/doll')
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; COL=sc.collection
def link(name,data): o=bpy.data.objects.new(name,data); COL.objects.link(o); return o
def look(o,t): o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def area(loc,to,e,col,sx,sy=None):
    l=bpy.data.lights.new('l','AREA'); l.energy=e; l.color=col; l.shape='RECTANGLE'; l.size=sx; l.size_y=sy or sx; o=link('l',l); o.location=loc; look(o,to); o.visible_camera=False; return o
def point(loc,e,col,r=.05): l=bpy.data.lights.new('p','POINT'); l.energy=e; l.color=col; l.shadow_soft_size=r; o=link('p',l); o.location=loc; o.visible_camera=False; o.visible_glossy=False; return o
def world(c): w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(*c,1)
def camera(width,zc,z=.2,dist=26):       # a level view: `width` units across at y=0, the picture's middle at height zc
    c=bpy.data.cameras.new('c'); o=link('c',c); o.location=(0,-dist,z); o.rotation_euler=(math.pi/2,0,0); c.sensor_fit='HORIZONTAL'; c.sensor_width=36; c.lens=36*dist/width; c.shift_y=(zc-z)/width; c.clip_end=400; sc.camera=o
def render(out,w,h,s,transparent=False,exr=False,bounces=4):
    r=sc.render; r.engine='CYCLES'; r.resolution_x=w; r.resolution_y=h; r.resolution_percentage=100; r.filepath=out; r.film_transparent=transparent
    c=sc.cycles; c.samples=s; c.use_denoising=True; c.denoiser='OPENIMAGEDENOISE'; c.max_bounces=bounces; c.use_adaptive_sampling=True; c.adaptive_threshold=.02
    sc.view_settings.view_transform='Raw' if exr else 'AgX'
    r.image_settings.file_format='OPEN_EXR' if exr else 'PNG'; r.image_settings.color_mode='RGBA'; r.image_settings.color_depth='16'
    bpy.ops.render.render(write_still=True)
def smooth(o):
    for p in o.data.polygons: p.use_smooth=True
def setmat(o,m): o.data.materials.clear(); o.data.materials.append(m); return o
def disp(o,kind,scale,strength,depth=4,mid=.5,**k):
    t=bpy.data.textures.new('t',kind); t.noise_scale=scale
    if kind=='CLOUDS': t.noise_depth=depth
    for a,b in k.items(): setattr(t,a,b)
    d=o.modifiers.new('d','DISPLACE'); d.texture=t; d.strength=strength; d.mid_level=mid; d.texture_coords='GLOBAL'; return d
def rock(name,dark,light,rough=.75,scale=1.,wet=0.,moss=0.,waterz=None,bump=.6,normal=False):
    m=bpy.data.materials.new(name); m.use_nodes=True; N,L=m.node_tree.nodes,m.node_tree.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]
    g=N.new('ShaderNodeNewGeometry')
    def nz(s,d=8,r=.6): n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=s*scale; n.inputs['Detail'].default_value=d; n.inputs['Roughness'].default_value=r; L.new(g.outputs['Position'],n.inputs['Vector']); return n.outputs[0]
    def ramp(x,a,b_,c0,c1): r=N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=a; r.color_ramp.elements[1].position=b_; r.color_ramp.elements[0].color=(*c0,1); r.color_ramp.elements[1].color=(*c1,1); L.new(x,r.inputs[0]); return r.outputs[0]
    def mix(f,a,b_): x=N.new('ShaderNodeMix'); x.data_type='RGBA'; (L.new(f,x.inputs[0]) if hasattr(f,'node') else setattr(x.inputs[0],'default_value',f)); L.new(a,x.inputs[6]); (L.new(b_,x.inputs[7]) if hasattr(b_,'node') else setattr(x.inputs[7],'default_value',(*b_,1))); return x.outputs[2]
    def math_(op,a,b_): x=N.new('ShaderNodeMath'); x.operation=op; x.use_clamp=True; (L.new(a,x.inputs[0]) if hasattr(a,'node') else setattr(x.inputs[0],'default_value',a)); (L.new(b_,x.inputs[1]) if hasattr(b_,'node') else setattr(x.inputs[1],'default_value',b_)); return x.outputs[0]
    c=ramp(nz(1.2),.30,.72,dark,light); c=mix(ramp(nz(7,10,.7),.42,.62,(0,0,0),(.6,.6,.6)),c,tuple(v*.45 for v in dark))
    pt=ramp(g.outputs['Pointiness'],.47,.56,(0,0,0),(1,1,1)); c=mix(pt,mix(1.,c,tuple(v*.6 for v in dark)) if False else c,tuple(min(1,v*1.7) for v in light))
    rg=ramp(nz(4),.3,.7,(rough-.15,)*3,(rough+.12,)*3)
    if waterz is not None:       # weed and wet stone near the river
        sp=N.new('ShaderNodeSeparateXYZ'); L.new(g.outputs['Position'],sp.inputs[0]); mr=N.new('ShaderNodeMapRange'); mr.inputs[1].default_value=waterz+.95; mr.inputs[2].default_value=waterz+.05; L.new(sp.outputs[2],mr.inputs[0]); a=math_('ADD',mr.outputs[0],-.0); n2=nz(3.2,8,.65); f=ramp(math_('MULTIPLY',a,math_('ADD',n2,.35)),.28,.50,(0,0,0),(1,1,1)); c=mix(f,c,(.010,.016,.013)); f2=ramp(math_('MULTIPLY',a,nz(9,6,.7)),.30,.42,(0,0,0),(1,1,1)); c=mix(f2,c,(.028,.050,.022)); rg=mix(f,rg,(.22,.22,.22))
    if moss: 
        sp2=N.new('ShaderNodeSeparateXYZ'); L.new(g.outputs['Normal'],sp2.inputs[0]); f=ramp(math_('MULTIPLY',sp2.outputs[2],math_('ADD',nz(5,8,.7),.15)),.38,.55,(0,0,0),(moss,)*3); c=mix(f,c,(.030,.045,.022))
    L.new(c,b.inputs['Base Color']); L.new(rg,b.inputs['Roughness']); b.inputs['Specular IOR Level'].default_value=.5
    bu=N.new('ShaderNodeBump'); bu.inputs['Strength'].default_value=bump; bu.inputs['Distance'].default_value=.05/scale; L.new(nz(14,12,.72),bu.inputs['Height']); L.new(bu.outputs[0],b.inputs['Normal'])
    if normal:                   # what way the surface faces, as a color, for the lantern
        e=N.new('ShaderNodeEmission'); vm=N.new('ShaderNodeVectorMath'); vm.operation='MULTIPLY_ADD'; vm.inputs[1].default_value=(.5,.5,.5); vm.inputs[2].default_value=(.5,.5,.5); L.new(bu.outputs[0],vm.inputs[0]); L.new(vm.outputs[0],e.inputs[0]); L.new(e.outputs[0],[n for n in N if n.type=='OUTPUT_MATERIAL'][0].inputs[0])
    return m
