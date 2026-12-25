exec(open('/home/claude/doll/kit.py').read())
K=int(sys.argv[1])          # -1 none, 0 leather, 1 scale, 2 chain, 3 banded, 4 splint, 5 plate
LEA,DARK,IRON,CLOAK,WOOL,SKIN=[M_[n] for n in('leather2','dark2','iron2','cloak2','wool2','skin')]
ST=mat('platesteel',(.215,.225,.25),.36,1,bump=(60,.10),var=.16,wear=(.75,.75,.78)); DST=mat('darksteel',(.15,.155,.17),.42,1,bump=(45,.2),var=.25,wear=(.6,.6,.62))
BRZ=mat('bronze',(.27,.145,.058),.40,1,bump=(50,.2),var=.3,wear=(.85,.6,.32)); BRASS=M_['brass']; LIN=mat('linen2',(.105,.088,.068),.9,weave=130,sheen=.2,bump=(14,.4),var=.2); BLK=mat('blackcloth',(.017,.016,.018),.9,weave=110,sheen=.25,bump=(16,.4))
def mail():
    m=mat('mail',(.24,.245,.26),.40,1,bump=None,var=.18); nt=m.node_tree; N,L=nt.nodes,nt.links; b=[n for n in N if n.type=='BSDF_PRINCIPLED'][0]
    tc=N.new('ShaderNodeTexCoord'); mp=N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(84,50,98); L.new(tc.outputs['Object'],mp.inputs[0]); v=N.new('ShaderNodeTexVoronoi'); v.inputs['Scale'].default_value=1; v.inputs['Randomness'].default_value=.22; L.new(mp.outputs[0],v.inputs['Vector'])
    r=N.new('ShaderNodeValToRGB'); e=r.color_ramp.elements; e[0].position=.10; e[0].color=(.35,.35,.35,1); e[1].position=.34; e[1].color=(1,1,1,1); x=e.new(.62); x.color=(.16,.16,.16,1); L.new(v.outputs['Distance'],r.inputs[0])
    bp=N.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=1; bp.inputs['Distance'].default_value=.0026; L.new(r.outputs[0],bp.inputs['Height']); L.new(bp.outputs[0],b.inputs['Normal'])
    c=b.inputs['Base Color'].links[0].from_socket; mx=N.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=1; L.new(c,mx.inputs[6]); L.new(r.outputs[0],mx.inputs[7]); L.new(mx.outputs[2],b.inputs['Base Color']); return m
ARMS={s:(J('upperarm01.'+s),J('lowerarm01.'+s),J('wrist.'+s)) for s in 'LR'}; LEGS={s:(J('upperleg01.'+s),J('lowerleg01.'+s),J('foot.'+s)) for s in 'LR'}
gone('blade','guard','Cone*'); [D.remove(o) for o in [D['Sphere']]]
strapon=['strap']; studs=[o.name for o in D if o.name.startswith('Sphere.')]
if K!=0: gone('jerkin','spaul*','plate','hipplate','lace','rim','tabard','cuffL','cuffR'); gone('Sphere*','strap')
FORE=lambda s:-1 if s=='L' else 1
def skirt_only(z,m):
    bm=bmesh.new(); bm.from_mesh(ws.data); bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,z),plane_no=(0,0,-1),clear_outer=True); bm.to_mesh(ws.data); bm.free(); re_mat(['wskirt'],m)
def tunic(m,of=.016,name='tunic',thick=.004,wr=[(.10,.016),(.035,.006)]):
    return dress(piece(name,'helper-tights',TORSO+('pelvis','upperleg01'),.45,of,lambda c:c.z>WAIST-.16,3),m,thick,2,wr)
def rivrow(o,idx,j,r=.0055,m=IRON,out_=.003):
    c,_=o['g']; C=sum((at(o,i,j) for i in range(c)),Vector())/c
    for i in idx: p=at(o,i,j); n=(p-C); n.z=0; n=n.normalized() if n.length>1e-4 else -Y; stud(p+n*(out_+.004),n,r,m)
