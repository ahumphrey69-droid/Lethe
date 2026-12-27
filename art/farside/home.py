import levels; from levels import level,A,pic; from farm import F; import bones; from pen import *
A.update({k:pic(v) for k,v in F.items()})
M=["RRRRRRRRRRRRRRRRRRRRRRRRR",
"RRRhhhhhhhhhhhhmmmmmgRRRR",
"RRhhhhhhhhhhhhmmmmmmgggRR",
"RRfffffffffffGffffffffgRR",
"RggTgggggggggpggggdgggggR",
"RgggggdgWWIWWWIWWggggTggR",
"RgTgggggWHoooooBWgggggggR",
"RggggggdWoooooooWgsgggggR",
"RgdgLgggIootoooooWgggdggR"[:25],
"RgggLgggWoooooqcWggggggTR",
"RggggggdWWWWDWWWWgdgggggR",
"RgTggggggdggpggggggwggggR",
"RRgggdggggggppggggggggdRR",
"RRRfffffffffffGffffffRRRR",
"RRRRRRRRRRRRRRDRRRRRRRRRR"]
M=[r[:25] for r in M]; M[8]="RgdgLgggIootooooIgggdgggR"
assert all(len(r)==25 for r in M),[len(r) for r in M]
g=['grass0','grass1','grass2','grass3']
day={'R':('ribs','6a3436','1c0b0d',.3),'g':(g,'79b04e','2b4a20',.55),'d':('daisies','fff6e0','2b4a20',.4),'T':('apple','6faa52','2b4a20',.25),'h':('hay','f0cc62','6a4f1c',.35),'m':('mown','d8bf74','57521f',.5),
'f':('fence','f2ead6','2f4f22',.15),'G':('gate','f2ead6','4c3d28',.1),'p':('path','cdb48c','4c3d28',.4),'W':('wall','d9c7a4','6b573e',.25),'I':('window','ffe9a6','7a6446',.1),'D':('door','b9713f','2a1a10',.1),
'o':('plank','9a6c42','4a301b',.35),'H':('hearth','ffb45a','3a2416',.1),'B':('bed','c9d6f0','4a301b',.1),'c':('cot','a9d0c4','4a301b',.1),'t':('table','f0dcb4','4a301b',.1),'q':('horse','e0a05a','4a301b',.1),'L':('wash','ffffff','2b4a20',.1),'s':('swing','c89a68','2b4a20',.1),'w':('wellhouse','cfc4b0','2b4a20',.1)}
dead={k:v for k,v in day.items()}
def ash(c,k=.16):
    r=[int(c[i:i+2],16) for i in(0,2,4)]; l=.3*r[0]+.6*r[1]+.1*r[2]; return ''.join('%02x'%int(max(0,min(255,(l+(v-l)*k)*m))) for v,m in zip(r,(.86,.88,1.)))
