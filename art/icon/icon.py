# The home screen icon: the @ standing over the river, its reflection coming apart.
import numpy as np, cv2, os
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt as edt
S=1024; HZ=700; R=np.random.default_rng(3); W='/home/claude/brogue/web/title/'
blur=lambda a,s: cv2.GaussianBlur(a.astype(np.float32),(0,0),s)
def noise(sx,sy,seed): r=np.random.default_rng(seed); return cv2.resize(r.random((max(2,S//sy),max(2,S//sx))).astype(np.float32),(S,S),interpolation=cv2.INTER_CUBIC)
def glyph(kind,h=560,foot=HZ+6):
    f=ImageFont.truetype({'mono':'/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf','cinzel':'/home/claude/title/cinzel.ttf'}[kind],700)
    i=Image.new('L',(1400,1400)); ImageDraw.Draw(i).text((250,200),'@',font=f,fill=255,stroke_width=16 if kind=='cinzel' else 0); i=i.crop(i.getbbox()); w=round(i.width*h/i.height); w=min(w,700); i=i.resize((w,h),Image.LANCZOS)
    o=Image.new('L',(S,S)); o.paste(i,((S-w)//2,foot-h)); return np.asarray(o,np.float32)/255
def bevel(m,r=16):
    d=np.minimum(edt(m>.5)/r,1); z=blur(np.sqrt(1-(1-d)**2)*r,2); gx=cv2.Sobel(z,cv2.CV_32F,1,0)/8; gy=cv2.Sobel(z,cv2.CV_32F,0,1)/8; n=np.dstack([-gx,-gy,np.full_like(z,.8)]); return n/np.linalg.norm(n,axis=2,keepdims=True)
def cave(gain,zoom=1.15,cx=1010,cy=640,tint=(1,1,1)):       # the cave of the title, from the light outwards
    c=np.asarray(Image.open(W+'cave.webp').convert('RGB'),np.float32)/255; s=int(1000/zoom); y0=1060-int(s*HZ/S)-0; p=c[max(0,y0-20):1050,cx-s//2:cx+s//2]
    p=cv2.resize(p,(S,HZ),interpolation=cv2.INTER_CUBIC); o=np.zeros((S,S,3),np.float32); o[:HZ]=np.clip(p,0,1)**.9*gain; return o*np.array(tint,np.float32)
def reflect(img,fall=.62,brk=1.,squash=.74):                 # the upper half, turned over, waved, with pieces gone and pieces drifting off
    yy,xx=np.mgrid[0:S,0:S].astype(np.float32); d=np.clip((yy-HZ)/(S-HZ),0,1); src=HZ-(yy-HZ)/squash
    row=np.interp(yy[:,0],np.arange(S),blur(R.random((S,1))-.5,3)[:,0]*60); amp=4+26*d
    dx=(np.sin(yy*.115+1.3)*.6+np.sin(yy*.047)*.8+row[:,None]*.5)*amp
    return cv2.remap(img,(xx+dx).astype(np.float32),src.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_CONSTANT),d
def make(kind,style):
    m=glyph(kind); yy,xx=np.mgrid[0:S,0:S].astype(np.float32); n=bevel(m)
    D=edt(m>.5)
    if style=='gold':                                          # lit from inside, like a coal: pale at the heart, red at the rim
        bg=cave(.50,1.2,tint=(.80,.95,1.25))**1.25; c=np.clip(D/34,0,1); g=np.clip((yy-140)/(HZ-140),0,1); f=.97+.12*(noise(120,90,8)-.5)
        k=[(0,(.62,.16,.03)),(.16,(.98,.42,.08)),(.5,(1.,.70,.24)),(1,(1.,.93,.66))]; col=np.dstack([np.interp(c**.8,[q[0] for q in k],[q[1][z] for q in k]) for z in range(3)])*(f*(1.08-.22*g))[...,None]
        halo=blur(m,95)[...,None]*np.array([1.,.40,.09])*.62+blur(m,34)[...,None]*np.array([1.,.48,.12])*.42+blur(m,9)[...,None]*np.array([1.,.55,.18])*.25; up=bg+halo
    else:                                                      # the cracked stone of the title, with the light behind it
        r=np.sqrt((xx-512)**2+((yy-560)*1.0)**2); bg=cave(1.0,1.15)**1.15; up=np.clip(bg*.8+np.exp(-(r/300)**2)[...,None]*np.array([.66,.80,.95])+np.exp(-(r/560)**2)[...,None]*np.array([.07,.13,.24]),0,1)
        st=.16+.10*(noise(200,160,21)-.5)+.09*(noise(30,24,22)-.5)+.06*(noise(6,6,23)-.5); cr=np.zeros((S,S),np.float32); q=np.random.default_rng(12)
        for x,y,an in ((300,330,.5),(700,250,2.3),(470,430,1.2),(640,560,-2.0),(350,560,-.6),(560,190,1.6)):
            for b in range(3):
                X,Y,A=float(x),float(y),an+(b-1)*.9*(b>0)
                for t in range(26): A+=q.normal(0,.38); X2,Y2=X+13*np.cos(A),Y+13*np.sin(A); cv2.line(cr,(int(X),int(Y)),(int(X2),int(Y2)),1.,max(1,int(6-t*.2)),cv2.LINE_AA); X,Y=X2,Y2
        cb=blur(cr,1.2); sh=np.clip((bevel(m,20)*np.array([-.45,-.6,.66])).sum(2),0,1); low=np.clip((yy-560)/140,0,1)
        col=(st*(.55+1.15*sh)*(1-.88*cb)*(1-.5*low))[...,None]*np.array([.92,1.,1.16])+(np.roll(cb,(2,2),(0,1))*(1-cb)*.10)[...,None]+(np.clip(1-D/6,0,1)*.55)[...,None]*np.array([.62,.80,1.])
    a=m[...,None]; body=up*(1-a)+col*a
    top=np.asarray(Image.open(W+'top.webp').convert('RGBA').crop((330,60,1720,431)).resize((S,300)),np.float32)/255; al=top[...,3:]; k=.0 if style=='x' else 1.; body[:300]=body[:300]*(1-al*k)+top[...,:3]*.8*al*k
    rf,d=reflect(np.dstack([body,m]).astype(np.float32)); gm=rf[...,3]; 
    # what the river has taken already
    gone=noise(46,15,5)*.62+noise(17,7,8)*.38; keep=np.clip((gone-(d*.98-.12))/.10,0,1)
    scene,_=reflect(up.astype(np.float32)); glyphpart=rf[...,:3]; mix=(gm*keep)[...,None]
    water=scene*.55*(1-mix)+glyphpart*mix*(1.0 if style!='dark' else 1); water*=np.array([.80,.95,1.05]); water*=(1-.55*d)[...,None]
    rip=(np.sin(yy*.16+noise(120,24,4)*9)*.5+.5)**6*(1-d*.6); water+=rip[...,None]*(np.array([.95,.6,.28]) if style=='gold' else np.array([.6,.75,.9]))*.13*np.exp(-((xx-512)/330)**2)[...,None]
    out=body.copy(); out[HZ:]=water[HZ:]
    line=np.exp(-((yy-HZ)/3.2)**2)*np.exp(-((xx-512)/(300))**2); out+=line[...,None]*(np.array([1.,.72,.36]) if style=='gold' else np.array([.8,.92,1.]))*.7
    v=1-.42*np.clip(np.sqrt((xx-512)**2+(yy-520)**2)/724-.45,0,1)[...,None]; out=np.clip(out*v+np.array([.012,.012,.024]),0,None); out=1-np.exp(-out*1.5) if False else np.clip(out,0,1)
    return Image.fromarray((out*255).astype('uint8'))
if __name__=='__main__':
    V=[('mono','gold'),('cinzel','gold'),('mono','stone')]; I=[make(*v) for v in V]
    for v,i in zip(V,I): i.save('-'.join(v)+'.png')
    def rnd(i,s): q=i.resize((s,s),Image.LANCZOS); k=Image.new('L',(s*4,s*4)); ImageDraw.Draw(k).rounded_rectangle((0,0,s*4-1,s*4-1),int(s*4*.225),fill=255); q.putalpha(k.resize((s,s),Image.LANCZOS)); return q
    o=Image.new('RGB',(3*400+20,560),(70,84,78)); d=ImageDraw.Draw(o); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf',36)
    for k,i in enumerate(I): 
        a=rnd(i,360); o.paste(a,(20+k*400,20),a); b=rnd(i,130); o.paste(b,(80+k*400,410),b); d.text((250+k*400,450),str(k+1),font=f,fill=(240,235,220))
    o.save('icons.png')
