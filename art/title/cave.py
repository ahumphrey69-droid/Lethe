exec(open('/home/claude/title/base.py').read()); import numpy as np
a=sys.argv[1:]; kind,W,S,out=a[0],int(a[1]),int(a[2]),a[3]; mode=a[4] if len(a)>4 else 'c'; random.seed(5)
P=kind=='p'; HW,HH=(12.5,27) if P else (15.5,11.5)          # half as wide, and as high, as the cave is at its nearest
VW,VH=(15.6,19.6) if P else (15.6,8.2)
fr=lambda v,o=6: noise.fractal(v,1.0,2.1,o)
rid=lambda v,o=6: noise.ridged_multi_fractal(v,.9,2.1,o,1.0,2.0)
def prof(y,t):            # the wall at depth y, angle t (0 right .. pi left)
    k=1-(.62 if not P else .70)*(1-math.exp(-max(0,y-6)/(48 if not P else 40))); bend=2.2*math.sin(y*.045+.6)*min(1,y/30)
    d=Vector((math.cos(t),0,math.sin(t))); q=Vector((d.x*4.2,y*.16,d.z*4.2))
    r=1+.20*noise.noise(q*.55+Vector((3,1,7)))+.13*fr(q*1.1,5)+.075*(rid(q*1.6+Vector((9,2,4)),5)-1.0)
    r+=.10*max(0,noise.noise(Vector((y*.13,t*1.2,3))))            # buttresses
    sq=(abs(d.x)**2.6+abs(d.z)**2.6)**(-1/2.6)
    return Vector((bend+d.x*HW*k*r*sq,y,-.4+max(-.2,d.z)*HH*k*r*sq))
NY,NT=470,420; ys=[-9+139*(i/(NY-1))**1.55 for i in range(NY)]; vs=[]
for y in ys:
    for j in range(NT): vs.append(prof(y,-.10+(math.pi+.20)*j/(NT-1)))
fs=[(i*NT+j,i*NT+j+1,(i+1)*NT+j+1,(i+1)*NT+j) for i in range(NY-1) for j in range(NT-1)]
me=bpy.data.meshes.new('cave'); me.from_pydata(vs,[],fs); cave=link('cave',me); smooth(cave)
R=rock('cave',(.040,.040,.046),(.13,.13,.145),.72,.45,waterz=0,moss=.35,bump=1.0); setmat(cave,R)
def spike(p,L,r,up=1,name='s'):           # hangs from p, or stands on it
    n=26; bm=bmesh.new(); rings=[]; s=random.random()*99; bend=Vector((random.uniform(-.06,.06),random.uniform(-.06,.06),0))*L
    for i in range(n+1):
        u=i/n; q=r*((1-u)**1.35*(1+.9*math.exp(-u*9)))+.012*r*(1-u); c=p+Vector((0,0,-up*L*u))+bend*u*u
        rings.append([bm.verts.new(c+Vector((math.cos(2*math.pi*j/22),math.sin(2*math.pi*j/22),0))*q*(1+.26*noise.noise(Vector((math.cos(2*math.pi*j/22)*1.3+s,math.sin(2*math.pi*j/22)*1.3,u*L*.9)))+.10*noise.noise(Vector((j*.9,s,u*L*4))))) for j in range(22)])
    for x,y in zip(rings,rings[1:]):
        for j in range(22): bm.faces.new((x[j],x[(j+1)%22],y[(j+1)%22],y[j]))
    m=bpy.data.meshes.new(name); bm.to_mesh(m); bm.free(); o=link(name,m); smooth(o); bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT'); o.select_set(False)
    return setmat(o,R)
for i in range(150 if not P else 130):
    y=6+100*random.random()**1.3; t=random.uniform(.35,math.pi-.35); p=prof(y,t); L=random.choice((.6,.9,1.3,2.0,3.2))*random.uniform(.7,1.4)*(1.5 if P else 1)*(1-.3*min(1,y/100)); L=min(L,max(.4,p.z-(5.2 if y<45 and abs(p.x)<7 else 3.0)))
    spike(p+Vector((0,0,.5+L*.35)),L*1.35+.5,L*random.uniform(.10,.17)+.10)
for i in range(46):
    y=10+75*random.random(); s=random.choice((-1,1)); w=prof(y,.03 if s>0 else math.pi-.03); x=w.x-s*random.uniform(.0,2.2)*(1 if y>25 else .5); L=random.choice((.5,.9,1.6,2.4))*random.uniform(.7,1.3)
    spike(Vector((x,y,-.3)),L,L*random.uniform(.2,.34)+.12,-1)
if mode=='z':               # how far off everything is, for the mist
    m=bpy.data.materials.new('z'); m.use_nodes=True; N,L=m.node_tree.nodes,m.node_tree.links; N.clear(); g=N.new('ShaderNodeCameraData'); e=N.new('ShaderNodeEmission'); L.new(g.outputs['View Z Depth'],e.inputs[0]); o=N.new('ShaderNodeOutputMaterial'); L.new(e.outputs[0],o.inputs[0])
    for o in bpy.data.objects:
        if o.type=='MESH': setmat(o,m)
else:
    end=prof(120,math.pi/2); area((end.x,128,3.2),(end.x*.6,0,2.5),90000,(.66,.79,1),13,9)
    area((end.x*.5+3,60,9),(0,30,0),5200,(.50,.62,.95),7)                 # a hole in the roof, somewhere along
    area((-5,30,10 if not P else 15),(-9,22,0),2200,(.55,.66,1),2.5)
    area((0,-10,3),(0,30,5),3300 if not P else 5200,(.30,.40,.75),9)                              # so near rock is not just black
    for x,y,e in ((-8.5 if not P else -5.5,24,60),(7.5 if not P else 5.2,38,70),(-5,62,60)): point((x,y,.5),e*1.4,(.20,.85,.72),.25)      # something that glows, down by the water
world((.004,.005,.010) if mode!='z' else (0,0,0))
bpy.ops.mesh.primitive_plane_add(size=400,location=(0,190,-.02)); w=bpy.context.object
if mode=='z': w.hide_render=True
else:
    m=bpy.data.materials.new('water'); m.use_nodes=True; b=[n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED'][0]; b.inputs['Base Color'].default_value=(.01,.015,.02,1); b.inputs['Roughness'].default_value=.12; setmat(w,m)
camera(VW,VH/2,.22); render(out,W,int(W*VH/VW),S,mode=='z',mode=='z',5)
