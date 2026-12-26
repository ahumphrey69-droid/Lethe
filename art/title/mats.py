import bpy
def mat(name, color, rough=.6, metal=0, bump=(60,.15), voro=None, wear=None, var=.25, sheen=0, weave=None, spec=.5):
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; N=nt.nodes; L=nt.links; N.clear()
    out=N.new('ShaderNodeOutputMaterial'); b=N.new('ShaderNodeBsdfPrincipled'); L.new(b.outputs[0],out.inputs[0])
    tc=N.new('ShaderNodeTexCoord').outputs['Object']
    def noise(scale,detail=8,rough=.6):
        n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=scale; n.inputs['Detail'].default_value=detail; n.inputs['Roughness'].default_value=rough; L.new(tc,n.inputs['Vector']); return n.outputs[0]
    def ramp(src,a,b_,ca=(0,0,0,1),cb=(1,1,1,1)):
        r=N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=a; r.color_ramp.elements[1].position=b_; r.color_ramp.elements[0].color=ca; r.color_ramp.elements[1].color=cb; L.new(src,r.inputs[0]); return r.outputs[0]
    def mix(f,a,c,mode='MIX'):
        x=N.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type=mode
        for s,v in ((x.inputs[0],f),(x.inputs[6],a),(x.inputs[7],c)):
            if hasattr(v,'node'): L.new(v,s)
            else: s.default_value=v
        return x.outputs[2]
    c=(*color,1); dark=tuple(v*(1-var*2.2) if var<.45 else v*.1 for v in color)+(1,); lite=tuple(min(1,v*(1+var*1.6)) for v in color)+(1,)
    col=mix(ramp(noise(5),.32,.7),dark,lite); col=mix(ramp(noise(38),.45,.75),col,dark); 
    if wear:
        g=N.new('ShaderNodeNewGeometry').outputs['Pointiness']; e=ramp(g,.515,.56); n=N.new('ShaderNodeMath'); n.operation='MULTIPLY'; L.new(e,n.inputs[0]); L.new(ramp(noise(25),.3,.6),n.inputs[1]); col=mix(n.outputs[0],col,(*wear,1))
        cav=ramp(g,.42,.5,(.25,.2,.18,1),(1,1,1,1)); col=mix(1.0,col,cav,'MULTIPLY')
    L.new(col,b.inputs['Base Color'])
    r=N.new('ShaderNodeMapRange'); L.new(noise(18),r.inputs[0]); r.inputs[1].default_value=.3; r.inputs[2].default_value=.7; r.inputs[3].default_value=max(.05,rough-.16); r.inputs[4].default_value=min(1,rough+.16); L.new(r.outputs[0],b.inputs['Roughness'])
    b.inputs['Metallic'].default_value=metal; b.inputs['Specular IOR Level'].default_value=spec
    if sheen: b.inputs['Sheen Weight'].default_value=sheen; b.inputs['Sheen Roughness'].default_value=.5
    prev=None
    def bump_(h,strength,dist):
        nonlocal prev
        x=N.new('ShaderNodeBump'); x.inputs['Strength'].default_value=strength; x.inputs['Distance'].default_value=dist; L.new(h,x.inputs['Height'])
        if prev: L.new(prev,x.inputs['Normal'])
        prev=x.outputs[0]
    if bump: bump_(noise(bump[0]),bump[1],.004)
    if voro:
        v=N.new('ShaderNodeTexVoronoi'); v.feature='DISTANCE_TO_EDGE'; v.inputs['Scale'].default_value=voro[0]; L.new(tc,v.inputs['Vector']); bump_(ramp(v.outputs[0],0,.12),voro[1],.0015)
    if weave:
        for ax in ('X','Z'):
            w=N.new('ShaderNodeTexWave'); w.bands_direction=ax; w.inputs['Scale'].default_value=weave; w.inputs['Distortion'].default_value=1.2; L.new(tc,w.inputs['Vector']); bump_(w.outputs[1],.18,.0007)
    if prev: L.new(prev,b.inputs['Normal'])
    return m
def skin():
    m=mat('skin',(.42,.24,.17),.5,var=.12,bump=(220,.25)); b=[n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]
    b.inputs['Subsurface Weight'].default_value=.25; b.inputs['Subsurface Radius'].default_value=(.012,.005,.003); b.inputs['Subsurface Scale'].default_value=1; return m
