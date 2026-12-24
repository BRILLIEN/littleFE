"""像素风小屋的背景：python3 tools/room.py，生成 web/art/ 里的白天、傍晚、夜里三张。需要 Pillow"""
import math,random,sys
from PIL import Image,ImageDraw
MODE=sys.argv[1] if len(sys.argv)>1 else "";random.seed(4)
if not MODE:
    import subprocess
    for m in("day","dusk","night"): subprocess.check_call([sys.executable,__file__,m])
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
# 书架
R(17,20,60,76,'#4d2c1a');R(18,21,58,74,'#8f5a33');R(18,21,58,2,'#c08a55');R(21,25,52,66,'#5f3820')
for sy in(43,64,86):
    R(21,sy,52,3,'#a86c3f');R(21,sy,52,1,'#d29a5c');R(21,sy+3,52,1,'#432515')
    x=22
    while x<70:
        if random.random()<.16: x+=random.randrange(4,9);continue
        w=random.choice([3,3,4,5]);h=random.randrange(10,15);c=random.choice([('#a63f3a','#d56b5c'),('#4c6f9a','#7ba0c4'),('#5c8a4e','#8cb86c'),('#c98d2f','#edc05a'),('#7a4f8a','#a67bb5'),('#d8c49a','#f3e6c4')])
        if x+w>72: break
        R(x,sy-h,w,h,c[0]);R(x,sy-h,1,h,c[1]);R(x,sy-h+3,w,1,'#e9c46a');x+=w
R(24,11,9,9,'#4c6f9a');R(25,10,7,1,'#7ba0c4');R(25,12,2,5,'#7ba0c4');R(23,19,11,1,'#33506f')
for x,y in((27,7),(29,5),(31,7),(25,6),(29,8)): D(x,y,'#e98aa0');D(x+1,y,'#f7b6c2');D(x,y+1,'#5c8a4e')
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
R(262,86,44,8,'#4d2c1a');R(263,86,42,6,'#8f5a33');R(263,86,42,1,'#c08a55');shadow(258,91,54,7)
for y in range(36,86):
    for x in range(280,289): D(x,y,('#e3c88f' if x<283 else '#cdaa6b' if x<287 else '#a07c45') if y%3 else '#8d6a38')
for y0,x0,w in((30,262,46),(58,284,28)):
    R(x0,y0,w,8,'#5b2f3c');R(x0+1,y0,w-2,6,'#b8667a');R(x0+1,y0,w-2,2,'#dc93a0');[D(x,y0+4,'#9c5064') for x in range(x0+2,x0+w-2,3)]
R(304,66,1,9,'#8d6a38');R(303,75,3,3,'#d9a94a')
# 盆栽
def leaf(x,y,dx,dy,n,c):
    for i in range(n):
        X=x+dx*i;Y=y+dy*i+(i*i)*.035;w=2 if 1<i<n-2 else 1;R(int(X),int(Y),w+1,w,c[0]);D(int(X),int(Y),c[1])
for dx,dy,n in((-1,-.7,13),(1,-.7,13),(-.6,-1.1,17),(.6,-1.1,17),(-.2,-1.3,19),(.25,-1.35,17),(-.9,-.3,10),(.9,-.3,10)): leaf(230,78,dx,dy,n,random.choice([('#3f7a45','#7fb865'),('#4f8f4d','#9ccc74'),('#35683d','#6aa45a')]))
shadow(219,93,25,6);R(221,77,20,4,'#6e3524');R(222,77,18,3,'#d97e52');R(222,77,18,1,'#f0a272')
for i in range(15): w=16-i//4*1;R(231-w//2,81+i,w,1,'#c06a45');R(231-w//2,81+i,3,1,'#dd8b60');R(231+w//2-3,81+i,3,1,'#934a30')
# 礼物架：两层，空着，礼物由网页画上去
for y in(30,48): R(208,y,50,3,'#a86c3f');R(208,y,50,1,'#d9a466');R(208,y+3,50,1,'#5a3320');R(212,y+4,2,3,'#6b3f24');R(252,y+4,2,3,'#6b3f24')
# 画框、食盆、毛线球
R(88,20,26,22,'#5a3320');R(89,21,24,20,'#c9963f');R(91,23,20,16,'#f1e2bd');R(91,33,20,6,'#8cb86c');R(97,27,8,8,'#26232e');D(97,26,'#26232e');D(104,26,'#26232e');D(99,30,'#a9dc7c');D(102,30,'#a9dc7c')
shadow(92,104,23,8);R(95,100,17,7,'#33506f');R(96,100,15,5,'#5b86b5');R(96,100,15,1,'#a3c4e0');R(98,99,11,2,'#8a5a35');[D(x,98,'#b07c4a') for x in(99,102,105,107)]
shadow(236,164,14,5);oval(243,162,5,5,lambda q,x,y:'#6b4a7d' if q>.85 else '#c09ad0' if (x+y)%4==0 or y<-3 else '#9a74ae')
[D(248+i,166+(i%4>1),'#9a74ae') for i in range(14)]

# 傍晚偏橙，夜里偏蓝；夜里书架上的小灯照亮一圈
win=lambda x,y:135<=x<187 and 16<=y<54
if MODE!='day':
    k=(1.0,.84,.74) if MODE=='dusk' else (.42,.45,.68)
    for y in range(Ht):
        for x in range(W):
            p=px[x,y];q=((x-62)/92)**2+((y-14)/98)**2;g=max(0,1-q) if MODE=='night' else 0;g=round(g*5+((x+y)%2)*.45)/5 if g else 0
            if win(x,y) and MODE=='night' and y<40 and p[2]>p[1]: continue
            if win(x,y) and MODE=='dusk' and y<44: continue
            px[x,y]=tuple(min(255,int(p[i]*(k[i]+(1.02,.86,.5)[i]*.72*g))) for i in range(3))+(255,)
if MODE=='night':
    R(56,11,12,1,'#fff6c8');R(57,7,10,4,'#ffe08a');R(59,4,6,3,'#ffd060');R(61,12,2,7,'#8d5a30');R(58,19,8,1,'#6b3f24')
else:
    R(57,7,10,5,'#c98d4f');R(59,4,6,3,'#d9a466');R(61,12,2,7,'#8d5a30');R(58,19,8,1,'#6b3f24')
import os
o=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','web','art');os.makedirs(o,exist_ok=True)
im.convert('RGB').quantize(128,dither=0).save(os.path.join(o,f'room-{MODE}.png'),optimize=True)
