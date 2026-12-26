exec(open('/home/claude/title/base.py').read())
a=sys.argv[1:]; mode=a[0]; W=int(a[1]); S=int(a[2]); random.seed(11)
font=bpy.data.fonts.load('/home/claude/title/cinzel.ttf'); H=4.25; TW=13.3; SUB=.30
objs=[]; x=0
LEAN=[(-1.2,.03,0),(.9,-.02,.6),(-.4,.0,-.4),(.7,-.04,.3),(2.6,-.16,-1.0)]        # degrees, how far it has sunk, turn
for i,ch in enumerate('LETHE'):
    cu=bpy.data.curves.new(ch,'FONT'); cu.body=ch; cu.font=font; cu.size=6.0; cu.offset=.05; cu.extrude=.30; cu.bevel_depth=.06; cu.bevel_resolution=2; cu.resolution_u=16; o=link(ch,cu); bpy.context.view_layer.update()
    me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); o=link('L%d'%i,me); xs=[v.co.x for v in me.vertices]; ys=[v.co.y for v in me.vertices]; o['w']=max(xs)-min(xs)
    me.transform(Matrix.Translation((-min(xs),-min(ys),0))); hh=max(ys)-min(ys); me.transform(Matrix.Scale(H/hh,4,(0,1,0))@Matrix.Scale(1.0,4)); me.transform(Matrix.Rotation(math.pi/2,4,'X')); o.location.x=x; x+=o['w']+.62; objs.append(o)
k=TW/(x-.62)
for i,o in enumerate(objs):
    o.data.transform(Matrix.Scale(k,4,(1,0,0))); w=o['w']*k; o.data.transform(Matrix.Translation((-w/2,0,0))); o.location=(o.location.x*k-TW/2+w/2,0,-SUB+LEAN[i][1]); o.rotation_euler=(0,math.radians(LEAN[i][0]),math.radians(LEAN[i][2]))
    bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); o.select_set(False)
    r=o.modifiers.new('r','REMESH'); r.mode='VOXEL'; r.voxel_size=.022; r.use_smooth_shade=True
    disp(o,'CLOUDS',.9,.05,3); disp(o,'CLOUDS',.16,.030,5)
    # broken edges: bites taken out of the outline
    me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); o.modifiers.clear(); o.data=me
    import numpy as np
    n=len(me.vertices); co=np.empty(n*3); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); no=np.empty(n*3); me.vertices.foreach_get('normal',no); no=no.reshape(-1,3)
    front=np.where((co[:,1]<-.24)&(co[:,2]>.35)&((abs(no[:,0])>.35)|(abs(no[:,2])>.35)))[0]; out=co.copy()
    for q in range((16,18,15,18,26)[i]):
        p=co[random.choice(list(front))]+np.array([0,random.uniform(-.02,.12),0]); r=random.choice((.05,.06,.08,.10,.14))*random.uniform(.8,1.3); st=np.array([random.uniform(.6,1.5),1.,random.uniform(.6,1.5)]); d=np.linalg.norm((co-p)/st,axis=1)/r; kk=np.where(d<1.15)[0]
        w=np.clip(1-d[kk]**3,0,1); nn=(no[kk]*w[:,None]).mean(0); nn/=np.linalg.norm(nn)+1e-6
        jag=np.array([noise.noise(Vector(co[j])*8) for j in kk]); out[kk]-=nn*(w*r*.55*(1+.7*jag))[:,None]
    me.vertices.foreach_set('co',out.ravel()); me.update(); smooth(o)
ST=rock('stone',(.055,.055,.062),(.165,.165,.18),.70,1.,waterz=0,moss=.55,bump=.75,normal=mode=='n')
for o in objs: setmat(o,ST)
# cracks: thin dark lines cut by a second bump are cheap and read well at this size
N,L=ST.node_tree.nodes,ST.node_tree.links; bu=[n for n in N if n.type=='BUMP'][0]; g=[n for n in N if n.type=='NEW_GEOMETRY'][0]; wn=N.new('ShaderNodeTexNoise'); wn.inputs['Scale'].default_value=2.2; wn.inputs['Detail'].default_value=6; L.new(g.outputs['Position'],wn.inputs['Vector']); ad=N.new('ShaderNodeVectorMath'); ad.operation='MULTIPLY_ADD'; ad.inputs[1].default_value=(.9,.9,.9); L.new(wn.outputs[1],ad.inputs[0]); L.new(g.outputs['Position'],ad.inputs[2]); vo=N.new('ShaderNodeTexVoronoi'); vo.feature='DISTANCE_TO_EDGE'; vo.inputs['Scale'].default_value=.42; L.new(ad.outputs[0],vo.inputs['Vector']); rr=N.new('ShaderNodeMapRange'); rr.inputs[1].default_value=.0; rr.inputs[2].default_value=.013; L.new(vo.outputs[0],rr.inputs[0]); b2=N.new('ShaderNodeBump'); b2.inputs['Strength'].default_value=1; b2.inputs['Distance'].default_value=.10; L.new(rr.outputs[0],b2.inputs['Height']); L.new(b2.outputs[0],bu.inputs['Normal'])
if mode!='n':
    P=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]; s=P.inputs['Base Color'].links[0].from_socket; x=N.new('ShaderNodeMix'); x.data_type='RGBA'; L.new(rr.outputs[0],x.inputs[0]); x.inputs[6].default_value=(.006,.006,.008,1); L.new(s,x.inputs[7]); L.new(x.outputs[2],P.inputs['Base Color'])
if mode!='n':
    area((0,16,5),(0,0,2),5200,(.62,.76,1),20,9)         # the light at the end of the cave, behind them
    area((-9,3.5,6),(0,0,2),900,(.55,.70,1),3); area((9,3.5,6),(0,0,2),900,(.55,.70,1),3)
    area((-7,-12,10),(0,0,2),1500,(.50,.60,.95),6)        # a little from above and in front, or they would be holes
    area((3,-14,-1),(0,0,1.0),160,(.45,.62,1),12,2)       # off the water
world((.006,.008,.014) if mode!='n' else (0,0,0))
Hh=4.7; camera(14.0,Hh/2-.05,.9,46); sc.cycles.pixel_filter_type='BLACKMAN_HARRIS'
render(a[3],W,int(W*Hh/14.0),S if mode!='n' else 24,True,mode=='n')
