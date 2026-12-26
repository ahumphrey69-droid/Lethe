# The icon with a place around it: banks, fog, and the ferryman.
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt as edt
from icon import S, W, blur, noise, glyph, cave
yy,xx=np.mgrid[0:S,0:S].astype(np.float32); C=lambda *v: np.array(v,np.float32)
def fbm(sx,sy,seed,o=5,ridge=False):
    a=np.zeros((S,S),np.float32); g=1.; t=0
    for k in range(o):
        n=noise(max(2,int(sx/2**k)),max(2,int(sy/2**k)),seed+k); n=1-np.abs(2*n-1) if ridge else n; a+=g*n; t+=g; g*=.55
    return a/t
def bank(side,seed,shore0,shore1,hz,rise,spikes,far):
    """Rock from the picture's edge in to the shore line, and up above the water by `rise` at the edge."""
    x=xx if side<0 else S-1-xx; j=fbm(150,60,seed)-.5; d=np.clip((yy-hz)/(S-hz),0,1)
    shore=shore0+(shore1-shore0)*d**.8+j*150*(.35+d)
    prof=np.interp(xx[0],np.arange(S),blur(np.random.default_rng(seed).random((1,S))-.5,7)[0]*9); u=np.clip(1-(x[0])/shore0,0,1)
    top=hz+4-rise*u**.75*(1+.35*prof)
    for sx,h,w in spikes: top=np.minimum(top,np.where(np.abs(x[0]-sx)<w*2.2,hz-h*np.exp(-(np.abs(x[0]-sx)/w)**1.15)+rise*.0,S))
    top=np.where(x[0]<shore0+40,top,S)
    m=np.where(yy<hz,(yy>top[None])&(x<shore0+30),x<shore); m=blur(m.astype(np.float32),1.1)
    return np.clip((m-.5)*2.2+.5,0,1)
def rock(seed,light,sx=110,sy=80):
    h=fbm(sx,sy,seed,6,True)*70; gx=cv2.Sobel(h,cv2.CV_32F,1,0,ksize=3)/8; gy=cv2.Sobel(h,cv2.CV_32F,0,1,ksize=3)/8
    n=np.dstack([-gx,-gy-.25,np.full_like(h,.75)]); n/=np.linalg.norm(n,axis=2,keepdims=True)
    lx,ly=light[0]-xx,light[1]-yy; r=np.sqrt(lx**2+ly**2)+1; l=np.dstack([lx/r,ly/r,np.full_like(r,.30)]); l/=np.linalg.norm(l,axis=2,keepdims=True)
    warm=np.clip((n*l).sum(2),0,1)**1.3/(1+(r/330)**2); cool=np.clip(n[...,1]*-.8+n[...,2]*.25,0,1)
    return (warm[...,None]*C(1.,.45,.13)*1.45+cool[...,None]*C(.11,.15,.25)*.62+C(.012,.014,.024))
