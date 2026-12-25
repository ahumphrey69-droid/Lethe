import cv2,numpy as np
D='/home/claude/doll/'
rd=lambda n,f=1: cv2.imread(D+n,f)
def kuwahara(im,r):
    f=im.astype(np.float32); g=cv2.cvtColor(im,cv2.COLOR_BGR2GRAY).astype(np.float32); k=(r+1,r+1); best=None
    for ax,ay in ((0,0),(r,0),(0,r),(r,r)):
        m=cv2.blur(f,k,anchor=(ax,ay)); a=cv2.blur(g,k,anchor=(ax,ay)); v=cv2.blur(g*g,k,anchor=(ax,ay))-a*a
        if best is None: best,bv=m.copy(),v.copy()
        else: w=v<bv; best[w]=m[w]; bv[w]=v[w]
    return best
def grade(im,dark=1.0,vig=1.0,mask=None,wall=1.0):
    x=im.astype(np.float32)/255; h,w=x.shape[:2]; yy,xx=np.mgrid[0:h,0:w]; d=((xx-w*.48)/(w*.60))**2+((yy-h*.36)/(h*.72))**2; v=np.clip(1.12-.62*d*vig,.05,1.12)[...,None]
    if mask is not None: m=mask[...,None]; x=x*(m+(1-m)*wall)
    x=np.clip(x*v*dark,0,1); x=x*x*(3-2*x)*.45+x*.55; return (np.clip(x,0,1)*255).astype(np.uint8)
def paint(im):
    k=kuwahara(im,4)*.62+im.astype(np.float32)*.38; b=cv2.GaussianBlur(k,(0,0),9); d=k+(k-b)*.28; s=cv2.GaussianBlur(d,(0,0),1.1); d=d+(d-s)*.9
    h,w=im.shape[:2]; rng=np.random.default_rng(2); n=cv2.GaussianBlur(rng.normal(0,1,(h,w)).astype(np.float32),(0,0),1.2); n=cv2.blur(n,(1,5)); return np.clip(d+n[...,None]*7,0,255).astype(np.uint8)
def ink(im,mask):
    g=cv2.cvtColor(im,cv2.COLOR_BGR2GRAY).astype(np.float32)/255; g=cv2.bilateralFilter(g,7,.12,5); fg=g[mask>.5]; lo,hi=np.percentile(fg,2),np.percentile(fg,98.5); t=np.clip((g-lo)/(hi-lo),0,1)**.62
    S=2; h,w=g.shape; T=cv2.resize(t,(w*S,h*S),interpolation=cv2.INTER_CUBIC); M=cv2.resize(mask,(w*S,h*S)); sm=cv2.GaussianBlur(T,(0,0),14)
    yy,xx=np.mgrid[0:h*S,0:w*S].astype(np.float32); P=7.6
    def lines(ang,bend,per): p=xx*np.cos(ang)+yy*np.sin(ang)+sm*bend; return .5+.5*np.cos(2*np.pi*p/per)
    a=lines(1.25,46,P); b=lines(.42,-40,P); c=lines(2.2,30,P)
    black=(a<np.clip(1.02-T*1.30,0,1)**1.1)|((b<np.clip(.66-T*1.45,0,1)))|((c<np.clip(.36-T*1.5,0,1)))|(T<.05)
    e=cv2.Canny((cv2.GaussianBlur(T,(0,0),2.2)*255).astype(np.uint8),26,60); e=cv2.dilate(e,np.ones((3,3))); edge=cv2.morphologyEx((M>.5).astype(np.uint8),cv2.MORPH_GRADIENT,np.ones((5,5)))
    k=(black&(M>.5))|((e>0)&(M>.5))|(edge>0); yn=np.random.default_rng(1).normal(0,1,(h*S,w*S)).astype(np.float32); pn=cv2.GaussianBlur(yn,(0,0),30); pn/=pn.std()
    paper=np.stack([150+pn*5,184+pn*6,204+pn*6],-1); inkc=np.array([22,22,30],np.float32)
    # hatched shadow behind him
    sh=cv2.GaussianBlur(np.roll(M,(18,70),(0,1)),(0,0),16)*np.clip(1.2-abs(xx-w*S*.5)/(w*S*.55),0,1); bg=(lines(.9,0,9)<sh*.62)&(M<.5)
    kk=cv2.GaussianBlur((k|bg).astype(np.float32),(0,0),.7)[...,None]; out=paper*(1-kk)+inkc*kk; r=np.clip(1.18-(((xx/w/S-.5)/.62)**2+((yy/h/S-.5)/.62)**2)*.42,.5,1.05)[...,None]
    return cv2.resize(np.clip(out*r,0,255).astype(np.uint8),(w,h),interpolation=cv2.INTER_AREA)
