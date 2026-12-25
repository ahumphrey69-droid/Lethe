import os; os.environ['OPENCV_IO_ENABLE_OPENEXR']='1'
import sys; sys.path.insert(0,'/home/claude/doll'); from post import *
from exr import rd_exr; D='/home/claude/doll/'
al=lambda n: rd(n,cv2.IMREAD_UNCHANGED)[...,3].astype(np.float32)/255
FIG=al('n_mask.png'); BASE=paint(grade(rd('n_a.png'),1.05,1.0,FIG,.62)).astype(np.float32)/255
H,W=FIG.shape; ID=rd_exr(D+'p_id.exr')[...,:3]  # B=facing G=weapon R=armor
MASK={'w':np.clip(ID[...,1],0,1).copy(),'a':np.clip(ID[...,2],0,1).copy()}; FAC=ID[...,0].copy()
def light(k):
    i=rd_exr(D+f'p_{k}.exr') if os.path.exists(D+f'p_{k}.exr') else None
    return None if i is None else np.maximum(i[...,:3],0).mean(-1)
LIT={k:light(k) for k in 'wa'}
YY,XX=np.mgrid[0:H,0:W].astype(np.float32)
def noise(sx,sy,seed,oct=4):
    r=np.random.default_rng(seed); o=np.zeros((H,W),np.float32); a=1;t=0
    for k in range(oct):
        g=r.random((int(H/sy)+4,int(W/sx)+4)).astype(np.float32); o+=a*cv2.resize(g,(W,H),interpolation=cv2.INTER_CUBIC); t+=a; a*=.52; sx=max(2,sx/2); sy=max(2,sy/2)
    return o/t
B=lambda x,s: cv2.GaussianBlur(x,(0,0),s)
sm=lambda x,a,b: (lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def aura(k,lv,seed=5):
    # everything here is a function of the piece's own outline, its plus, and time (the seed stands in for the moment)
    m=MASK[k]; p=min(lv/8,1.1); reach=(24+(250 if k=='a' else 300)*p**1.6); w1=noise(80,120,seed)-.5; w2=noise(26,46,seed+1)-.5
    src=m if k=='a' else np.clip(B(m,2.5)*1.6,0,1)
    acc=np.zeros((H,W),np.float32); n=int(max(40,reach/2)); st=[B(src,1.5+i*(1.5+(5.0 if k=='w' else 3.0)*p)) for i in range(5)]; st=[x/max(x.max(),1e-3) for x in st]
    for i in range(n):
        t=i/(n-1); d=t*reach; amp=(14+105*p)*t**1.1; j=t*3.999; j0=int(j); f=j-j0; ms=st[j0]*(1-f)+st[j0+1]*f
        s=cv2.remap(ms,XX+w1*amp*1.7+w2*amp*.8,YY+d+w2*amp*.6,cv2.INTER_LINEAR); acc=np.maximum(acc,s*(1-t)**(1.45-.45*p))
    tong=noise(24,120,seed+2,4); flame=np.clip(acc*(1.2+.35*p)-(tong-.30)*1.0,0,1)**1.2*sm(acc,.01,.2)
    rid=1-abs(2*noise(34,170,seed+3,3)-1); wisp=sm(rid,.86,1.0)**1.5*np.clip(acc*1.2,0,1)**1.3
    halo=.5*B(m,4)+.55*B(m,13)+.9*B(m,42)
    r=np.random.default_rng(seed+9); sp=np.zeros((H,W),np.float32); ys,xs=np.where(m>.5); cnt=int((5+90*p**1.8)*(1 if k=='a' else .6))
    for j in range(cnt):
        q=r.integers(len(ys)); u=r.random()**.8; y=ys[q]-u*reach*1.2-4; x=xs[q]+(r.random()-.5)*(30+110*p*u)
        if 9<y<H-9 and 3<x<W-3: L=r.uniform(1,5)*(.5+p*.7); cv2.line(sp,(int(x*8),int(y*8)),(int((x+r.uniform(-2,2))*8),int((y-L)*8)),float((1-u)*r.uniform(.4,1)),1,cv2.LINE_AA,3)
    return flame,wisp,halo,sp
def compose(parts,seed=5):
    """parts: list of (piece, level, (r,g,b))"""
    out=BASE.copy(); lum=BASE.mean(-1)
    G=lambda x,col: x[...,None]*col
    for k,lv,c in parts:
        c=np.array(c[::-1],np.float32); p=min(lv/8,1.1); hot=c*.55+.45; m=MASK[k]
        if LIT[k] is not None:
            L=LIT[k]/np.percentile(LIT[k][FIG>.5],96); out=1-(1-np.clip(out,0,1))*np.exp(-G(np.clip(L,0,3)*(.06+.62*p**1.6)*(1-MASK['a']*(.72 if k=='a' else 0)),c))
        fl,wi,ha,sp=aura(k,lv,seed+(0 if k=='a' else 40)); behind=1-FIG*(.93 if k=='a' else .35); far=cv2.resize(B(cv2.resize(m,(W//4,H//4),interpolation=cv2.INTER_AREA),30),(W,H)); far/=far.max(); out=1-(1-np.clip(out,0,1))*np.exp(-G(far*(1-FIG*.8)*(lum*7+.05)*(.10+1.15*p**1.8),c))
        rim=np.clip(FAC,0,1)**(5 if k=='a' else 2)*m
        # the piece keeps its own paint and turns toward the color, rather than being covered by it
        own=m*(.05+.27*p if k=='a' else .13+.5*p); out=out*(1-G(own,.55))+G(own*(lum*1.25+.02),c*.85+.15)
        core=np.clip(fl-.45,0,1)
        add=G(ha*(.10+.50*p**1.3)*(1-FIG*.7),c)+G(fl*(.35+1.05*p)*behind,c)+G(core*(.2+.9*p)*behind,hot)+G(wi*(.15+.75*p)*behind,hot)+G(rim*(.5+1.5*p),c*.75+hot*.25)+G(B(sp,.9)*1.3+B(sp,3.5)*2.2,hot)
        out=1-(1-np.clip(out,0,1))*np.exp(-add)
    return (np.clip(out,0,1)*255).astype(np.uint8)
ICE=(.10,.46,1.0)
if __name__=='__main__':
    import time; t=time.time()
    cv2.imwrite(D+'chk.png',np.hstack([compose([('w',4,ICE)]),compose([('w',9,ICE)]),compose([('a',4,ICE)]),compose([('a',9,ICE)])])[::1]); print(time.time()-t,[None if v is None else np.percentile(v,[50,90,99]) for v in LIT.values()])
