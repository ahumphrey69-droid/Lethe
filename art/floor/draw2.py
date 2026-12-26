import math, random
import draw
from draw import cell, A
def P(c,pts,close=True):
    c.move_to(*pts[0]); [c.line_to(*p) for p in pts[1:]]; close and c.close_path()
def blade(c,g,x,y,cx,cy,tx,ty,w,v=1.):       # tapered, from the root to the tip
    dx,dy=cx-x,cy-y; L=math.hypot(dx,dy) or 1; nx,ny=-dy/L*w/2,dx/L*w/2
    c.move_to(x-nx,y-ny); c.curve_to(cx-nx,cy-ny,cx-nx,cy-ny,tx,ty); c.curve_to(cx+nx,cy+ny,cx+nx,cy+ny,x+nx,y+ny); c.close_path(); g(v); c.fill()
def stroke(c,g,pts,w,v=1.,curve=False):
    c.move_to(*pts[0])
    if curve: c.curve_to(*pts[1],*pts[2],*pts[3])
    else: [c.line_to(*p) for p in pts[1:]]
    c.set_line_width(w); g(v); c.stroke()
def dry(k):                                   # bent and snapped blades
    def f(s,l,b,c,g):
        if k==0: B=[(34,184,28,160,10,142),(60,188,58,150,40,122),(96,186,104,164,120,152)]; K=[((46,186),(44,146),(20,128)),((76,188),(82,136),(108,126)),((86,188),(92,160),(76,142))]
        else: B=[(30,186,22,164,8,158),(72,188,74,150,92,118),(92,186,100,158,118,134)]; K=[((48,188),(42,140),(66,130)),((60,188),(56,158),(32,146)),((84,188),(94,160),(112,168))]
        for q in B: blade(c,g,*q,9)
        for a,m,t in K:
            stroke(c,g,[a,m],6,.85); d=math.atan2(t[1]-m[1],t[0]-m[0]); n=(math.cos(d+1.57)*3.6,math.sin(d+1.57)*3.6)
            P(c,[(m[0]-n[0],m[1]-n[1]),t,(m[0]+n[0],m[1]+n[1])]); g(1); c.fill()
    return f
def flat(k):                                  # stalks pressed over to one side, a few still rising
    def f(s,l,b,c,g):
        m=(lambda x:x) if k==0 else (lambda x:128-x)
        for x,y,X1,Y1,X2,Y2,tx,ty,w,v in [(20,172,34,132,66,126,104,140,9,.55),(56,176,70,140,90,134,120,148,8,.6),(14,182,26,146,58,142,100,162,10,1),(48,188,62,156,86,152,122,168,10,.85),(26,192,40,172,62,170,92,186,8,1),(78,194,88,178,100,176,118,188,7,.8),(34,184,30,160,22,140,28,118,7,.9)]:
            for t in range(24):               # a stalk that gets thinner as it bends down
                q=[((1-u)**3*x+3*(1-u)**2*u*X1+3*(1-u)*u*u*X2+u**3*tx,(1-u)**3*y+3*(1-u)**2*u*Y1+3*(1-u)*u*u*Y2+u**3*ty) for u in (t/24,(t+1)/24)]
                stroke(c,g,[(m(a),b2) for a,b2 in q],w*(1-.75*(t/24)**1.5),v)
        c.save(); c.translate(m(60),202); c.scale(9,4); c.arc(0,0,1,0,7); c.restore(); g(.6); c.fill()
    return f
def hay(k):
    def f(s,l,b,c,g):
        r=random.Random(5+k*4)
        c.move_to(8,190); c.curve_to(22,166,44,150,64,149); c.curve_to(86,149,108,166,120,190); c.curve_to(90,198,38,198,8,190); g(.3); c.fill()
        for i in range(58):                   # a low heap; the straws lie along its slope and stick out of it
            x=r.uniform(16,112); top=146+44*abs((x-64)/54)**1.6; y=top+(194-top)*(i/57)**1.1; a=(x-64)*.011+r.choice((-1,1))*r.uniform(.08,.62); n=r.uniform(9,17)
            n=min(n,(min(x,128-x)-3)/max(.3,math.cos(a))); stroke(c,g,[(x-n*math.cos(a),y-n*math.sin(a)),(x+n*math.cos(a),y+n*math.sin(a))],3.8,r.choice((.5,.72,1,1)))
        for x,y,X,Y in ((36,160,20,142),(52,150,44,130),(74,150,90,132),(94,160,110,146)): stroke(c,g,[(x,y),((x+X)/2+2,(y+Y)/2),(X,Y)],3.8)
    return f
