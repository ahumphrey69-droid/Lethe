import numpy as np, glob, subprocess, os, pickle
SR=44100
def rd(f): return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f,'-f','f32le','-ac','2','-ar',str(SR),'-'],capture_output=True).stdout,np.float32).reshape(-1,2).copy()
def pitch(x):                      # fundamental, from the autocorrelation of the steady part
    a=int(1.5*SR); m=x[a:a+int(1.5*SR)].sum(1); m=m-m.mean(); n=len(m); F=np.fft.rfft(m*np.hanning(n),2*n); ac=np.fft.irfft(np.abs(F)**2)[:n]; ac/=ac[0]; ac=ac/(1-np.arange(n)/n+.05)
    lo,hi=int(SR/2200),int(SR/28); s=ac[lo:hi]; pk=[i for i in range(1,len(s)-1) if s[i]>s[i-1] and s[i]>=s[i+1]]; top=max(s[i] for i in pk); i=next(i for i in pk if s[i]>.9*top); L=i+lo
    k=max(1,int(min(20,n*.5/L))); w=np.arange(int(k*L-L*.3),int(k*L+L*.3)); j=w[np.argmax(ac[w])]; return SR*k/j
D={'cello':'Cello Section/susvib','bass':'Solo Contrabass/SusVib','solo':'Solo Violin/Arco Vib','viola':'Viola Section/susvib','violin':'Violin Section/susVib'}
def load():
    if os.path.exists('bank.pkl'): return pickle.load(open('bank.pkl','rb'))
    B={}
    for k,d in D.items():
        for f in sorted(glob.glob(f'vsco/Strings/{d}/*.wav')):
            x=rd(f); e=np.sqrt(np.convolve((x**2).mean(1),np.ones(441)/441,'same')); on=np.argmax(e>.12*e.max()); x=x[max(0,on-int(.03*SR)):]; loud=int(not any(t in f for t in('_v1','_p.wav')))
            hz=pitch(x); m=69+12*np.log2(hz/440); body=np.sqrt((x[SR:3*SR]**2).mean()); B.setdefault(k,[]).append((m,loud,x/body*.1,os.path.basename(f)))
    pickle.dump(B,open('bank.pkl','wb')); return B
if __name__=='__main__':
    for k,v in load().items(): print(k,' '.join(f"{n.split('_')[-3 if k in('cello','viola','bass') else -2]}{'fp'[1-l]}={m:.2f}/{len(x)/SR:.0f}s" for m,l,x,n in sorted(v,key=lambda q:q[0])))
