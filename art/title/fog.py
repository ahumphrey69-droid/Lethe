# The mist: far things fade into the light at the end of the cave.
import cv2,numpy as np,sys,os
os.environ['OPENCV_IO_ENABLE_OPENEXR']='1'
import OpenEXR
c,z,out=sys.argv[1:4]
I=cv2.imread(c,-1)[:,:,:3].astype('f')/65535; h,w=I.shape[:2]
f=OpenEXR.File(z).channels(); k=[x for x in f if x in('RGBA','RGB')]; d=f[k[0]].pixels if k else np.dstack([f['R'].pixels,f['A'].pixels]); A=d[...,-1]; Z=np.where(A>.5,d[...,0]/np.maximum(A,.01),400)
Z=Z-26; Y,X=np.mgrid[0:h,0:w].astype('f'); x=(X/w-.5)*15.6; y=(h-Y)/w*15.6
far=np.median(X[Z>100]) if (Z>100).any() else w/2; cx=(far/w-.5)*15.6
r=np.hypot((x-cx)/1.55,(y-1.3)); core=np.exp(-(r/2.0)**2); halo=np.exp(-r/3.6)
fog=np.array([.86,.70,.60])*(.10+.52*halo)[...,None]+np.array([.98,.93,.88])*(.50*core)[...,None]        # BGR
t=1-np.exp(-np.clip(Z-4,0,None)/46); low=np.exp(-y/1.1)*(1-np.exp(-np.clip(Z,0,None)/24))*.55; t=1-(1-t)*(1-low)
n=np.zeros((h,w),'f'); rng=np.random.default_rng(3)
for s,aa in((5,.5),(11,.3),(23,.2)): n+=aa*cv2.resize(rng.random((max(2,int(s*h/w*2.6)),s)).astype('f'),(w,h),interpolation=cv2.INTER_CUBIC)
t=np.clip(t*(.80+.42*n),0,1)[...,None]
o=I*(1-t)+fog*t; o=np.clip(o,0,1); o=o+(rng.random(o.shape)-.5)/255
cv2.imwrite(out,(np.clip(o,0,1)*255+.5).astype('u1'))
