import sys; sys.path.insert(0,'/home/claude/doll'); from post import *
import os; from PIL import Image
F='/home/claude/doll/f/'; O='/home/claude/brogue/web/doll/'; os.makedirs(O,exist_ok=True); S=(500,722)
def save(a,n,q=84,ll=False):
    a=a[...,[2,1,0]+([3] if a.shape[2]==4 else [])]; Image.fromarray(a).save(O+n+'.webp',quality=q,method=6,lossless=ll,exact=True)
small=lambda i,s=S: cv2.resize(i,s,interpolation=cv2.INTER_AREA)
ex=lambda p: os.path.exists(F+p)
Z=np.zeros((1040,720),np.float32)
if ex('wall.png'): save(small(paint(grade(cv2.imread(F+'wall.png'),1.05,1.0,Z,.62))),'wall')
for k in range(-1,12):
    if ex(f'm{k}.png'):
        m=cv2.imread(F+f'm{k}.png',-1); al=m[...,3].astype(np.float32)/255; arm=(m[...,2].astype(np.float32)/255); arm=(arm>.5).astype(np.float32)*al
        d=np.zeros((1040,720,3),np.float32); d[...,2]=al*255; d[...,1]=cv2.GaussianBlur(arm,(0,0),.8)*255; save(small(d.astype(np.uint8)),f'm{k}',90)
        n=cv2.imread(F+f'n{k}.png',-1).astype(np.float32); a=n[...,3:]/255; n=n[...,:3]*a+np.array([255,128,128],np.float32)*(1-a); save(small(cv2.GaussianBlur(n,(0,0),2.2).astype(np.uint8)),f'n{k}',86)
        if ex(f'a{k}.png'):
            p=paint(grade(cv2.imread(F+f'a{k}.png'),1.05,1.0,al,.62)); save(small(p),f'a{k}')
            if k>=0: c=p[140:700,130:560]; save(cv2.resize(np.clip(c.astype(np.float32)*1.12,0,255).astype(np.uint8),(330,430),interpolation=cv2.INTER_AREA),f'ia{k}',84)
def bleed(i):
    c=i[...,:3].astype(np.float32); a=i[...,3].astype(np.float32)/255; w=(a>.6).astype(np.float32); c=c*w[...,None]
    for s in(1.5,3,6,12): b=cv2.GaussianBlur(c,(0,0),s); bw=cv2.GaussianBlur(w,(0,0),s); f=(w<.5)&(bw>.004); c[f]=(b/np.maximum(bw,1e-4)[...,None])[f]; w[f]=1
    return c.astype(np.uint8),a
for k in range(26):
    if ex(f'w{k}.png'):
        c,a=bleed(cv2.imread(F+f'w{k}.png',-1)); p=paint(grade(c,1.12,.8,np.ones_like(a))); save(small(np.dstack([p,(a*255).astype(np.uint8)])),f'w{k}',88)
    if ex(f'iw{k}.png'):
        c,a=bleed(cv2.imread(F+f'iw{k}.png',-1)); p=paint(np.clip(c.astype(np.float32)*1.05,0,255).astype(np.uint8)); im=Image.fromarray(np.dstack([p[...,::-1],(a*255).astype(np.uint8)]),'RGBA'); im=im.crop(im.getchannel('A').point(lambda v:255 if v>60 else 0).getbbox())
        if k not in(3,17): im=im.rotate(-38 if k in(8,9,13,23) else 0 if k==22 else 142,expand=True,resample=Image.BICUBIC)
        im=im.crop(im.getchannel('A').point(lambda v:255 if v>60 else 0).getbbox()); im.thumbnail((300,300),Image.LANCZOS); im.save(O+f'iw{k}.webp',quality=86,method=6)
for k in range(7):
    if not(ex(f'k{k}b.png') and ex(f'k{k}f.png')): continue
    L=[]
    for l in 'bf':
        i=cv2.imread(F+f'k{k}{l}.png',-1)
        if k==1 and l=='b':      # embers glow, they are not white
            j=i[...,:3].astype(np.float32); hot=np.clip((j[...,2]-95)/110,0,1)[...,None]; i[...,:3]=(j*(1-hot)+hot*np.dstack([j[...,0]*.12,j[...,1]*.50,j[...,2]])).astype(np.uint8)
        if k==3:                 # river blue
            j=i[...,:3].astype(np.float32); y=(j@np.array([.2,.55,.25],np.float32))[...,None]; t=np.clip(y*1.45+4,0,255); i[...,:3]=np.clip(np.dstack([t*.98,t*.72,t*.46]),0,255).astype(np.uint8)
        c,a=bleed(i); q=paint(np.clip(c.astype(np.float32)*1.04,0,255).astype(np.uint8)); L.append(np.dstack([q,(a*255).astype(np.uint8)])); save(small(L[-1]),f'k{k}{l}',86)
    b,f=[Image.fromarray(x[...,[2,1,0,3]],'RGBA') for x in L]; b.alpha_composite(f); b=b.crop(b.getchannel('A').point(lambda v:255 if v>60 else 0).getbbox()); b.thumbnail((330,430),Image.LANCZOS); b.save(O+f'ik{k}.webp',quality=86,method=6)
print(sum(os.path.getsize(O+f) for f in os.listdir(O))//1024,'KB',len(os.listdir(O)))