over=('jerkin','tunic','wrap','spaul0L','spaul0R','spaul1L','spaul1R','scales')
if K==-1:
    tunic(LIN,.013); re_mat(['sleeves'],LIN); re_mat(['handL','handR'],SKIN); gone('bracerL','bracerR'); skirt_only(.70,LIN); dress(piece('forearm','body',('lowerarm','wrist'),.4,.001),SKIN,0,2)
if K==0:
    for o in D:
        if o.name.startswith('Sphere.'): o.name='stud'
if K==1:                   # bronze scales, leather straps below
    tunic(DARK,.014); C_=[]
    vs=[];fs=[]
    def scale(p,n,down,w,h):
        s=down.cross(n).normalized(); b=len(vs); up=-down
        prof=((-.5,.35),(0,.42),(.5,.35),(-.52,-.15),(0,-.10),(.52,-.15),(-.34,-.46),(0,-.62),(.34,-.46))
        for x,y in prof: vs.append(p+s*x*w+up*y*h+n*(.0025+(.007 if y<0 else 0)*(-y+.2)+.0035*(1-abs(x)*2)))
        for a,b2 in ((0,1),(1,2),(3,4),(4,5)): fs.append((b+a,b+a+3,b+b2+3,b+b2))
    def cover(b,P,Q,t0,t1,a0,a1,lift,w,h,dflt):
        ax,F,S=frame(P,Q); Ln=(Q-P).length; n=int((t1-t0)*Ln/(h*.55))
        for j in range(n+1):
            t=t0+(t1-t0)*j/n; C=P+(Q-P)*t; r0=radius(b,C,F,dflt); cnt=max(6,int((a1-a0)*r0*1.25/w))
            for i in range(cnt):
                a=a0+(a1-a0)*(i+.5*(j%2))/cnt; d=F*math.cos(a)+S*math.sin(a); r=radius(b,C,d,dflt); r2=radius(b,C,F*math.cos(a+.08)+S*math.sin(a+.08),r); e=F*math.cos(a+.08)+S*math.sin(a+.08); tan=(e*r2-d*r); 
                if tan.length>.05 or tan.length<1e-5: tan=-F*math.sin(a)+S*math.cos(a)
                nn=tan.cross(ax).normalized(); nn=nn if nn.dot(d)>0 else -nn; scale(C+d*(r+lift),nn,ax,w*random.uniform(.94,1.05),h)
    cover(TB,Thi+(Thi-Tlo)*.12,Tlo,.0,1.0,A(-178),A(178),.022,.036,.046,.15)
    for s in 'LR': a,b,c=ARMS[s]; cover(limb['a'+s],a+(a-b)*.10,b,-.02,.62,A(-178),A(178),.026,.032,.042,.06)
    me=bpy.data.meshes.new('scales'); me.from_pydata(vs,[],fs); o=obj('scales',me); dress(o,BRZ,.0022,1)
    for k in range(26):
        a=-math.pi+2*math.pi*k/26; l=.012 if k%2 else .017; zz=.80+.012*math.sin(k*2.3); plate(a,a+.27,WAIST-.03,zz,l,'wrapstrap',LEA,8,4)
        d=Vector((math.sin(a+.135),-math.cos(a+.135),0)); stud(Vector((cx,cy,zz-.004))+d*(out(a+.135,zz)+l+.018),d,.012,BRZ,.4)
    for s in 'LR': a,b,c=ARMS[s]; q=wrap(limb['a'+s],b,c,.18,1.0,A(-178),A(178),.012,BRZ,'wrapbr',28,7,.004); edge(q,0,BRASS); edge(q,-1,BRASS)
    gone('bracerL','bracerR')
