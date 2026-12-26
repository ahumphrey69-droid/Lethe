# Turns the renders into the pictures the title screen loads. argv: 'draft' uses the quick looks.
import sys,subprocess,numpy as np,cv2,OpenEXR
from PIL import Image
D=len(sys.argv)>1; O='/home/claude/brogue/web/title/'; o='/home/claude/title/o/'
def save(im,name,q,lossless=False): im.save(O+name+'.webp',quality=q,method=6,alpha_quality=90,exact=False); print(name,im.size,round(len(open(O+name+'.webp','rb').read())/1024),'KB')
def bleed(im):      # colour under the transparent edge, so that it does not go dark when it is made smaller
    a=np.array(im.convert('RGBA')).astype('f'); al=a[...,3:]/255; c=a[...,:3]*al; k=al.copy()
    for s in(3,9,27): c2=cv2.GaussianBlur(c,(0,0),s); k2=cv2.GaussianBlur(k,(0,0),s)[...,None]; m=(k<.02); c=np.where(m,c2,c); k=np.where(m,k2,k)
    return Image.fromarray(np.dstack([np.clip(c/np.maximum(k,.003),0,255),a[...,3:]]).astype('u1'),'RGBA')
g=lambda full,draft: draft if D else o+full
L=Image.open(g('letters.png','/tmp/lt.png')).convert('RGBA'); save(bleed(L),'name',84)
f=OpenEXR.File(g('lettersn.exr','/tmp/ltn.exr')).channels(); k=[x for x in f if x in('RGBA','RGB')][0]; p=f[k].pixels.astype('f'); al=p[...,3:]; n=p[...,:3]/np.maximum(al,.02); n=np.where(al<.05,np.array([.5,0.,.5],'f'),n); n=cv2.GaussianBlur(n,(0,0),.8); im=Image.fromarray((np.clip(n,0,1)*255).astype('u1')); im=im.resize((im.width*2//3,im.height*2//3),3); save(im,'face',82)
for w in('top','low'): save(bleed(Image.open(g(w+'.png',f'/tmp/f{w}.png'))),w,72)
for a,b in(('l','cave'),('p','cave-tall')):
    subprocess.run([sys.executable,'/home/claude/title/fog.py',g(f'cave{a}.png',f'/tmp/cv{a}.png'),g(f'cave{a}.exr',f'/tmp/cv{a}.exr'),f'/tmp/{b}.png'],check=True); save(Image.open(f'/tmp/{b}.png').convert('RGB'),b,80)
for a,b in(('c','boat'),('l','boat-lit')):
    s=Image.new('RGBA',(2048,2048),(0,0,0,0))
    for i in range(16): q=Image.open(o+f'b{a}{i:02d}.png').convert('RGBA'); s.paste(q,(512*(i%4),512*(i//4)))
    if a=='l': s=Image.alpha_composite(Image.new('RGBA',s.size,(0,0,0,255)),s).convert('RGB')
    save(s,b,80 if a=='c' else 74)
