# "The Crossing": a ground for strings in D minor. Eight bars that go down a whole octave of the bass and climb halfway back, five times over;
# above them one slow song, then a second one over it, and at the last the first song again, with notes gone from it.
import numpy as np, subprocess, sys
from scipy.signal import fftconvolve, butter, sosfilt
from load import load, SR
B=load(); R=np.random.default_rng(7)
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def mid(s): return 12*(int(s[-1])+1)+N[s[0]]+(-1 if 'b' in s else 1 if '#' in s else 0)
def line(t):                       # "D3:4 C3:2 .:2" -> notes and lengths in beats
    out=[];p=0
    for w in t.replace('|',' ').split():
        n,l=w.split(':'); l=float(l); out+=[] if n=='.' else [(mid(n),p,l)]; p+=l
    return out,p
# the ground, in four voices; most bars lean on a note of the bar before and then let go of it
bass ="D3:4 | C3:4 | Bb2:4 | A2:4 | G2:4 | F2:4 | Bb2:4 | A2:4"
tenor="A3:4 | A3:4 | F3:4  | F3:4 | D3:4 | D3:4 | F3:4  | E3:4"
alto ="D4:4 | C4:4 | C4:2 Bb3:2 | Bb3:2 A3:2 | A3:2 Bb3:2 | A3:4 | A3:2 D4:2 | D4:2 C4:2"
top  ="F4:4 | F4:2 E4:2 | E4:2 D4:2 | D4:2 C4:2 | D4:4 | D4:2 F4:2 | F4:4 | F4:2 E4:2"
song ="  .:2 A4:2 | A4:1 C5:1 E5:2 | F5:2 D5:2 | D5:2 C5:1 Bb4:1 | A4:2 Bb4:2 | A4:3 D5:1 | F5:3 E5:1 | D5:2 C5:2"
song2="  .:2 A4:2 | A4:1 C5:1 E5:2 | F5:2 D5:2 | D5:2 C5:1 Bb4:1 | A4:2 Bb4:2 | A4:3 D5:1 | F5:3 E5:1 | D5:2 E5:2"
high ="  .:1 A5:3 | A5:2 G5:1 E5:1 | A5:2 Bb5:2 | A5:3 G5:1 | D6:3 C6:1 | A5:2 F5:1 G5:1 | A5:2 D6:2 | D6:2 C6:2"
peak ="F6:3 E6:1 | E6:2 C6:2 | D6:4 | A5:2 C6:2 | D6:2 Bb5:2 | A5:3 D6:1 | F6:2 E6:2 | D6:2 C6:2"
gone ="  .:2 A4:2 | .:2 E5:2 | F5:2 .:2 | .:2 C5:2 | A4:4 | .:4 | .:4 | .:4"
P=32; BEAT=1.06
# time: every pass breathes out at its end
def when(b):
    k,r=divmod(b,P); g=lambda r:r+.9*max(0,(r-28)/4)**2+.25*max(0,(16-abs(r-16))/16)**8; return BEAT*(k*(P+.9)+g(r))+.4
T=when(5*P)+14; out={k:np.zeros((int(T*SR),2)) for k in('dry','wet')}
def play(inst,m,b,l,vol,loud,pan,swell=.25,att=.22,rel=.55,late=.02,wet=1.):
    s,e=when(b)+R.uniform(-late,late),when(b+l)+.12; n=int((e-s+rel)*SR); a=np.zeros((n,2))
    for layer,w in((0,np.cos(loud*np.pi/2)),(1,np.sin(loud*np.pi/2))):
        c=[q for q in B[inst] if q[1]==layer]; sm,_,x,_=min(c,key=lambda q:abs(q[0]-m)+(.3 if q[0]>m else 0)); r=2**((m+R.normal(0,.025)-sm)/12)
        t=np.arange(n)*r; have=len(x)-1.2*SR
        if t[-1]>have:                                        # longer than the bow was: go round again, blended
            c0,c1=2.*SR,have; f=1.2*SR; u=np.where(t>c1,c0+f+(t-c1),t); y=np.stack([np.interp(u,np.arange(len(x)),x[:,i]) for i in(0,1)],1)
            z=(t>c1-f)&(t<=c1); q=(t[z]-(c1-f))/f; alt=np.stack([np.interp(c0+(t[z]-(c1-f)),np.arange(len(x)),x[:,i]) for i in(0,1)],1); y[z]=y[z]*np.cos(q*np.pi/2)[:,None]+alt*np.sin(q*np.pi/2)[:,None]
        else: y=np.stack([np.interp(t,np.arange(len(x)),x[:,i]) for i in(0,1)],1)
        a+=y*w
    t=np.arange(n)/SR; d=e-s; env=np.clip(t/att,0,1)**1.3*np.where(t>d,np.cos(np.clip((t-d)/rel,0,1)*np.pi/2)**2,1)*(1+swell*np.sin(np.clip(t/d,0,1)*np.pi)-swell*.4)
    mono=a.mean(1); a=.55*a+.45*mono[:,None]; th=(pan+1)*np.pi/4; a=a*env[:,None]*vol*np.array([np.cos(th),np.sin(th)])*1.414
    i=int(s*SR); j=min(len(out['dry']),i+n); out['dry'][i:j]+=a[:j-i]; out['wet'][i:j]+=a[:j-i]*wet