def twigs(k):                                 # a dead bush, still too thick to see through
    def f(s,l,b,c,g):
        R=random.Random((4,11)[k]); L=[(0,64,206)]
        def leaf(x,y,a,n,v):
            c.save(); c.translate(x,y); c.rotate(a); c.move_to(-n,0); c.curve_to(-n*.3,-n*.5,n*.4,-n*.42,n,0); c.curve_to(n*.3,n*.12,-n*.3,n*.16,-n,0); c.close_path(); g(v); c.fill(); c.restore()
        top=lambda x: 74+(6*math.sin(x*.16+k*2)+38*abs((x-64)/58)**2.2)
        c.move_to(46,190); c.curve_to(14,176,6,140,8,top(8)+8)
        for x in range(12,121,6): c.line_to(x,top(x)+14)
        c.curve_to(122,140,114,176,82,190); c.close_path(); g(.2); c.fill()             # the dark inside
        for q in range(150):                                                              # leaves, back to front
            x=R.uniform(10,118); y=R.uniform(top(x)+4,192-14*abs((x-64)/54)); leaf(x,y,R.uniform(-2.6,-.5),R.uniform(8,13),R.choice((.36,.46,.58,.66)))
        def br(x,y,a,n,w,d):
            X,Y=min(121,max(7,x+n*math.cos(a))),y+n*math.sin(a); M=((x+X)/2+R.uniform(-4,4),(y+Y)/2); stroke(c,g,[(x,y),M,(X,Y)],w+3,.1); stroke(c,g,[(x,y),M,(X,Y)],w,.95)
            if d:
                for e in (-.5,.46): br(X,Y,a+e*R.uniform(.7,1.2),n*R.uniform(.62,.8),max(3,w*.62),d-1)
        for x,a,n in ((56,-2.05,44),(64,-1.55,52),(72,-1.05,44)): br(x,206,a,n,6.5,3)
        for x,a in ((30,-2.0),(48,-1.8),(70,-1.45),(90,-1.2),(106,-.95)): y=top(x)+10; stroke(c,g,[(x,y),(x+13*math.cos(a),y+13*math.sin(a)),(x+25*math.cos(a+.35),y+25*math.sin(a+.35))],3.2,.95)
        for q in range(46):
            x=R.uniform(9,119); y=R.uniform(top(x),188-16*abs((x-64)/54)); leaf(x,y,R.uniform(-2.6,-.5),R.uniform(6,10),R.choice((.72,.85,1)))
    return f
def glass(k):
    def f(s,l,b,c,g):
        T=[[(20,150),(48,112),(56,146)],[(66,172),(94,132),(104,178),(84,188)],[(26,186),(52,168),(48,194)],[(78,120),(102,104),(94,126)],[(108,150),(120,144),(116,160)],[(62,196),(72,194),(68,204)],[(14,120),(24,114),(22,126)]]
        if k: T=[[(128-x,308-y) for x,y in q] for q in T]
        for q in T:
            P(c,q); g(.16); c.fill_preserve(); c.set_line_width(2.6); g(.62); c.stroke()
            if len(q)>3 or q[0][0] in(20,108): 
                P(c,[q[0],q[1],((q[0][0]+q[2][0])/2,(q[0][1]+q[2][1])/2)]); g(.4); c.fill()
    return f
