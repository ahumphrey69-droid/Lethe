from beasts import *; from ground import G
F=lambda s,b=0:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif%s.ttf'%('-Bold' if b else ''),s)
def wrap(d,t,f,w):
    o=['']
    for x in t.split():
        if d.textlength((o[-1]+' '+x).strip(),font=f)<=w: o[-1]=(o[-1]+' '+x).strip()
        else: o.append(x)
    return o
def tint(im,c,b,w,h):
    a=np.asarray(im.crop((0,38,128,194)).resize((w,h),Image.LANCZOS),float)[...,None]/255; k=lambda v:np.array([int(v[i:i+2],16) for i in(0,2,4)],float); return Image.fromarray((k(b)*(1-a)+k(c)*a).astype('uint8'))
def sheet(groups,out,cols,cw,pw,back='14101c'):
    ph=int(pw*156/128); W=cols*cw+40; tmp=ImageDraw.Draw(Image.new('RGB',(9,9))); y=24; plan=[]
    for title,sub,col,items in groups:
        plan.append(('h',y,title,sub,col)); y+=100
        for r in range(0,len(items),cols):
            row=items[r:r+cols]; hh=max([ph]+[48+34*len(wrap(tmp,t,F(23),cw-pw-54)) for _,_,_,t,_ in row]); plan.append(('r',y,row)); y+=hh+28
        y+=16
    s=Image.new('RGB',(W,y),(10,8,14)); d=ImageDraw.Draw(s)
    for p in plan:
        if p[0]=='h': d.text((24,p[1]),p[2],font=F(38,1),fill=p[4]); d.text((24,p[1]+48),p[3],font=F(24),fill=(160,150,175))
        else:
            for i,(im,c,n,t,b) in enumerate(p[2]):
                x=24+i*cw; s.paste(tint(im,c,b or back,pw,ph),(x,p[1])); d.text((x+pw+20,p[1]),n,font=F(29,1),fill=(240,232,214))
                for k,l in enumerate(wrap(d,t,F(23),cw-pw-54)): d.text((x+pw+20,p[1]+44+k*32),l,font=F(23),fill=(196,188,206))
    s.save(out); print(s.size)
b=B
sheet([
('Bosses: exactly one of each','Placed by hand, never random',(255,150,110),[
 (b['cerberus'],'e8583c','Cerberus','Guards the river bank on the far side. Lets you in. On the way out he smells your food, tears all of it away and stands there eating.',0),
 (b['hecatoncheir'],'e0a878','The Hecatoncheir','Level 30, before the Amulet. A hundred hands: it strikes everything beside it, every turn. Bringing friends does not help.',0),
 (b['thanatos'],'c8c4e8','Thanatos','Wakes when you take the Amulet. Slow. Cannot be killed. Never stops coming until you are over the river.',0)]),
('Singular: special, one at a time','Never more than one of each on a level, and not on every run',(200,160,255),[
 (b['erinyes'],'e0503c','The Erinyes','Three sisters who move as one. They come only if you betrayed someone: struck a companion, robbed the scales. You cannot hide from them.',0),
 (b['phobetor'],'b48ae0','Phobetor','The shape of fears. He takes the form and the blows of whatever came closest to killing you on this run.',0),
 (b['eidolon'],'e8ecff','Your eidolon','Your own image, with your own weapon and armor. One to a level at most.',0)]),
('Mobs: they spawn in the usual way','Alone or in groups, more of them the deeper you go',(150,220,170),[
 (b['shade'],'aab6cc','Shade','In crowds of three to five. Weak, but their touch takes memory instead of health.',0),
 (b['ker'],'d85a64','Ker','They come in twos and threes, flying, and only once you are bleeding.',0),
 (b['eurynomos'],'7f93d6','Eurynomos','Eater of the dead. Burrows, and bursts up where something has just died.',0),
 (b['empusa'],'e08a62','Empusa','Looks like a captive who wants to join you, until she is close. Look at the feet: one is bronze.',0),
 (b['lampad'],'ffb05a','Lampad','Carries torches. Whoever stands in her light goes mad: confused, seeing things.',0)]),
('Not an enemy','',(216,196,138),[(b['charon'],'d8c48a','Charon','The ferryman. Takes gold, says little.',0)]),
],'farside-creatures.png',3,640,176)
g=G
sheet([
('25  The river Lethe','',(185,207,214),[(g['drowned'],'b9cfd6','Lethe water','Curses let go of what you carry; so does your memory. Now and then a sleeper.','26343d'),(g['jetty'],'a08560','The landing','Where he waits.','1a140e'),(g['stones'],'9aa0ad','Waiting stones','Those who could not pay left their names.','14161c')]),
('26  Acheron','',(233,230,207),[(g['asphodel'],'e9e6cf','Asphodel','Hides you like tall grass, but it whispers: things hear you push through.','1b2019'),(g['mire'],'8a8f55','Mire','Holds your feet. No dodging, slow going.','23260f'),(g['poplar'],'c9c4b4','White poplar','Blocks the view.','1b2019'),(g['roots'],'7d7466','Roots','The walls here.','1c1a17')]),
('27  Cocytus','',(143,195,230),[(g['ice'],'8fc3e6','Ice','You slide one square further than you meant to.','1b3a52'),(g['wail'],'a9d6f2','Wailing ice','Step on it and it screams. Everyone near hears.','1b3a52'),(g['icewall'],'9fc4e0','Ice columns','The walls here.','1d3346')]),
('28  Phlegethon','',(127,180,255),[(g['cold'],'7fb4ff','Cold fire','Does not burn. Drains, and gives light to be seen by.','0e1530'),(g['prints'],'c6c0cc','Ash','Keeps footprints: yours for them to follow, theirs for you to read.','1b1820'),(g['basalt'],'5b5570','Basalt','The walls here.','0d0b14')]),
('29  Styx','',(150,160,180),[(g['still'],'8a94a4','Still water','Shows the truth: what is hidden, disguised or invisible is seen beside it.','07080c'),(g['skulls'],'a59f8c','Skulls','The walls here.','15130f')]),
('30  Tartarus','',(216,130,126),[(g['sponge'],'b05c5e','Living rock','Swallows every sound. You are silent on it.','2b1518'),(g['breath'],'b05c5e','Closing rock','The same, about to close behind you. The way back will not be the way in.','241114'),(g['ribs'],'b86a66','Ribs','The walls here.','2a0f12')]),
('Everywhere below','',(200,200,230),[(g['well'],'a8b4d0','The way down','A well, instead of stairs.','0b0d12'),(g['spring'],'d8e8ff','Spring of Mnemosyne','A new thought: memory, the river\'s opposite. Drink, and some of yourself comes back.','0f141c')]),
],'farside-ground.png',4,480,120)
