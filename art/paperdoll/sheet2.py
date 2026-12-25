import sys; sys.path.insert(0,'/home/claude/doll'); from post import *
from PIL import Image,ImageDraw,ImageFont; import glob
al=lambda n: rd(n,cv2.IMREAD_UNCHANGED)[...,3].astype(np.float32)/255
m0,m1=al('old_mask.png'),al('n_mask.png')
P=lambda n,m: paint(grade(rd(n),1.05,1.0,m,.62))
O,N=P('old_a.png',m0),P('n_a.png',m1); Wl=P('o_wall.png',m1)
F=(Wl*(1-m1[...,None]*.30)+N*m1[...,None]*.30).astype(np.uint8)
for n,i in (('old',O),('new',N),('fade',F)): cv2.imwrite(D+f'v_{n}.png',i)
font=lambda s: ImageFont.truetype([f for f in glob.glob('/usr/share/fonts/**/*.ttf',recursive=True) if 'DejaVuSerif-Bold.ttf' in f][0],s)
im=lambda n: Image.open(D+f'v_{n}.png').convert('RGB'); base=Image.open('/tmp/t/g.png').convert('RGB'); bg=(13,10,18)
def side(n):
    b=base.copy(); w,h=310,456; i=im(n); k=max(w/i.width,h/i.height); i=i.resize((int(i.width*k)+1,int(i.height*k)+1),Image.LANCZOS); x=(i.width-w)//2; i=i.crop((x,0,x+w,h))
    M=Image.new('L',(w*4,h*4),0); d=ImageDraw.Draw(M); d.ellipse((0,0,w*4,w*4),fill=255); d.rectangle((0,w*2,w*4,h*4),fill=255); b.paste(i,(31,29),M.resize((w,h),Image.LANCZOS)); return b
s=Image.new('RGB',(636*3+80,1040+520+190),bg); d=ImageDraw.Draw(s); T=(240,222,180)
s.paste(im('old'),(s.width//2-740,20)); s.paste(im('new'),(s.width//2+20,20)); d.text((s.width//2-736,1072),'First draft',font=font(34),fill=T); d.text((s.width//2+24,1072),'Second draft',font=font(34),fill=T)
for k,(n,t) in enumerate((('old','First draft, real size'),('new','Second draft, real size'),('fade','Second draft, hidden'))): s.paste(side(n),(20+k*656,1140)); d.text((24+k*656,1140+532),t,font=font(28),fill=T)
s.save(D+'paper-doll-second-draft.png')