if K==2:                   # a mail shirt to the knee under a dark sash
    ML=mail(); tunic(ML,.019,wr=[(.12,.02),(.05,.008)]); re_mat(['sleeves','wskirt'],ML); skirt_only(.60,ML)
    for v in D['sleeves'].data.vertices: pass
    o=D['sleeves'].modifiers.new('fat','DISPLACE'); o.strength=.010; o.mid_level=0
    plate(A(-15),A(15),WAIST-.03,.56,.016,'tabard',CLOAK,14)
    for s in 'LR': a,b,c=ARMS[s]; q=wrap(limb['a'+s],a+(a-b)*.16,b,0,.36,A(-150),A(150),lambda v,u:.042-.006*v,DARK,'wrapsp',26,6,.006); edge(q,-1,IRON,.0028)
if K==3:                   # overlapping bands of iron over mail
    ML=mail(); tunic(ML,.016); re_mat(['sleeves'],ML); m=D['sleeves'].modifiers.new('fat','DISPLACE'); m.strength=.008; m.mid_level=0
    n=8; top=Thi+(Thi-Tlo)*.10
    for i in range(n):
        t0,t1=i/n,(i+1.35)/n; o=wrap(TB,top,Tlo,t0,min(1.04,t1),A(-179),A(179),lambda v,u:.022+.011*v,DST,'wrap',56,4,.0045,2,3,default=.15); edge(o,-1,IRON,.0026); rivrow(o,[8,18,28,37,47],1,.0062,BRASS)
    for i in range(5):
        z=WAIST-.03-.052*i
        for a0,a1 in ((-172,-4),(4,172)): plate(A(a0),A(a1),z,z-.072,.018+.004*i,'wrapf',DST,5,26)
    for s in 'LR':
        a,b,c=ARMS[s]; a2=a+(a-b)*.20
        for i in range(4): o=wrap(limb['a'+s],a2,b,.0+i*.155,.20+i*.155,A(-165),A(165),lambda v,u,i=i:.050-.005*i+.008*v,DST,'wrapsp',30,4,.0045); edge(o,-1,IRON,.0026); rivrow(o,[9,20],1,.005,BRASS)
        for i in range(4): wrap(limb['a'+s],b,c,.20+i*.2,.44+i*.2,A(-178),A(178),lambda v,u:.014+.005*v,DST,'wrapbr',26,3,.004)
    gone('bracerL','bracerR'); skirt_only(.70,WOOL)
if K==4:                   # upright strips riveted to black cloth
    tunic(BLK,.020); re_mat(['sleeves'],BLK); top=Thi+(Thi-Tlo)*.08
    for i in range(18):
        a=A(-180+20*i); o=wrap(TB,top,Tlo,0,1.0,a+A(1.6),a+A(18.4),lambda v,u:.027+.004*(1-(2*u-1)**2),ST,'wrap',5,9,.0045,2,2,default=.15); rivrow(o,[2],1,.006,DST); rivrow(o,[2],4,.006,DST); rivrow(o,[2],7,.006,DST)
    for z in (.36,.74): wrap(TB,top,Tlo,z,z+.055,A(-179),A(179),.036,DARK,'wrapb',60,3,.004,default=.15)
    for i in range(22):
        a=A(-178+16.2*i); zz=.72+.02*(i%2); plate(a,a+A(13),WAIST-.03,zz,.016+.004*(i%2),'wrapf',ST,8,4); d=Vector((math.sin(a+A(6.5)),-math.cos(a+A(6.5)),0)); stud(Vector((cx,cy,zz+.03))+d*(out(a+A(6.5),zz+.03)+.034),d,.006,DST)
    for s in 'LR':
        a,b,c=ARMS[s]; a2=a+(a-b)*.18; wrap(limb['a'+s],a2,b,0,.62,A(-165),A(165),.036,BLK,'wrapsp',28,6,.005)
        for i in range(9): q=A(-150+34*i); wrap(limb['a'+s],a2,b,.02,.60,q,q+A(28),lambda v,u:.042,ST,'wrapsp',5,6,.004)
        for i in range(9): q=A(-180+40*i); wrap(limb['a'+s],b,c,.2,1.0,q+A(3),q+A(35),.018,ST,'wrapbr',5,6,.004)
        h,k,f=LEGS[s]
        for i in range(7): q=A(-120+34*i); wrap(limb['l'+s],k,f,.12,.92,q+A(3),q+A(31),.024,ST,'wrapsh',5,7,.004,default=.07)
    skirt_only(.66,BLK)