def worm(s,l,b,c,g):
    for w,v in ((17,1),(8,.55)):
        for q in ([(10,150),(30,112),(56,120),(58,150)],[(58,150),(60,186),(24,166),(30,188)],[(30,188),(44,212),(84,196),(78,170)],[(78,170),(72,132),(112,118),(112,152)],[(112,152),(112,180),(98,176),(106,194)]): stroke(c,g,q,w,v,True)
    for x,y,r in ((90,206,6),(18,122,5),(84,122,5)): c.arc(x,y,r,0,7); g(.8); c.fill()
def poop(s,l,b,c,g):
    for y,w,h in ((184,40,17),(164,29,15),(147,18,12)):
        c.save(); c.translate(62,y); c.scale(w,h); c.arc(0,0,1.1,0,7); g(0); c.fill(); c.arc(0,0,1,0,7); g(.8); c.fill(); c.restore()
        c.save(); c.translate(56,y-h*.35); c.scale(w*.5,h*.3); c.arc(0,0,1,0,7); g(1); c.fill(); c.restore()
    c.move_to(50,140); c.curve_to(52,126,66,130,62,114); c.curve_to(78,124,78,138,74,144); c.close_path(); g(.9); c.fill()
    for x,y,r in ((104,128,17),(20,134,12),(112,166,9),(88,104,8)):
        c.move_to(x,y-r); 
        for i in range(1,9): a=-math.pi/2+i*math.pi/4; q=r if i%2==0 else r*.24; c.line_to(x+q*math.cos(a),y+q*math.sin(a))
        g(1); c.fill()
def junk(k):                                  # a broken pot, a rag, a strap, a bent spoon
    def f(s,l,b,c,g):
        m=(lambda x:x) if k==0 else (lambda x:128-x)
        c.move_to(m(14),138); [c.line_to(m(x),y) for x,y in ((24,146),(32,134),(42,146),(52,136),(58,142))]; c.curve_to(m(70),176,m(56),192,m(40),192); c.curve_to(m(16),192,m(2),172,m(14),138); c.close_path(); g(1); c.fill()
        c.move_to(m(17),160); c.curve_to(m(30),167,m(48),166,m(59),158); c.set_line_width(5); g(.25); c.stroke()
        c.move_to(m(72),166); c.curve_to(m(82),150,m(100),160,m(112),152); [c.line_to(m(x),y) for x,y in ((120,178),(110,176),(108,190),(98,180),(90,196),(84,184),(74,190))]; c.close_path(); g(.62); c.fill()
        stroke(c,g,[(m(86),164),(m(92),176)],3.5,.2); stroke(c,g,[(m(102),162),(m(106),174)],3.5,.2)
        stroke(c,g,[(m(70),134),(m(108),116)],6,1); c.save(); c.translate(m(66),136); c.rotate(-.45 if k==0 else .45); c.scale(12,8); c.arc(0,0,1,0,7); c.restore(); g(1); c.fill()
        P(c,[(m(52),206),(m(66),198),(m(72),208)]); g(.8); c.fill()
        c.arc(m(28),114,9,0,7); c.set_line_width(5); g(.8); c.stroke()
    return f
for n,f in (('dry0',dry(0)),('dry1',dry(1)),('flat0',flat(0)),('flat1',flat(1)),('hay0',hay(0)),('hay1',hay(1)),('twig0',twigs(0)),('twig1',twigs(1)),('glass0',glass(0)),('glass1',glass(1)),('worm',worm),('poop',poop),('junk0',junk(0)),('junk1',junk(1))): A[n]=cell([f])
from PIL import ImageChops
for k in A:                                   # sit where the game's own grass sits, a little above the bottom of the square
    if k[:4] in('tall','twig'): continue
    x0,y0,x1,y1=A[k].point(lambda v:255 if v>120 else 0).getbbox(); d=round((y0+y1)/2-(140 if k!='poop' else 136))
    if d>0: A[k]=ImageChops.offset(A[k],0,-d)
if __name__=='__main__':
    from PIL import Image
    N=[k for k in A if k not in('glow0','glow1','glow2','old0','old1','tall0','tall1','tramp')]
    o=Image.new('L',(138*7,232*2+10),60); [o.paste(A[k],(i%7*138,i//7*242)) for i,k in enumerate(N)]; o.save('sheet2.png')
