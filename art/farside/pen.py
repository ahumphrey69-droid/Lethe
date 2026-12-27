import cairocffi as C, math, numpy as np
from PIL import Image, ImageFilter, ImageDraw, ImageFont
W,H=128,232; OY=38          # what the game shows of a tile: 128 wide, 156 high, from 38 down
class Pen:
    def __init__(s):
        s.s=C.ImageSurface(C.FORMAT_RGB24,W,H); s.c=C.Context(s.s); s.c.translate(0,OY); s.c.set_line_cap(1); s.c.set_line_join(1)
    def g(s,v): s.c.set_source_rgb(v,v,v)
    def path(s,p,closed=True,k=.5):
        n=len(p); c=s.c; c.move_to(*p[0]); rng=range(n if closed else n-1)
        for i in rng:
            a,b=p[i],p[(i+1)%n]; z=p[(i-1)%n] if closed or i else a; d=p[(i+2)%n] if closed or i+2<n else b
            c.curve_to(a[0]+(b[0]-z[0])*k/3,a[1]+(b[1]-z[1])*k/3,b[0]-(d[0]-a[0])*k/3,b[1]-(d[1]-a[1])*k/3,*b)
        if closed: c.close_path()
    def blob(s,p,v=1.,k=1.): s.path(p,True,k); s.g(v); s.c.fill()
    def poly(s,p,v=1.): s.blob(p,v,0)
    def line(s,p,w,v=1.,k=1.): s.path(p,False,k); s.c.set_line_width(w); s.g(v); s.c.stroke()
    def cut(s,p,w=4,k=1.): s.line(p,w,0,k)
    def dot(s,x,y,r,v=1.,sy=1.):
        s.c.save(); s.c.translate(x,y); s.c.scale(1,sy); s.c.arc(0,0,r,0,7); s.c.restore(); s.g(v); s.c.fill()
    def limb(s,p,ws,v=1.,edge=0):     # a smooth stroke whose width goes through ws
        q=[]; n=len(p)
        for i in range(n-1):
            z,a,b,d=p[max(i-1,0)],p[i],p[i+1],p[min(i+2,n-1)]
            for t in np.linspace(0,1,40,endpoint=i==n-2):
                q.append(tuple(.5*(2*a[j]+(b[j]-z[j])*t+(2*z[j]-5*a[j]+4*b[j]-d[j])*t*t+(3*a[j]-z[j]-3*b[j]+d[j])*t**3) for j in (0,1)))
        w=np.interp(np.linspace(0,1,len(q)),np.linspace(0,1,len(ws)),ws)
        for e,val in ((edge,0),(0,v)) if edge else ((0,v),):
            for (x,y),r in zip(q,w): s.c.arc(x,y,max(.4,r/2)+e,0,7); s.g(val); s.c.fill()
    def claw(s,x,y,a,l=12,w=4.5,spread=.45,n=3,v=1.):
        for i in range(n):
            t=a+(i-(n-1)/2)*spread; s.limb([(x,y),(x+math.cos(t)*l*.6,y+math.sin(t)*l*.6),(x+math.cos(t+.25)*l,y+math.sin(t+.25)*l)],[w,w*.8,.8],v)
    def im(s,halo=0,rad=9):
        im=Image.frombuffer('RGBA',(W,H),bytes(s.s.get_data()),'raw','BGRA',s.s.get_stride(),1).convert('L')
        if halo:
            b=np.asarray(im.filter(ImageFilter.GaussianBlur(rad)),float)*halo; im=Image.fromarray(np.clip(np.maximum(np.asarray(im,float),b),0,255).astype('uint8'))
        return im
