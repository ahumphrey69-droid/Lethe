# The nearest rock, in the dark: a fringe above and a shore below. Rendered as one strip each.
s=open('/home/claude/title/cave.py').read(); s=s[:s.index("for i in range(150 if")].replace("me=bpy.data.meshes.new('cave')","ys=[]; fs=[]; vs=[]; me=bpy.data.meshes.new('cave')")
exec(s); which=a[4]; random.seed(21 if which=='top' else 8)
def lump(p,sx,sy,sz,q):
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=6,radius=1)
    for v in bm.verts:
        n=v.co.normalized(); r=1+.34*noise.noise(n*1.5+Vector((q,0,0)))+.24*fr(n*2.6+Vector((0,q,0)),6)+.13*(rid(n*2.8+Vector((q,q,0)),6)-1); v.co=Vector((n.x*sx,n.y*sy,n.z*sz))*r
    m=bpy.data.meshes.new('l'); bm.to_mesh(m); bm.free(); o=link('l',m); o.location=p; smooth(o); return setmat(o,R)
if which=='top':
    for i in range(15): x=-9.5+19*i/14; e=(abs(x)/9.5)**2; lump((x,-3+random.uniform(-1,1),3.6-.9*e+random.uniform(-.1,.3)),1.3,1.0,.75+.7*e,i*3.1)
    for i in range(64): x=random.uniform(-9.3,9.3); e=(abs(x)/9.3)**1.6; L=(random.random()**2.4*1.25+.22)*(.55+1.15*e); spike(Vector((x,-3.2+random.uniform(-1,1),3.45-.9*e)),L+.5,.11*L+.09)
    zc,VH=1.9,4.0
else:
    for sd in(-1,1):
        for i in range(13): u=random.random(); lump((sd*(9.6-3.4*u),-4-3*u,-.12-.05*u),random.uniform(.5,1.2),.9,(1-u)**1.4*1.15+.16,i*2.3+sd)
        for i in range(9): u=random.random(); spike(Vector((sd*(9.4-3.0*u),-4,-.2)),(1-u)*1.5*random.uniform(.5,1.1)+.3,.24*(1-u)+.10,-1)
    zc,VH=1.05,2.5
area((0,20,3),(0,0,1.5),5200,(.62,.76,1),14,7); area((0,-14,9 if which=='top' else 7),(0,0,1),300,(.34,.44,.85),6)
world((.004,.005,.010)); camera(19.0,zc,.9,46); render(out,W,int(W*VH/19),S,True)