def make(boat=False,kind='mono',h=430):
    HZ=640; L=(512,400); m=glyph(kind,h,HZ-22); D=edt(m>.5)
    bg=cave(.62,1.25,tint=(.80,.95,1.25))**1.2; o=np.zeros((S,S,3),np.float32); o[:HZ]=cv2.resize(bg[:700],(S,HZ))
    wall=rock(50,L,190,260); o[:HZ]+=(blur(wall,3)*.17)[:HZ]
    mist=np.exp(-np.abs(yy-HZ)/120)*(.62+1.0*fbm(420,60,31,4)); glow=np.exp(-((xx-512)**2/330**2+(yy-HZ)**2/260**2))
    fogc=lambda a:(C(.30,.40,.56)*(1-a[...,None])+C(.98,.55,.26)*a[...,None])
    f=np.clip(mist*.85,0,.9)[...,None]; o=o*(1-f)+fogc(glow*.62)*f
    halo=blur(m,95)[...,None]*C(1.,.42,.10)*.70+blur(m,34)[...,None]*C(1.,.48,.12)*.45+blur(m,9)[...,None]*C(1.,.55,.18)*.25; o+=halo
    # far banks, half lost in the fog
    for sd,se,sp in((-1,61,((250,150,16),(180,105,20))),(1,62,((235,120,18),(150,175,20)))):
        b=bank(sd,se,335,300,HZ,170,sp,1)*(yy<HZ+30); col=rock(se,L,80,60)*.62; hz=np.clip(.42+.5*np.exp(-np.abs(yy-HZ)/70),0,.92)[...,None]; col=col*(1-hz)+fogc(glow*.5)*.72*hz; o=o*(1-b[...,None])+col*b[...,None]
    c=np.clip(D/27,0,1); k=[(0,(.62,.16,.03)),(.16,(.98,.42,.08)),(.5,(1.,.70,.24)),(1,(1.,.93,.66))]; gc=np.dstack([np.interp(c**.8,[q[0] for q in k],[q[1][z] for q in k]) for z in range(3)])
    a=m[...,None]; above=o*(1-a)+gc*a
    # the water: what is above it, waved and falling apart
    d=np.clip((yy-HZ)/(S-HZ),0,1); amp=4+30*d; R=np.random.default_rng(3); row=blur(R.random((S,1))-.5,3)*60
    dx=(np.sin(yy*.115+1.3)*.6+np.sin(yy*.047)*.8+row*.5)*amp; src=(HZ-(yy-HZ)/.80).astype(np.float32); mp=(xx+dx).astype(np.float32)
    rm=lambda i:cv2.remap(i.astype(np.float32),mp,src,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    keep=np.clip((noise(46,15,5)*.62+noise(17,7,8)*.38-(d*.92-.16))/.10,0,1); gm=(rm(m)*keep)[...,None]
    w=rm(o)*.50*(1-gm)+rm(gc)*gm; w=w*C(.80,.95,1.05)*(1-.5*d)[...,None]
    rip=(np.sin(yy*.16+noise(120,24,4)*9)*.5+.5)**6; w+=rip[...,None]*C(.95,.55,.24)*.17*np.exp(-((xx-512)/(150+200*d))**2)[...,None]
    o=above; o=np.where((yy>=HZ)[...,None],w,o)
    # fog on the water, over the foot of the @
    f=np.clip(np.exp(-np.abs(yy-HZ-4)/52)*(.30+1.15*fbm(330,40,71,4))+np.exp(-np.abs(yy-HZ-130)/70)*np.clip(fbm(420,46,81,4)-.36,0,1)*1.9,0,.86)[...,None]; o=o*(1-f)+fogc(glow*.75)*f
    # near banks, dark, their wet edges catching the light
    for sd,se,sp in((-1,91,((60,300,26),(150,190,22),(235,95,18))),(1,97,((40,210,24),(120,330,26),(215,130,18)))):
        b=bank(sd,se,*((262,15) if sd<0 else (270,150)),HZ+50,185,sp,0); col=rock(se,L,120,90); inner=np.clip(1-edt(b>.5)/7,0,1)*(1/(1+(np.sqrt((xx-512)**2+(yy-430)**2)/420)**2))
        sh=blur(b,16)[...,None]*.6*(yy>HZ)[...,None]; o=o*(1-sh); col=col+inner[...,None]*C(1.,.52,.2)*.75; o=o*(1-b[...,None])+col*b[...,None]
    f=np.clip(np.exp(-np.abs(yy-HZ-70)/60)*np.clip(fbm(380,60,111,4)-.30,0,1)*2.3+np.exp(-np.abs(yy-HZ-260)/80)*np.clip(fbm(460,70,141,4)-.36,0,1)*2.0,0,.72)*np.clip((np.abs(xx-512)-60)/200,0,1); o=o*(1-f[...,None])+fogc(glow*.55)*.8*f[...,None]
    if boat:
        b=Image.open(W+'boat.webp').crop((0,0,512,512)); bb=b.getchannel('A').getbbox(); b=b.crop(bb); wd=390; b=b.resize((wd,int(b.height*wd/b.width)),Image.LANCZOS); q=np.asarray(b,np.float32)/255
        full=np.zeros((S,S,4),np.float32); by=905; x0=166; full[by-b.height:by,x0:x0+wd]=q; A0=full[...,3]
        hull=np.where((A0[:,x0+60:x0+int(wd*.6)]>.5).any(1))[0].max(); wl=hull-21; cx=x0+wd*.5                 # the water stands a hand up the hull
        line=wl+3*np.sin(xx*.05+1)+1.6*np.sin(xx*.13)-7*np.clip(np.abs(xx-cx)/(wd*.5),0,1.2)**2; wet=np.clip((yy-line)/2.5+.5,0,1)
        al=(A0*(1-wet))[...,None]; e=np.clip(blur(A0,1.5)-np.roll(A0,(5,0),(0,1)),0,1)
        # its likeness hangs from the very same line, waved like the rest of the river
        dp=np.clip((yy-line)/190,0,1); wob=(np.sin(yy*.21)*.6+np.sin(yy*.09+2)+row*.5)*(2+15*dp)
        ra=cv2.remap(A0,(xx+wob).astype(np.float32),(line-(yy-line)/.8).astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_CONSTANT); ra=blur(ra,1.6)*(yy>line-1)*(.94-.55*dp)
        sh=np.exp(-((xx-cx)/(wd*.50))**4-(np.clip(yy-line,0,None)/20)**2)*(yy>line-1)*.8; ra=np.maximum(ra,sh)[...,None]; o=o*(1-ra)+C(.012,.016,.028)*ra
        # rings going out from the hull and from the pole, bright where they face the light
        def rings(X,Y,rx,ry,k,n,g,th=1):
            r=np.sqrt(((xx-X)/rx)**2+((yy-Y)/ry)**2)+.05*(fbm(70,20,211,3)-.5); w=0
            for t in range(n): w=w+np.exp(-((r-1-k*t)/((.016+.010*t)*th))**2)*(1-.27*t)
            br=np.clip((fbm(60,14,221,3)-.36)*4.5,0,1); return w*br*g*(yy>line-3)
        rg=rings(cx,wl-3,wd*.50,17,.15,4,.85)+rings(x0+wd*.955,wl+17,22,7,.8,3,.6,7)
        o=o+rg[...,None]*C(1.,.66,.36)*(1-A0*(1-wet))[...,None]
        o=o*(1-al)+(full[...,:3]*.35+C(.015,.015,.025)+e[...,None]*C(1.,.55,.2)*.85)*al
        lap=np.exp(-((yy-line)/2.0)**2)*A0*np.clip((fbm(46,20,231,3)-.30)*3.5,.15,1); o=o+lap[...,None]*C(1.,.62,.32)*.75
        lx,ly=x0+wd*.108,by-b.height+b.height*.60; rr=(xx-lx)**2+(yy-ly)**2; o+=np.exp(-rr/9**2)[...,None]*C(1.,.9,.6)*1.1+np.exp(-rr/46**2)[...,None]*C(1.,.5,.15)*.55
    t=np.asarray(Image.open(W+'top.webp').convert('RGBA').crop((430,40,1620,431)).resize((S,340)),np.float32)/255; A=t[...,3:]; tl=blur(rock(130,L,90,120),1.6)[:340]
    o[:340]=o[:340]*(1-A)+(t[...,:3]*.6+tl*.42)*A
    v=1-.38*np.clip(np.sqrt((xx-512)**2+(yy-520)**2)/724-.5,0,1)[...,None]
    return Image.fromarray((np.clip(o*v+C(.008,.008,.016),0,1)*255).astype('uint8'))
if __name__=='__main__':
    I=[make(True)]
    def rnd(i,s): q=i.resize((s,s),Image.LANCZOS); k=Image.new('L',(s*4,s*4)); ImageDraw.Draw(k).rounded_rectangle((0,0,s*4-1,s*4-1),int(s*4*.225),fill=255); q.putalpha(k.resize((s,s),Image.LANCZOS)); return q
    o=Image.new('RGB',(880,620),(70,84,78)); d=ImageDraw.Draw(o); f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf',40)
    for k,i in enumerate(I): i.save(f'river{k+1}.png'); a=rnd(i,580); o.paste(a,(20+k*620,20),a); b=rnd(i,180); o.paste(b,(650,220),b); d.text((370+k*620,1700),'AB'[k],font=f,fill=(240,235,220))
    o.save('lethe-icon-choices.png')