rock=(['sponge','breath','breath'],'8e4a4c','2b1518',.6)
dead={k:rock for k in day}; dead.update({'R':('ribs','b0645f','2f1014',.35),'W':('ruin','8c8078','241214',.3),'T':('poplar','a89c94','2b1518',.2),'L':('rags','a09aa0','2b1518',.2),'h':('bones0','8f7f74','2b1518',.3),'f':('fence','6e6460','2b1518',.3),'G':(None,'000000','2b1518',.3),'H':('hearth','4c4448','1c1012',0),'t':('table','7a6c68','241214',0),'q':('horse','e0a05a','241214',0),'w':('wellhouse','7a706c','2b1518',0),'s':('swing','7a6c68','2b1518',0),'D':('door','b9713f','2a1a10',.1),'B':('bed','6a6470','241214',0),'c':('cot','6a6470','241214',0)})
A['bones0']=pic(__import__('farm').sprite(0)) if False else A['mown']
an=[('hen',5,11,'f6e2c4'),('hen',7,12,'e0965a'),('hen',9,11,'f6e2c4'),('goat',20,5,'f2f0ea'),('cat',10,6,'e8a24e'),('dog',11,11,'c98d55')]
one=level(M,day,an+[('mower',15,2,'3a3040'),('child',18,7,'ffe08a')],1.0,[],(14,12),4)
M2=[list(r) for r in M]
for y,x in((5,10),(5,15),(7,8),(8,16),(6,16),(10,9),(8,8),(3,5),(3,6),(3,11),(3,17),(3,20),(13,6),(13,9),(13,17)): M2[y][x]='g'
M2[10][12]='g'; M2=[''.join(r) for r in M2]
B2=dict(hen='bhen',goat='bgoat',cat='bcat',dog='bdog')
hands=[('hand',8,5,'e0a878'),('hand',17,6,'e0a878'),('hand',7,9,'e0a878'),('hand',16,10,'e0a878'),('hand',12,4,'e0a878')]
two=level(M2,dead,[(B2[n],x,y,'d8cfc0') for n,x,y,c in an]+hands+[('hecatoncheir',12,7,'e0a878'),('thanatos',15,2,'c8c4e8'),('child',15,12,'ffe08a')],.46,[(12,7,5,(1,.6,.4),.45),(15,2,3,(.7,.7,1),.4)],(14,12),6)
B=lambda s,b=1:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif%s.ttf'%('-Bold' if b else ''),s)
def pins(im,ps):
    d=ImageDraw.Draw(im)
    for n,x,y in ps:
        cx,cy=x*72+12,y*88+12; d.ellipse((cx-19,cy-19,cx+19,cy+19),fill=(20,14,28),outline=(255,226,150),width=3); d.text((cx,cy),str(n),font=B(23),fill=(255,226,150),anchor='mm')
pins(one,[(1,14,14),(2,13,11.4),(3,11,8),(4,14,9),(5,19,7),(6,16,2),(7,11,6)]); pins(two,[(8,11,11),(9,13,7),(10,9,5),(11,16,2),(12,14,14)])
w,h=one.size
def block(title,sub,im,notes):
    lines=[]; tmp=ImageDraw.Draw(im); f=B(30,0)
    for n,t in notes:
        cur=''
        first=True
        for x in t.split():
            if tmp.textlength(cur+' '+x,font=f)>w-110: lines.append((n if first else '',cur)); first=False; cur=x
            else: cur=(cur+' '+x).strip()
        lines.append((n if first else '',cur))
    s=Image.new('RGB',(w+40,h+150+len(lines)*44+40),(10,8,14)); d=ImageDraw.Draw(s); d.text((22,16),title,font=B(50),fill=(240,222,180)); d.text((22,84),sub,font=B(30,0),fill=(165,155,180)); s.paste(im,(20,136))
    for i,(n,t) in enumerate(lines):
        y=h+158+i*44
        if n: d.text((30,y),str(n),font=B(30),fill=(255,226,150))
        d.text((92,y),t,font=f,fill=(214,206,222))
    return s
a=block('Home','The whole of level 30. You come down the well from the Styx, and there is a door.',one,[(1,'The door you came through. On this side it is just the garden gate of your own house.'),(2,'The dog is asleep on the step and does not wake. He knows your footsteps.'),(3,'The table is laid for three.'),(4,'The small wooden horse, and a small bed. You found its twin by the river.'),(5,'The one you came for: here your child, by the swing. If it is your wife, she is at the table, and looks up.'),(6,'Somebody is cutting the hay at the far end of the field. He does not look up. He has no face under the hat.'),(7,'The cat, by the fire. Hens and a goat outside. Nothing here can hurt you.')])
b=block('You take their hand','All at once, between one step and the next. This was never your house.',two,[(8,'The dog is still curled up where he slept. So are the others, where they stood. They have been bones for a very long time.'),(9,'The Hecatoncheir. The house was standing in his palm.'),(10,'His hands come up through the walls. Break them, or keep away from them.'),(11,'The man in the field has put down the scythe and started walking. He is Thanatos. He cannot be fought, so the fight has to be over before he gets here.'),(12,'The door is shut until the Hecatoncheir is dead. The wooden horse still has its color; so has your child.')])
s=Image.new('RGB',(a.width,a.height+b.height),(10,8,14)); s.paste(a,(0,0)); s.paste(b,(0,a.height)); s.save('farside-home.png'); print(s.size); s.thumbnail((1500,2600)); s.save('/tmp/t/home.png')
