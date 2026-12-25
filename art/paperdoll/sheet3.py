exec(open('/home/claude/doll/sheet2.py').read().split("s=Image.new('RGB',(636*3+80,1040")[0])
import aura; from aura import compose,ICE
A=lambda n,p: cv2.imwrite(D+f'v_{n}.png',compose(p))
for n,l in (('4',4),('8',8.8)): A('w'+n,[('w',l,ICE)]); A('a'+n,[('a',l,ICE)]); A('b'+n,[('a',l,ICE),('w',l,ICE)])
T=(240,222,180); cw,ch=600,1000; s=Image.new('RGB',(cw*3+80,2*(ch+80)+20),bg); d=ImageDraw.Draw(s)
for r,(q,t) in enumerate((('4','at +4'),('8','at +8'))):
    for c,(k,nm) in enumerate((('w','Weapon'),('a','Armor'),('b','Both'))):
        x,y=20+c*(cw+20),20+r*(ch+80); s.paste(im(k+q).crop((30,0,30+cw,ch)),(x,y)); d.text((x+4,y+ch+14),f'{nm} {t}',font=font(32),fill=T)
s.save(D+'paper-doll-glow.png')
A('r1',[('w',8.8,(1.0,.30,.05))]); A('r2',[('a',6,ICE),('w',6,(.66,.20,1.0))]); A('r3',[('a',5,(.42,.75,.10))])
s=Image.new('RGB',(636*3+80,1210),bg); d=ImageDraw.Draw(s)
for k,(n,t) in enumerate((('b4','Both at +4'),('w8','Weapon at +8'),('b8','Both at +8'),('r1','Fire rune at +8'),('r2','Two colors at +6'),('r3','Cursed armor'))): x,y=20+k%3*656,20+k//3*600; s.paste(side(n),(x,y)); d.text((x+4,y+532),t,font=font(28),fill=T)
s.save(D+'paper-doll-glow-in-the-sidebar.png')
