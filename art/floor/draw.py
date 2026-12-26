import cairocffi as C, math, numpy as np
from PIL import Image, ImageFilter
W,H=128,232
def cell(items,halo=0):
    s=C.ImageSurface(C.FORMAT_RGB24,W,H); c=C.Context(s); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND)
    g=lambda v:c.set_source_rgb(v,v,v)
    def shroom(x,y,h,w,lean=0,tall=.62,spots=0,stem=1.,gill=True,v=1.):
        # x,y foot; h height to the rim; w half width of the cap
        tx,ty=x+lean,y-h; a=lean*.012; sw=max(3.2,w*.2)*stem
        c.move_to(x-sw*1.35,y); c.curve_to(x-sw*.7,y-h*.4,tx-sw*.9,ty+h*.35,tx-sw*.8,ty); c.line_to(tx+sw*.8,ty); c.curve_to(tx+sw*.9,ty+h*.35,x+sw*.9,y-h*.4,x+sw*1.35,y); c.close_path(); g(.62*v); c.fill()
        c.save(); c.translate(tx,ty); c.rotate(a)
        e=w*.24
        c.save(); c.scale(1,.24); c.arc(0,0,w+4,0,2*math.pi); c.restore(); g(0); c.fill()
        if gill:
            c.save(); c.scale(1,.24); c.arc(0,0,w*.93,0,2*math.pi); c.restore(); g(.42*v); c.fill()
        t=w*tall*1.55
        c.move_to(-w,0); c.curve_to(-w*1.02,-t*.75,-w*.5,-t,0,-t); c.curve_to(w*.5,-t,w*1.02,-t*.75,w,0)
        c.curve_to(w*.6,e*.75 if gill else e,-w*.6,e*.75 if gill else e,-w,0); c.close_path(); g(v); c.fill()
        if spots:
            for sx,sy,r in ((-.42,-.42,.15),(.18,-.66,.17),(.5,-.28,.12)): c.arc(sx*w,sy*t,r*w,0,2*math.pi); g(.3); c.fill()
        c.restore()
    def line(p,wd,v=1.): c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.set_line_width(wd); g(v); c.stroke()
    def bud(x,y,r,v=.9): c.arc(x,y,r,math.pi,0); c.close_path(); g(v); c.fill()
    for f in items: f(shroom,line,bud,c,g)
    im=Image.frombuffer('RGBA',(W,H),bytes(s.get_data()),'raw','BGRA',s.get_stride(),1).convert('L')
    if halo:
        b=np.asarray(im.filter(ImageFilter.GaussianBlur(11)),float)*halo; a=np.asarray(im,float); yy,xx=np.mgrid[0:H,0:W]
        edge=np.clip(np.minimum.reduce([xx,W-1-xx,yy,H-1-yy])/10,0,1); im=Image.fromarray(np.clip(np.maximum(a,b*edge),0,255).astype('uint8'))
    return im
S=lambda *a,**k:(lambda s,l,b,c,g:s(*a,**k)); B=lambda *a:(lambda s,l,b,c,g:b(*a))
def broken(s,l,b,c,g):
    s(34,162,17,17,-4,spots=0); 
    for x,y,dx,dy in((70,172,-6,-26),(98,150,8,-18)): l([(x,y),(x+dx,y+dy)],8,.6)
    for x,y,r,a in((78,186,22,.5),(100,118,17,-.7)):   # caps on their sides
        c.save(); c.translate(x,y); c.rotate(a+math.pi); c.move_to(-r,0); c.curve_to(-r,-r*1.05,r,-r*1.05,r,0); c.close_path(); g(1); c.fill(); c.save(); c.scale(1,.28); c.arc(0,0,r*.92,0,7); c.restore(); g(.4); c.fill(); c.restore()
    for x,y in((20,186),(52,128),(112,178)): c.arc(x,y,4,0,7); g(.8); c.fill()
def withered(k):
    def f(s,l,b,c,g):
        # stems bent right over; the caps still domes, but lumpy, with bites out of the edge
        P=[((20,190),(14,112),(46,96),(64,126),25,1.1,0),((78,192),(68,150),(90,140),(102,164),17,1.5,1)] if k==0 else [((108,190),(116,108),(82,92),(62,122),26,-1.0,1),((50,192),(58,152),(36,146),(26,168),16,-1.6,0)]
        for a,p,q,t,r,rot,h in P:
            c.move_to(*a); c.curve_to(*p,*q,*t); c.set_line_width(4.5+r*.12); g(.55); c.stroke()
            c.save(); c.translate(*t); c.rotate(rot); c.scale(r*1.18,r*.98)
            c.save(); c.translate(0,.12); c.scale(1,.3); c.arc(0,0,.9,0,7); c.restore(); g(.4); c.fill()
            c.move_to(-1,.05); c.curve_to(-1.05,-.6,-.62,-.98,-.05,-1); c.curve_to(.6,-1,1.02,-.6,1,.05); c.curve_to(.7,.2,.45,-.02,.2,.14); c.curve_to(0,.24,-.25,0,-.5,.16); c.curve_to(-.7,.24,-.9,.16,-1,.05); c.close_path(); g(1); c.fill()
            m=1 if h else -1
            for x,y,z in ((-.66*m,-.72,.17),(-.12*m,-1.0,.14)): c.arc(x,y,z,0,7); g(1); c.fill()        # lumps
            for x,y,z in ((.6*m,-.95,.25),(.84*m,-.74,.2),(-.3*m,.2,.2)): c.arc(x,y,z,0,7); g(0); c.fill()   # bites
            for x,y,z in ((-.3*m,-.5,.15),(.3*m,-.32,.11),(-.68*m,-.3,.08)): c.arc(x,y,z,0,7); g(.32); c.fill()      # rot
            c.restore()
        for x,y,z in ((62,186,4),(40,176,3)) if k==0 else ((74,186,4),(86,170,3)): c.arc(x,y,z,0,7); g(.75); c.fill()
    return f
A={}
A['glow0']=cell([S(84,128,20,14,4),S(33,146,30,19,-5),S(100,178,24,14,5),S(62,184,36,23,2,spots=1),B(22,184,8),B(116,146,6)],.95)
A['glow1']=cell([S(38,126,20,14,-4),S(92,150,34,20,5,spots=1),S(42,186,28,17,-6),S(74,190,15,11,3),B(14,152,6),B(112,186,8)],.95)
A['glow2']=cell([S(62,130,26,17,3),S(26,168,20,13,-4),S(100,186,30,19,5),S(56,188,22,15,-3,spots=1),B(98,132,8),B(80,160,6)],.95)
A['old0']=cell([withered(0)]); A['old1']=cell([withered(1)])
A['tall0']=cell([S(92,196,86,22,6,.6),S(30,190,62,19,-4,.7),S(56,212,130,37,0,.56,spots=1,stem=.8),S(104,214,34,15,6),B(20,212,9)],.6)
A['tall1']=cell([S(38,198,104,25,-6,.6,spots=1),S(104,196,50,17,3,.7),S(82,212,132,35,4,.56,stem=.8,spots=1),S(26,214,28,13,-3),B(58,213,8)],.6)
A['tramp']=cell([broken],.8)
if __name__=='__main__':
    for k,v in A.items(): v.save(k+'.png')
    o=Image.new('L',(W*8+70,H),60)
    for i,k in enumerate(A): o.paste(A[k],(i*(W+10),0))
    o.save('sheet.png')