if K==5:                   # a full harness
    tunic(DARK,.012); ML=mail(); re_mat(['sleeves'],ML); top=Thi+(Thi-Tlo)*.14
    g=lambda x,w: math.exp(-(x/w)**2)
    bp=wrap(TB,top,Tlo,0,.93,A(-112),A(112),lambda v,u:.030+.030*g(u-.5,.16)*math.sin(math.pi*min(1,v*.95+.12))+.012*math.sin(math.pi*v),ST,'wrap',44,14,.006,2,12,default=.15,shape=lambda u,v:(-.035*(1-v)*g(abs(u-.5)-.33,.12)+.035*(1-v)**3*g(u-.5,.22)+.02*v*g(u-.5,.2))); edge(bp,0,DST,.0055); edge(bp,-1,DST,.0045)
    wrap(TB,top,Tlo,0,.93,A(110),A(250),.030,ST,'wrap',30,8,.006,2,8,default=.15)
    for i in range(3): z=WAIST-.015-.045*i; plate(A(-175),A(175),z,z-.062,.020+.006*i,'wrapf',ST,5,44)
    for a0,a1 in ((-66,-10),(10,66)): plate(A(a0),A(a1),WAIST-.14,.755,.036,'wrapt',ST,9,9)
    for a0,a1 in ((-128,-74),(74,128)): plate(A(a0),A(a1),WAIST-.14,.80,.032,'wrapt',ST,8,9)
    for s in 'LR':
        a,b,c=ARMS[s]; a2=a+(a-b)*.24
        for i in range(3): o=wrap(limb['a'+s],a2,b,.0+i*.20,.30+i*.20,A(-168),A(168),lambda v,u,i=i:.062-.012*i+.006*v+.010*g(u-.5,.3)*(i==0),ST,'wrapsp',32,5,.005,2,5); edge(o,-1,DST,.0032)
        wrap(limb['a'+s],a,b,.5,.92,A(-178),A(178),.018,ST,'wrapre',26,5,.004,2,4); ball(b+Vector((0,-.012,0)),.062,ST,(1,1,1.05)); wrap(limb['a'+s],b,c,.12,.98,A(-178),A(178),lambda v,u:.018+.012*max(0,v-.7)*3,ST,'wrapbr',28,7,.0045,2,4)
        h,k,f=LEGS[s]; wrap(limb['l'+s],h,k,.18,.90,A(-125),A(125),.026,ST,'wrapth',26,8,.005,2,6,default=.09); ball(k+Vector((0,-.022,0)),.070,ST,(1,1,1.1)); o=wrap(limb['l'+s],k,f,.08,.98,A(-150),A(150),.022,ST,'wrapsh',26,9,.005,2,5,default=.07); edge(o,-1,DST)
        o=wrap(limb['l'+s],k,f,.96,1.12,A(-120),A(120),.024,ST,'wrapan',20,3,.004,2,3,default=.06)
    re_mat(['handL','handR'],DST); re_mat(['bootL','bootR'],DST); gone('bracerL','bracerR','wskirt')
wrap(TB,Thi+(Thi-Tlo)*.30,Tlo,.0,.24,A(-62),A(62),{-1:.026,0:.047,1:.040,2:.032,3:.040,4:.040,5:.028}[K],CLOAK,'under',26,12,.003,2,8,default=.12,shape=lambda u,v:-.10*v*(2*u-1)**2*-1+.012*math.sin(u*21)*v,wr=[(.05,.012)])
settle(.011 if K not in(-1,2) else .020,over+('under',)+(('sleeves',) if K in(-1,2) else ()))
for o in D:
    if o.name in('tb',) or o.name.startswith(('ab','lb')): o.hide_render=True
bpy.ops.wm.save_as_mainfile(filepath=f'/home/claude/doll/arm{K}.blend'); print('OK',K)
