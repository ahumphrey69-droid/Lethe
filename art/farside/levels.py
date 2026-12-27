from beasts import *; from ground import G
rng=np.random.default_rng(5)
TW,TH=72,88
def pic(im): return np.asarray(im.crop((0,38,128,194)).resize((TW,TH),Image.LANCZOS),float)/255
A={k:pic(v) for k,v in G.items()}; A.update({k:pic(v) for k,v in B.items()})
for k,i in dict(player=278,kraken=287,golem=283,phantom=291,horror=284,salamander=293,naga=289,revenant=292,dragon=281,lich=288,amulet=278+49).items(): A[k]=pic(glyph(i))
names=['G_X']
def mk(c): return tuple(int(c[i:i+2],16)/255 for i in(0,2,4))
def level(rows,T,who,amb=.34,lights=(),me=None,near=6):
    h,w=len(rows),len(rows[0]); assert all(len(r)==w for r in rows),[len(r) for r in rows]
    P=np.zeros((h*TH,w*TW,3)); L=np.full((h,w),amb)
    ls=[(me[0],me[1],near,(1,1,1),.8)]+list(lights); LC=np.ones((h,w,3))*amb
    yy,xx=np.mgrid[0:h,0:w]
    for x,y,r,c,k in ls:
        d=np.hypot(xx-x,yy-y); f=np.clip(1-d/r,0,1)**.8*k; LC+=f[...,None]*np.array(c)
    LC=np.clip(LC,0,1.15)
    for y in range(h):
        for x in range(w):
            g,f,b,j=T[rows[y][x]]
            if isinstance(g,(tuple,list)): g=g[rng.integers(len(g))]
            f=np.array(mk(f))*(1+rng.uniform(-.22,.22)*j); b=np.array(mk(b))*(1+rng.uniform(-.35,.35)*j)
            a=A[g][...,None] if g else 0; cell=np.ones((TH,TW,1))*b*(1-a)+f*a
            P[y*TH:y*TH+TH,x*TW:x*TW+TW]=cell*LC[y,x]
    for n,x,y,c in who+[('player',me[0],me[1],'e8ecff')]:
        a=A[n][...,None]; s=P[y*TH:y*TH+TH,x*TW:x*TW+TW]; k=np.clip(np.asarray(Image.fromarray((A[n]*255).astype('uint8')).filter(ImageFilter.MaxFilter(5)),float)/255,0,1)[...,None]; s[:]=s*(1-k*.8)*(1-a)+np.array(mk(c))*a
    return Image.fromarray((np.clip(P,0,1)*255).astype('uint8'))