def voice(inst,t,k,vol,loud,pan,shift=0,**o):
    L,p=line(t); assert p==P,(t,p)
    for m,b,l in L: play(inst,m+shift,k*P+b,l,vol*(1+.18*np.sin(b/P*np.pi))*(1-.45*max(0,(b-20)/12) if k==3 else 1),loud,pan,**o)
#        the ground      its bass an octave down
ground=[(.58,.05,0),(.74,.20,.42),(.98,.48,.66),(1.28,.80,.95),(.56,.05,.22)]
for k,(v,ld,low) in enumerate(ground):
    voice('cello',bass,k,.95*v,ld,.32,att=.3); voice('cello',tenor,k,.62*v,ld,.12,att=.3); voice('viola',alto,k,.62*v,ld,-.05,att=.26); voice('viola',top,k,.66*v,ld,-.25,att=.26)
    if low: voice('bass',bass,k,low,ld,.42,shift=-12,att=.35,wet=.6)
    if k in(2,3): voice('violin',top,k,.30*v,ld,-.5,att=.35)
voice('solo',song,1,.70,.12,-.12,swell=.4,att=.2); voice('violin',song,1,.16,.1,-.4,att=.35)
voice('solo',song2,2,.76,.35,-.12,swell=.4,att=.18); voice('violin',song2,2,.30,.35,.25,att=.3)
voice('violin',high,2,.46,.2,-.42,swell=.45,att=.4)
voice('violin',song,3,.80,.75,.22,swell=.4,att=.25); voice('viola',song,3,.48,.7,.05,shift=-12,att=.25)
voice('solo',peak,3,.70,.5,-.18,swell=.45,att=.22); voice('violin',high,3,.40,.5,-.45,swell=.4,att=.35)
voice('solo',gone,4,.50,.03,-.12,swell=.45,att=.3)
# the last chord: only D and A, no telling whether it is sad
for i,m,v,p in(('bass','D2',.4,.4),('cello','D3',.7,.3),('cello','A3',.45,.1),('viola','D4',.42,-.15),('solo','A4',.36,-.12)): play(i,mid(m),5*P,7,v,.03,p,swell=.1,att=.6,rel=4.5)
# the cave: early echoes off the walls and a long dark tail
n=int(5.5*SR); t=np.arange(n)/SR; ir=np.zeros((n,2))
for lo,hi,rt in((90,350,4.2),(350,1200,3.8),(1200,3500,2.7),(3500,9000,1.4)):
    sos=butter(2,[lo,hi],'band',fs=SR,output='sos'); ir+=sosfilt(sos,R.normal(size=(n,2)),axis=0)*10**(-3*t/rt)[:,None]*(1-np.exp(-t/.03))[:,None]
ir=np.vstack([np.zeros((int(.028*SR),2)),ir]); 
for d,g in((.019,.5),(.031,.4),(.043,.35),(.061,.3)): ir[int(d*SR),0]+=g*18; ir[int((d+.007)*SR),1]+=g*18
ir/=np.sqrt((ir**2).sum(0)); w=np.stack([fftconvolve(out['wet'][:,i],ir[:,i])[:len(out['wet'])] for i in(0,1)],1)
y=out['dry']*.72+w*.62; y=sosfilt(butter(2,32,'high',fs=SR,output='sos'),y,axis=0)
f=int(5*SR); y[-f:]*=np.cos(np.linspace(0,np.pi/2,f))[:,None]**2
y/=np.abs(y).max()/.84; np.save('mix.npy',y.astype(np.float32)); y.astype(np.float32).tofile('mix.f32')
rms=lambda a:20*np.log10(np.sqrt((a**2).mean())+1e-9)
print('length',round(T,1),'s; loudness by pass',[round(rms(y[int(when(k*P)*SR):int(when((k+1)*P)*SR)]),1) for k in range(5)])
