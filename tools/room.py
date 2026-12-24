"""像素风小屋的背景：python3 tools/room.py，生成 web/art/ 里的白天、傍晚、夜里三张。需要 Pillow"""
import math,random,sys
from PIL import Image,ImageDraw
MODE=sys.argv[1] if len(sys.argv)>1 else "";LAMP=MODE!="dark";NAME=MODE;MODE="night" if MODE=="dark" else MODE;random.seed(4)
if not MODE:
    import subprocess
    for m in("day","dusk","night","dark"): subprocess.check_call([sys.executable,__file__,m])
    sys.exit()
H=lambda c:tuple(int(c[i:i+2],16) for i in(1,3,5))+(255,)
W,Ht=320,180;im=Image.new('RGBA',(W,Ht));d=ImageDraw.Draw(im);px=im.load()
def R(x,y,w,h,c): d.rectangle([x,y,x+w-1,y+h-1],fill=H(c))
def D(x,y,c):
    if 0<=x<W and 0<=y<Ht: px[x,y]=H(c)
# 墙纸：竖条加小花；墙裙
R(0,0,W,86,'#d8b987')
for x in range(0,W,16): R(x,0,8,60,'#dfc395'); R(x,0,1,60,'#cda976')
for y in range(6,60,12):
    for x in range(3+(y//12%2)*8,W,16): D(x,y,'#b9784f');D(x+1,y,'#b9784f');D(x,y-1,'#c98d5f');D(x+1,y+1,'#8a9a5b')
R(0,0,W,4,'#7a4a2b');R(0,4,W,1,'#5a3320');R(0,3,W,1,'#a0683c')
R(0,60,W,26,'#9a6238');R(0,59,W,1,'#6b3f24');R(0,60,W,2,'#c08a55');R(0,62,W,1,'#7b4a2b')
for x in range(0,W,20): R(x+2,65,16,15,'#8a5531');R(x+2,65,16,1,'#6b3f24');R(x+2,65,1,15,'#6b3f24');R(x+3,79,15,1,'#b57e4b');R(x+17,66,1,14,'#b57e4b')
R(0,82,W,4,'#7b4a2b');R(0,82,W,1,'#b57e4b');R(0,85,W,1,'#4d2c1a')
# 木地板：每块颜色略不同，有木纹和接缝
tone=['#b9793f','#c08146','#b27239','#c58849']
for r,y in enumerate(range(86,Ht,11)):
    x=-random.randrange(40)
    while x<W:
        w=random.randrange(38,66);c=random.choice(tone);R(max(x,0),y,w,11,c);R(max(x,0),y,w,1,'#d29a5c');R(max(x,0),y+10,w,1,'#82502a')
        for _ in range(5):
            gx=x+random.randrange(3,w-8);gy=y+random.randrange(3,9);[D(gx+k,gy,'#a4672f') for k in range(random.randrange(3,10)) if gx+k<x+w-1]
        if 0<=x<W: d.line([x,y,x,y+10],fill=H('#82502a'));D(x+2,y+3,'#6d4022');D(x+2,y+8,'#6d4022')
        if random.random()<.25:
            kx=x+w//2;R(kx,y+4,3,2,'#965c2b');D(kx+1,y+4,'#7b4824')
        x+=w
R(0,86,W,2,'#8a5529')
# 窗、树、山
R(131,12,60,46,'#5a3320');R(132,13,58,44,'#a86c3f');R(133,13,56,1,'#d29a5c');SKY={'day':('#79c0e4','#93d3ea','#b4e2ea','#d9eed6'),'dusk':('#8a6aa8','#d0788a','#f29a6a','#fbd08a'),'night':('#141a3c','#1c2550','#273364','#354478')}[MODE]
for y,c in zip((16,24,32,40),SKY): R(135,y,52,8,c)
for x in range(135,187):
    h=int(5+3*math.sin(x*.13)+2*math.sin(x*.31));R(x,54-h-4,1,h+4,'#7fb06a');D(x,54-h-4,'#a3cc7c');h2=int(3+2*math.sin(x*.2+2));R(x,54-h2,1,h2,'#5c9455')
R(171,34,3,18,'#6b4427');D(172,38,'#8f5f38')
for _ in range(150):
    a=random.random()*6.28;q=random.random()**.5;x=int(172+math.cos(a)*q*12);y=int(30+math.sin(a)*q*9)
    if 135<=x<186 and 16<=y<53: c=random.choice(['#4c8448','#5f9a52']+(['#8cc063'] if y<29 else ['#3b6b40']));R(x,y,2,2,c)
if MODE!='night':
    for x,y,w in((141,22,11),(143,20,6),(152,27,8)): R(x,y,w,2,'#ffffff' if MODE=='day' else '#ffd9b0')
else:
    R(143,19,7,7,'#fdf2c0');R(142,20,9,5,'#fdf2c0');R(146,18,5,5,SKY[0]);[D(x,y,'#ffffff') for x,y in((139,31),(154,20),(157,36),(181,20),(149,40))]
R(160,16,2,38,'#a86c3f');R(160,16,1,38,'#d29a5c');R(135,34,52,2,'#a86c3f');R(135,34,52,1,'#d29a5c')
R(127,57,68,4,'#a86c3f');R(127,57,68,1,'#d9a466');R(127,61,68,1,'#5a3320')
R(120,8,82,2,'#6b3f24');R(118,7,3,4,'#d9a94a');R(201,7,3,4,'#d9a94a')
for x0,f in((122,1),(186,-1)):
    for i in range(14):
        c=['#a63f3a','#c2524a','#d56b5c','#c2524a'][i%4]
        for y in range(10,62):
            t=(y-10)/52;wd=14-int(5*math.sin(t*3.14)) if y<40 else 10+int((y-40)*.15)
            if i<wd: D(x0+i if f>0 else x0+13-i,y,c if y<59 else '#e9c46a' if y<61 else '#a9803a')
    R(x0+(0 if f>0 else 5),39,9,2,'#e9c46a')
# 阳光落在地上（逐像素变亮）
for y in range(92,166 if MODE!='night' else 0):
    for x in range(W):
        l=132+(y-92)*.35;r=192+(y-92)*.75;m=l+(r-l)*.47
        if l<x<r and not m<x<m+3 and not 126<y<129 and (y<150 or (x+y)%2):
            p=px[x,y];px[x,y]=(min(255,p[0]+26),min(255,p[1]+24),min(255,p[2]+10),255)
def shadow(x,y,w,h):
    for j in range(h):
        for i in range(w):
            if ((i+.5-w/2)/(w/2))**2+((j+.5-h/2)/(h/2))**2<=1 and 0<=x+i<W and y+j<Ht:
                p=px[x+i,y+j];px[x+i,y+j]=(int(p[0]*.68),int(p[1]*.62),int(p[2]*.66),255)
def oval(cx,cy,rx,ry,f):
    for y in range(-ry,ry+1):
        for x in range(-rx,rx+1):
            q=(x/(rx+.3))**2+(y/(ry+.3))**2
            if q<=1:
                c=f(q,x,y)
                if c: D(cx+x,cy+y,c)
# 小物件：字符画，每个字母一种颜色
MAG=["...w...|..wgw..|..ggg..|.gGggg.|gGggggg","..r....|.rrr...|rrrrr..|.eke...|.eke...","..g.g..|.rrgrr.|rrwrrrr|.rrrwr.|..rrr..","...y...|...y...|yyyYyyy|.yyyyy.|..y.y..|.y...y.","...g...|g..g.g.|ggGg.g.|..Gggg.|..gg...|.ooooo.",
 "..rrr..|.rwrrr.|rrrrwrr|..eee..|..eee..","...o...|...o...|..ooo..|..o.o..|.ooooo.|.o...o.","....b..|...bb..|..bBb..|.....n.|nnnnnn.|.nnnn..",".y.y.y.|..yyy..|yyYyyyy|..yyy..|.y.y.y.",".k.k.k.|.......|..kkk..|.kkkkk.|..kkk..",
 "ggggggg|rrrrrrr|.rkrkr.|..rrr..|...r...",".hh.hh.|hhwhhhh|.hhhhh.|..hhh..|...h...","..www..|.wwwww.|wwkwkww|.wwoww.|..www..",".......|.bbb..b|bBbbbbb|kbbbbbb|.bbb..b","..ppp..|.pPPPp.|pPrrrPp|Pr...rP|r.....r"]
MC={'w':'#fff6e6','g':'#4f8f4d','G':'#8cc063','r':'#d2483f','e':'#f0dcb4','k':'#33283a','y':'#f2b92e','Y':'#fff0a0','o':'#d9793a','b':'#3f7fb5','B':'#a3d0ee','n':'#7b4a2b','h':'#ee6a86','p':'#8a6ac0','P':'#f2c14a'}
def ball(cx,cy,rx,ry,T,flat=0):
    for y in range(-ry,ry+1):
        for x in range(-rx,rx+1):
            q=(x/(rx+.3))**2+(y/(ry+.3))**2
            if q>1: continue
            l=-(x/rx)*.55-(y/ry)*.8+((x+y)%2)*.10-q*.25;D(cx+x,cy+y,T[0] if l>.52 else T[1] if l>.02 else T[2] if l>-.55 else T[3])
MC.update({'d':'#5a5570','s':'#f4c6a0','m':'#b9a7d8','t':'#8fc9b4','u':'#33588c','q':'#f7b6c6','c':'#cfd6dc','l':'#c98d4f'})
def stamp(m,X,Y,shade=None): # Y 是底边
    m=m.split('|');Y-=len(m)
    for c in((1,0) if shade else (0,)):
        for j,row in enumerate(m):
            for i,k in enumerate(row):
                if k!='.': D(X+i+c,Y+j+c,shade if c else MC[k])
# 冰箱：黑色双门，上面两扇贴满冰箱贴
shadow(2,91,50,11)
R(5,26,42,71,'#15151b');R(6,27,36,69,'#34343f');R(42,27,4,69,'#22222a')
for x0 in(6,24):
    for y0,h in((27,46),(74,21)): R(x0,y0,18,h,'#3a3a46');R(x0,y0,18,1,'#5c5c6c');R(x0,y0,1,h,'#50505e');R(x0+17,y0,1,h,'#24242c')
R(6,73,36,1,'#15151b');R(23,27,2,68,'#15151b');R(8,95,4,2,'#0c0c10');R(37,95,4,2,'#0c0c10')
for i,(m,x,y) in enumerate((("rrr|wrw",8,32),(".y.|yYy",13,32),("bBb|BwB",18,32),("rwr|rrr",8,37),("ggg|gGg",13,37),(".h.|hhh|.h.",18,38),("www|bbw|www",8,43),("yyy|ryr",13,42),("ooo",18,41),("GGG|gGg",8,48),("wwww|wbrw|wwww",12,48),(".Y.|YyY|.r.|.r.|.r.",18,49),("rrr",8,53),("BBB|bbb",13,54),("o.o|ooo",9,59),("ttt",14,59),("ww|kw",18,60),("www",9,65),("yk",15,64),
  ("ggG",26,31),("yry",31,31),("bbb|bwb",36,33),("m.m|mmm",26,37),(".r.|rrr",31,37),("oo|yo",37,38),(".Y.|YyY|.r.|.r.|.r.",26,45),("wwww|wkkw|wqqw|wwww|wwww",31,45),("ww|kw|ww",37,44),("www|wkw|www|wkw|www",27,55),("wwww|qwwq|wwww",32,52),("GG|gG",37,50),("www|kwk|www|kwk|www",33,61),("www|wBw|www",37,57),("gg",28,60))):
    stamp(m,x,y,'#1c1c24')
# 展示柜：白色格子柜。上三层摆满玩偶和收藏，下两层空着放礼物
shadow(50,91,68,10)
R(53,7,64,90,'#8a8175');R(54,8,62,88,'#efe9dc');R(54,8,62,1,'#fffdf5');R(54,8,1,88,'#fffdf5');R(115,9,1,87,'#cdc4b4')
CUB=[(10,(56,19),(77,17),(96,18)),(24,(56,28),(86,28)),(38,(56,19),(77,17),(96,18)),(52,(56,28),(86,28)),(66,(56,28),(86,28))]
for y,*cs in CUB:
    for x,w in cs: R(x,y,w,12,'#c9c0b0');R(x,y,w,2,'#a79d8d');R(x,y,1,12,'#b3a999');R(x,y+12,w,1,'#fffdf5')
for i,x in enumerate((56,76,96)): R(x,81,18,14,'#c3baa9');R(x,81,17,13,'#f6f1e6');R(x+(14 if i<2 else 2),85,1,4,'#4a4550')
T={'sheep':".wwwww.|wwwwwww|ddkkkdd|.kwkwk.|.kkkkk.|..kkk..|.wwwww.",'bear':"h....h.|hhhhhh.|hkhhkh.|hhqqhh.|.hqqh..|hhhhhh.|hhqqhh.",'panda':"k...k|wwwww|kwwkw|wwkww|kkkkk|kwwwk",'dino':".gg.|gGkg|gGGg|gggg|gGGg",'mouse':"ww...ww|wqw.wqw|.wwwww.|.wkwkw.|.wwhww.|..www..|.yrbgo.",'blue':".uu.|ubbu|ukku|.bb.|ubbu|u..u",
 'doll':"C.C|C.C|CCC|sss|ksk|CCC|CCC|C.C",'yb':".lll.|llkll|lwwwl|.lll.|lllll",'cam':"..kk..|cccccc|ckkBkc|ckBkkc|cccccc",'frame':"nnnnn|nBBBn|nBqBn|ngggn|nnnnn",'game':"uyyyyyu|uYrYrYu|uuyyyuu|ubyYybu|uyYYYyu|uyoYoyu|uuyyyuu|yyyyyyy",'dark':".kk.|kddk|kwwk|kkkk|kddk|kkkk|kkkk",'phone':".ddd.|d...d|d...d|k...k|k...k",'card':"www|wbw|wrw|www"}
def toy(n,x,y,c=None):
    m=T[n]
    if c: m=m.replace('C',c)
    stamp(m,x,y,'#9a9080')
toy('sheep',60,17);toy('bear',57,22);toy('panda',69,22);toy('dino',64,22)
toy('mouse',101,19);toy('blue',97,22);toy('blue',109,22);toy('dino',103,22)
R(57,29,26,1,'#e6f4f4')
for i,c in enumerate('hmrktoqb'): R(58+i*3,27,2,2,MC[c]);R(58+i*3,26,1,1,'#fff6e6')
for i,c in enumerate('gyrhwqk'): R(57+i*4,32,3,4,MC[c]);R(57+i*4,31,2,2,'#f4c6a0' if i%2 else '#fff6e6')
toy('yb',87,36)
for i,c in enumerate('hcqmt'): toy('doll',93+i*4,36,c)
toy('game',57,50);toy('dark',69,50);toy('cam',78,50);toy('frame',87,49);toy('phone',97,50);toy('doll',103,50,'q');toy('card',107,50);toy('card',111,50)
# 电视和矮柜
shadow(203,91,62,8)
R(204,72,60,22,'#2a2a32');R(205,73,58,20,'#6f6a72');R(205,73,58,2,'#a8a2a6');R(205,73,58,1,'#d6d0d0');R(233,76,1,16,'#45424c');R(205,92,58,1,'#45424c')
for x in(207,235): R(x,78,24,12,'#625d66');R(x,78,24,1,'#7d7882')
R(208,69,9,3,'#5f8f86');R(208,69,9,1,'#8dbab0');R(221,66,8,6,'#1b1b22');R(222,67,6,4,'#33333f');R(231,71,4,1,'#f0a0b4')
D(212,45,'#33333c');[D(212+(y//5)%2,y,'#33333c') for y in range(45,69)]
R(205,17,42,27,'#101016');R(206,18,40,25,'#1c1c24')
night=MODE=='night'
SC=lambda: [R(207,19,38,23,'#1f5a5c'),R(207,19,38,7,'#174448'),R(207,33,38,9,'#6f8f3f'),R(207,33,38,1,'#a9c25a'),R(226,20,2,13,'#7fc0a8'),R(231,30,14,12,'#3f86a8'),[R(231+i*3,32+i%3*3,2,1,'#a3d0ee') for i in range(4)],[R(208+i*4,28+i%2,2,5,'#b6a24a') for i in range(4)],R(216,28,1,2,'#fff6e6'),R(236,24,1,1,'#fff0a0'),R(211,22,1,1,'#fff0a0'),R(219,21,1,1,'#fff0a0'),R(219,34,3,2,'#e9b43f'),R(219,36,3,3,'#3f7fb5'),D(220,35,'#f4c6a0'),R(219,39,1,2,'#7b4a2b'),R(221,39,1,2,'#7b4a2b')]
SC()
# 大玩偶：站在电视柜上，和电视差不多高。照着主人的实物逐个像素画（照片直接缩小会糊）（照片直接缩小会糊）
DOLL="""
......aaaaaa.........
....abbbbbbbaaa......
...abbbbbbbbbbbaa....
..wabbbbbbbbkbbkbba..
.wwwkbbbbbbbbbbbbbb..
.wkwbbbbbbbkcccckbbw.
.wrwcccccccckkkkcccw.
.wwwcYYcccccccccccww.
.yyyYYyyyyoyyyyyyyyy.
yyyyyyyyyyyooyyyyyyyy
YyyyyyyyyyyyyoyyyyyyY
.oyyyooyyyyyyyyyyooo.
..oosssoooyyyooosoo..
..sSsweeessseeewsSs..
..sSswehesssehewsSs..
..SSsweeessseeewsSS..
...SsseeesSseeessS...
....sppssMMssspps....
.....SsssssssssS.....
......wwnsssnww......
....wwwwwnnnwwwww....
...wwwnwwwwwkknwww...
..nnnwnwwwwwkknwnnn..
..sss.wwwwwwwwW.sss..
..sss.wwwwwwwwW.sss..
..sSs.wwwwwwwWW.sSs..
...p..yyyyyyyyo..p...
......yYyyooyyo......
......yyyo.oyyo......
......ykyk.kwkw......
......yyyy.wwwW......
.....nnnnn.nnnnn.....
""".split()
DC={'a':'#e8841f','b':'#f6a02c','c':'#f9b53a','Y':'#ffe890','y':'#fbcb48','o':'#d8952a','w':'#fffdf8','W':'#d3ccd0','k':'#33283a','r':'#d2483f','s':'#fcd9c2','S':'#e9ae92','p':'#f49a8c','M':'#b5624f','e':'#2c3644','h':'#ffffff','n':'#3b4252'}
on=lambda x,y:0<=y<len(DOLL) and 0<=x<21 and DOLL[y][x]!='.'
for x in range(5,20): D(240+x,73,'#7d7882')
bare=im.copy() # 玩偶单独存一张，网页里可以晃它
for y in range(-1,len(DOLL)):
    for x in range(-1,22):
        if on(x,y): D(241+x,41+y,DC[DOLL[y][x]])
        elif any(on(x+a,y+b) for a,b in((1,0),(-1,0),(0,1),(0,-1))): D(241+x,41+y,'#5a3820')
# 地毯
shadow(94,132,140,39)
def rug(q,x,y):
    if q>.93: return '#6e2f36'
    if q>.8: return '#e8c987' if (x+y)%6<3 else '#c98d4f'
    if q>.72: return '#6e2f36'
    if q>.42: return '#d9826a' if (abs(x)//4+abs(y)//2)%2 and (x%4<2) else '#b34d4c'
    if q>.36: return '#e8c987'
    return '#8f3b42' if (x//3+y//2)%3 else '#a84a4c'
oval(163,149,66,17,rug)
# 猫窝：编织篮
shadow(14,143,72,22)
def basket(q,x,y):
    if q>.9: return '#5d3519'
    k=(x//4+(y//2)%2)%2; return ('#c8914c' if k else '#a8713a') if y<8 else ('#a8713a' if k else '#875529')
oval(50,146,33,13,basket)
oval(50,141,28,8,lambda q,x,y:'#6b3f20' if q>.88 else '#f1e6cb' if y<3 and (x+y)%7 else '#d9c8a2')
# 猫爬架
R(272,86,44,8,'#4d2c1a');R(273,86,42,6,'#8f5a33');R(273,86,42,1,'#c08a55');shadow(268,91,54,7)
for y in range(36,86):
    for x in range(290,299): D(x,y,('#e3c88f' if x<293 else '#cdaa6b' if x<297 else '#a07c45') if y%3 else '#8d6a38')
for y0,x0,w in((30,272,46),(58,291,27)):
    R(x0,y0,w,8,'#5b2f3c');R(x0+1,y0,w-2,6,'#b8667a');R(x0+1,y0,w-2,2,'#dc93a0');[D(x,y0+4,'#9c5064') for x in range(x0+2,x0+w-2,3)]
R(312,66,1,9,'#8d6a38');R(311,75,3,3,'#d9a94a')
# 盆栽
def leaf(x,y,dx,dy,n,c):
    for i in range(n):
        X=x+dx*i;Y=y+dy*i+(i*i)*.035;w=2 if 1<i<n-2 else 1;R(int(X),int(Y),w+1,w,c[0]);D(int(X),int(Y),c[1])
for dx,dy,n in((-1,-.7,13),(1,-.7,13),(-.6,-1.1,17),(.6,-1.1,17),(-.2,-1.3,19),(.25,-1.35,17),(-.9,-.3,10),(.9,-.3,10)): leaf(188,78,dx,dy,n,random.choice([('#3f7a45','#7fb865'),('#4f8f4d','#9ccc74'),('#35683d','#6aa45a')]))
shadow(177,93,25,6);R(179,77,20,4,'#6e3524');R(180,77,18,3,'#d97e52');R(180,77,18,1,'#f0a272')
for i in range(15): w=16-i//4*1;R(189-w//2,81+i,w,1,'#c06a45');R(189-w//2,81+i,3,1,'#dd8b60');R(189+w//2-3,81+i,3,1,'#934a30')
# 食盆、毛线球
shadow(211,104,23,8);R(214,100,17,7,'#33506f');R(215,100,15,5,'#5b86b5');R(215,100,15,1,'#a3c4e0');

# 傍晚偏橙，夜里偏蓝；夜里冰箱上的小灯照亮一圈
win=lambda x,y:135<=x<187 and 16<=y<54
K={'day':(1,1,1),'dusk':(1.0,.84,.74),'night':(.42,.45,.68)}[MODE]
def tint(x,y,p):
    q=((x-26)/112)**2+((y-20)/98)**2;g=max(0,1-q) if MODE=='night' and LAMP else 0;g=round(g*5+((x+y)%2)*.45)/5 if g else 0
    return tuple(min(255,int(p[i]*(K[i]+(1.02,.86,.5)[i]*.72*g))) for i in range(3))+(255,)
bp=bare.load()
if MODE!='day':
    for y in range(Ht):
        for x in range(W):
            p=px[x,y]
            if win(x,y) and MODE=='night' and y<40 and p[2]>p[1]: continue
            if win(x,y) and MODE=='dusk' and y<44: continue
            px[x,y]=tint(x,y,p)
doll=Image.new('RGBA',(25,36));dp=doll.load() # 左上角在房间的 (239,39)
for y in range(-1,len(DOLL)):
    for x in range(-1,22):
        if on(x,y) or any(on(x+a,y+b) for a,b in((1,0),(-1,0),(0,1),(0,-1))):
            X,Y=241+x,41+y;dp[X-239,Y-39]=px[X,Y];px[X,Y]=tint(X,Y,bp[X,Y])
if MODE=='night': SC()
if MODE=='night' and LAMP:
    R(20,18,12,1,'#fff6c8');R(21,14,10,4,'#ffe08a');R(23,11,6,3,'#ffd060');R(25,19,2,7,'#8d5a30');R(22,26,8,1,'#6b3f24')
else:
    R(21,14,10,5,'#c98d4f');R(23,11,6,3,'#d9a466');R(25,19,2,7,'#8d5a30');R(22,26,8,1,'#6b3f24')
import os
o=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','web','art');os.makedirs(o,exist_ok=True)
im.convert('RGB').quantize(255,dither=0).save(os.path.join(o,f'room-{NAME}.png'),optimize=True)
doll.save(os.path.join(o,f'doll-{NAME}.png'),optimize=True)