sh=['shingle','shingle1','shingle2','shingle3']; wa=['water']*7+['drowned']; as_=['ash','ash1','ash2','ash3']; bw=['bankwall','bankwall1','bankwall2']
X={}
X[25]=level([
"#####################",
"##......#####.....###",
"#....s.....,,,.s...##",
"#..........====......",
"~~~~~~~~~~~====~~~~~~",
"~~~~~~~~~~~~~~~~~~~~~",
"~~~~~~~~~~~~~~~~~~~~~",
"~~~~~~~~~~~~~~~~~~~~~",
"::::::::::::::::::::::"[:21]],{
'#':(bw,'5f6673','23262e',.5),'.':(sh,'767c86','14161c',1),',':('prints','8d8a80','14161c',.6),'s':('stones','9aa0ad','14161c',.3),'=':('jetty','8a7355','1a140e',.4),
'~':(wa,'b9cfd6','26343d',.45),':':(wa,'5d7078','151e25',.4)},[('charon',12,5,'d8c48a')],.42,[(12,5,4.5,(1,.78,.4),.5)],(12,3))
X[26]=level([
"#####################",
"###..f..##..mm..#####",
"##..ff.....mmmm...f##",
"#..fff..t..mmmm..ff.#",
"#...f......mmm...ff.#",
"#mm.....f......t....#",
"#mmmm..ff.........f.#",
"##mm....f..##..o..###",
"#####################"],{
'#':('roots','7d7466','1c1a17',.5),'.':([None,None,'ash1'],'5a6152','1b2019',1),'f':('asphodel','e9e6cf','1b2019',.4),'m':('mire','8a8f55','23260f',.6),'t':('poplar','c9c4b4','1b2019',.2),'o':('well','a8b4d0','0b0d12',0)},
[('shade',12,1,'aab6cc'),('shade',14,5,'aab6cc'),('lampad',5,2,'ffb05a'),('phantom',17,6,'7a86a8'),('empusa',10,5,'e08a62')],.5,[(5,2,4,(1,.6,.25),.7)],(7,4))
X[27]=level([
"#####################",
"##...i...###...w..###",
"#..iii.......iii...##",
"#.iiwii..#..iiiii...#",
"#..iii..##...wi..i..#",
"#.......#.......iii.#",
"##..w......ii..iwi.##",
"###...o...iiii...####",
"#####################"],{
'#':('icewall','9fc4e0','1d3346',.4),'.':([None],'4d6b80','14222e',1),'i':('ice','8fc3e6','1b3a52',.5),'w':('wail','a9d6f2','1b3a52',.4),'o':('well','c4d8ff','08101a',0)},
[('eidolon',14,3,'e8ecff'),('ker',6,5,'d85a64'),('ker',4,2,'d85a64'),('revenant',17,2,'9fb0c4')],.45,[],(10,4))
X[28]=level([
"#####################",
"#..fff..####...ff..##",
"#..ff.........fff...#",
"#......p.......f....#",
"#.f...pp.##.........#",
"#ff..pp..###..ff..f.#",
"#f..p.........fff.ff#",
"##.....f...o...f...##",
"#####################"],{
'#':('basalt','3b3550','0d0b14',.4),'.':(as_,'8f8a96','1b1820',.8),'p':('prints','c6c0cc','1b1820',.3),'f':('cold','7fb4ff','0e1530',.3),'o':('well','b9c8ff','07080f',0)},
[('eurynomos',7,2,'7f93d6'),('salamander',16,4,'ff7a3a'),('ker',12,6,'d85a64'),('shade',3,2,'aab6cc')],.34,[(4,1,3.6,(.35,.55,1),.6),(15,2,3.6,(.35,.55,1),.6),(1,5,3,(.35,.55,1),.6),(15,6,3.6,(.35,.55,1),.6),(18,6,3,(.35,.55,1),.6)],(4,5))
X[29]=level([
"#####################",
"##....~~~~~~~~...####",
"#...~~~~~~~~~~~~...##",
"#..~~~~~..~~~~~~~...#",
"#..~~~~....~~~~~~~..#",
"#...~~~~..~~~~~~~...#",
"##....~~~~~~~~~.....#",
"###......~~~....o.###",
"#####################"],{
'#':('skulls','a59f8c','15130f',.35),'.':(sh,'5e5a52','131210',.9),'~':(['still','still',None],'69707c','07080c',.4),'o':('well','d6d0ff','060509',0)},
[('erinyes',17,4,'e0503c'),('kraken',12,3,'5f7fa8'),('phobetor',4,2,'b48ae0'),('lich',2,4,'d8d2a0')],.55,[],(9,4),6.5)
X[30]=level([
"#####################",
"###.o..z...####..z.##",
"##..oo....zz##..ooo##",
"#..z......z.....oo..#",
"#.zz...oo......z....#",
"#..z..ooo..........##",
"##......o....#..z..##",
"####..z.....###...###",
"#####################"],{
'#':('ribs','a8605c','2a0f12',.35),'.':([None],'000000','2b1518',1),'o':('sponge','8e4a4c','2b1518',.5),'z':('breath','8e4a4c','241114',.5)},
[('hecatoncheir',12,4,'e0a878'),('horror',3,2,'a070b8'),('eurynomos',17,5,'7f93d6'),('shade',15,2,'aab6cc')],.46,[],(7,6))
if __name__=='__main__':
    F=lambda s:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf',s); FB=lambda s:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf',s)
    T={25:('25  The river Lethe','The crossing. Charon waits; the fare is gold.'),26:('26  Acheron','Mire and pale asphodel. The dead who are still arriving.'),27:('27  Cocytus','The river of wailing, frozen. Some of it looks back.'),28:('28  Phlegethon','Fire that gives light and no warmth. Ash keeps every footprint.'),29:('29  Styx','Black still water that shows what a thing really is.'),30:('30  Tartarus','The rock is alive. The Amulet is here.')}
    w,h=X[25].size; s=Image.new('RGB',(w*2+60,(h+130)*3+30),(10,8,14)); d=ImageDraw.Draw(s)
    for i,(k,im) in enumerate(X.items()):
        x,y=20+i%2*(w+20),20+i//2*(h+130); d.text((x+4,y),T[k][0],font=FB(46),fill=(240,222,180)); d.text((x+4,y+58),T[k][1],font=F(30),fill=(160,150,175)); s.paste(im,(x,y+108))
    s.save('/home/claude/farside/farside-levels.png'); s.resize((s.width//2,s.height//2),Image.LANCZOS).save('/tmp/t/l.png'); print(s.size)
