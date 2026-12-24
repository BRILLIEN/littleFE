"""小镇商店街：python3 tools/street.py，生成 web/art/street-{far,mid,near}.png、四家店的店内 shop-<n>.png、商品 items.png 和摆进小屋的 big-*.png。需要 Pillow
街宽 480，画面宽 320；far 左右无缝相接。猫走在 y=150 附近。光从左上来，轮廓用起伏的线，不用整块的圆和方。"""
import math,random,sys,os
from PIL import Image
from pix import C,limb,poly,spl
import pix
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','web','art')
H=lambda c:tuple(int(c[i:i+2],16) for i in(1,3,5))+(255,)
BAY=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]
def dith(x,y): return (BAY[y%4][x%4]+.5)/16
class L:
    def __init__(s,w): s.w=w;s.im=Image.new('RGBA',(w,180));s.p=s.im.load()
    def D(s,x,y,c):
        x=int(math.floor(x));y=int(math.floor(y))
        if 0<=y<180 and c: s.p[x%s.w,y]=H(c)
    def R(s,x,y,w,h,c):
        for j in range(int(h)):
            for i in range(int(w)): s.D(x+i,y+j,c)
    def save(s,n): s.im.quantize(64,method=Image.Quantize.FASTOCTREE,dither=0).save(os.path.join(OUT,n+'.png'),optimize=True)
def wave(w,seed,amps):
    r=random.Random(seed);ph=[(k,a,r.random()*7) for k,a in amps]
    return lambda x:sum(a*math.sin(2*math.pi*k*x/w+p) for k,a,p in ph)
def sky(l,cs,to):
    n=len(cs)-1
    for y in range(to):
        for x in range(l.w):
            q=y/to*n;i=min(n-1,int(q));l.D(x,y,cs[i+1] if q-i>dith(x,y) else cs[i])
def cloud(l,cx,cy,w,cs,r):
    lumps=[(cx+(i/(w//7)-.5)*w,cy-r.random()*5-5*math.sin(math.pi*i/(w//7)),4+r.random()*3+3*math.sin(math.pi*i/(w//7))) for i in range(w//7+1)]
    for x in range(int(cx-w),int(cx+w)):
        for y in range(cy-22,cy+1):
            b=max((1-math.hypot(x-a,(y-e)*1.15)/q,-(y-e)/q-(x-a)/q*.4) for a,e,q in lumps)
            if b[0]>0: l.D(x,y,cs[0] if b[1]>.15 else cs[1] if b[1]>-.45 else cs[2])
def hill(l,f,cs,bottom,tex=0,r=random):
    """cs: 亮边、正面、暗部"""
    for x in range(l.w):
        t=int(f(x));up=f(x+2)-f(x-2)
        for y in range(t,bottom):
            k=(y-t)/14+(.25 if up>0 else -.2)
            l.D(x,y,cs[0] if y==t or y<t+2 and up<0 else cs[2] if k>dith(x,y)+.35 else cs[1])
    for _ in range(tex):
        x=r.randrange(l.w);y=f(x)+4+r.random()*26
        if y<bottom-2: [l.D(x+i,y-(i==1),cs[0] if r.random()<.5 else cs[2]) for i in range(3)]
def bush(l,cx,cy,rx,ry,cs,r,n=None,extra=None):
    """一簇簇叶子堆成的树冠。cs 从亮到暗 4 色，最后一色勾底边；extra 是花或果子的颜色"""
    n=n or int(rx*ry/11)+5;lumps=[]
    for i in range(n):
        a=r.random()*2*math.pi;q=math.sqrt(r.random())*.8
        lumps.append((cx+math.cos(a)*q*rx,cy+math.sin(a)*q*ry,(.3+r.random()*.16)*min(rx,ry)+1.6))
    lumps.sort(key=lambda b:b[1]+r.random()*4)
    mask={}
    for a,b,q in lumps:
        ph=r.random()*7
        for y in range(int(b-q-2),int(b+q+3)):
            for x in range(int(a-q-2),int(a+q+3)):
                an=math.atan2(y-b,x-a);e=q*(1+.13*math.sin(an*5+ph)+.09*math.sin(an*9+ph*2));dd=math.hypot(x-a,y-b)
                if dd>e: continue
                li=(-(x-a)*.55-(y-b)*.85)/q+(-(x-cx)/rx*.35-(y-cy)/ry*.65)+(r.random()-.5)*.45
                mask[x,y]=0 if li>.95 else 1 if li>.2 else 2 if li>-.75 else 3
    for (x,y),k in mask.items():
        if (x,y+1) not in mask or (x+1,y) not in mask and k>0: k=3
        l.D(x,y,cs[k])
    if extra:
        ks=[p for p,k in mask.items() if k in(1,2)]
        for _ in range(len(ks)//45):
            x,y=r.choice(ks);l.D(x,y,extra[0]);l.D(x+1,y,extra[0]);l.D(x,y+1,extra[1]);l.D(x+1,y-1,extra[-1])
BARK=('#a8794a','#7d5230','#54341f')
def trunk(l,x,y0,y1,w,r,cs=BARK,lean=0):
    ph=r.random()*7
    for y in range(int(y0),int(y1)):
        u=(y-y0)/(y1-y0);ww=w*(.7+.3*u)+(4*(u-.86)/.14 if u>.86 else 0);c=x+lean*(1-u)+math.sin(u*4+ph)*1.1
        for i in range(int(-ww/2-.5),int(ww/2+1)):
            q=i/ww*2;l.D(c+i,y,cs[0] if q<-.45 else cs[2] if q>.35 or (y*3+int(i)*5)%13==0 else cs[1])
def tree(l,x,by,h,rx,ry,cs,r,extra=None,w=6):
    trunk(l,x,by-h,by,w,r)
    for s in(-1,1):
        for i in range(8): l.D(x+s*i*.9,by-h*.55-i,BARK[1]);l.D(x+s*i*.9,by-h*.55-i+1,BARK[2])
    bush(l,x,by-h-ry*.35,rx,ry,cs,r,extra=extra)
def pine(l,x,by,h,w,cs,r):
    trunk(l,x,by-h*.3,by,max(3,w//7),r)
    tiers=max(4,h//11);top=by-h
    for t in range(tiers):
        y0=top+t*h*.86/tiers-3;y1=top+(t+1)*h*.86/tiers+4;w1=w*(.24+.76*(t+1)/tiers)/2
        L0=[r.random()*2.6 for _ in range(60)]
        for y in range(int(y0),int(y1)):
            u=max(0,(y-y0)/(y1-y0));e=w1*(u**1.25)+.6
            for i in range(int(-e-1),int(e+2)):
                droop=abs(i)/(w1+1);cut=L0[(i+30)%60]
                if y>y1-cut-(1-droop)*2.5+1 or abs(i)>e: continue
                q=i/(w1+1)*.75+(u-.35)*1.05+(r.random()-.5)*.4
                l.D(x+i,y,cs[0] if q<-.55 else cs[1] if q<-.05 else cs[2] if q<.55 else cs[3])
def palm(l,x,by,h,lean,r):
    pts=[]
    for y in range(h):
        u=y/h;c=x+lean*u*u;w=2.6-u*1.1;pts.append((c,by-y))
        for i in range(int(-w),int(w)+1): l.D(c+i,by-y,'#c99a60' if i<-w*.3 else '#7b5230' if i>w*.4 or y%5==0 else '#a87a48')
    cx,cy=pts[-1]
    for a,ln,dr in((-2.9,27,17),(-2.45,24,8),(-1.95,18,5),(-1.2,18,5),(-.7,24,8),(-.25,27,17),(-3.35,19,16),(.2,19,16)):
        for i in range(ln*2):
            u=i/(ln*2);fx=cx+math.cos(a)*ln*u;fy=cy+math.sin(a)*ln*u*.8+dr*u*u
            lf=5.2*math.sin(math.pi*min(1,u*.88+.12))
            for j in range(int(lf)+1): l.D(fx-(.5 if math.cos(a)>0 else -.5)*j,fy+j,'#9ccf62' if j<1 else '#5fa548' if j<3 and i%3 else '#357a3c')
    for i,j in((-2,1),(1,2),(3,0)): l.R(cx+i,cy+j,3,3,'#8a5a35');l.D(cx+i,cy+j,'#b98550')
def tuft(l,x,y,cs,r,n=5):
    for i in range(n):
        h=r.randrange(2,6);d=(i-n/2)*.35
        for j in range(h): l.D(x+i+d*j*.6,y-j,cs[0] if j>h-2 else cs[1] if j else cs[2])
def flower(l,x,y,c,r): l.D(x,y+1,'#4f8f4d');l.D(x,y+2,'#3c7442');[l.D(x+a,y+b,c) for a,b in((-1,0),(1,0),(0,-1),(0,1))];l.D(x,y,'#ffe08a')
def house(l,x,by,w,h,wall,roof,r,shop=None):
    """略歪的屋檐、一排排瓦、抹灰墙"""
    y0=by-h
    for j in range(h):
        for i in range(w): l.D(x+i,y0+j,wall[2] if i>w-4 or j<4 else wall[0] if i<2 else wall[1])
    for _ in range(w*h//60):
        a=x+r.randrange(3,w-6);b=y0+r.randrange(6,h-4);[l.D(a+i,b,wall[2]) for i in range(r.randrange(2,4))]
    for i in range(0,w,5): l.R(x+i,by-5+(i//5)%2,5,5,'#8d8f98' if i%2 else '#a3a5ad');l.D(x+i,by-4,'#6d6f79')
    rh=int(h*.62)+6
    for j in range(rh):
        u=j/rh;sag=math.sin(u*math.pi)*2.2;e=(1-u)*w*.28+sag
        for i in range(int(-5+e),int(w+5-e)):
            top=u==0;row=j%5;col=(i+(j//5%2)*3)%6
            c=roof[3] if row==4 or col==0 and row>1 else roof[0] if row==0 or i<e else roof[1] if (i*7+j//5*13)%11>3 else roof[2]
            y=y0-rh+j+3
            if j==0: y+=(i%9==0)
            l.D(x+i,y,c)
    [l.D(x+i,y0+3+(i%6 in(0,1)),roof[3]) for i in range(-5,w+5)]
    cx=x+w*.68;l.R(cx,y0-rh-5,7,11,'#a35a48');l.R(cx-1,y0-rh-6,9,2,'#c97a62');[l.D(cx+(i*3+j)%7,y0-rh-3+j,'#7d3f36') for i in range(2) for j in range(0,9,2)]
    def win(a,b):
        l.R(a-1,b-1,12,13,'#6b4226');l.R(a,b,10,11,'#8fd0e8');l.R(a,b,10,4,'#c4ecf5');l.R(a+4,b,2,11,'#e9d3a6');l.R(a,b+5,10,1,'#e9d3a6');l.D(a+1,b+7,'#ffffff');l.D(a+2,b+8,'#ffffff')
        l.R(a-2,b+12,14,3,'#8a5531');[flower(l,a+i,b+10,r.choice(('#e2566f','#ffd34d','#f7f3ff')),r) for i in(0,4,8)]
    dx=x+w//2-6 if w<50 else x+8
    for j in range(23):
        for i in range(13):
            if j<3 and (i<3-j or i>9+j): continue
            l.D(dx+i,by-23+j,'#5a3320' if i in(0,12) or j<1 else '#9a5a34' if i%4 else '#7b4426')
    l.D(dx+10,by-11,'#ffd34d');l.R(dx-2,by-1,17,2,'#b9bbc2')
    if w>=50: win(x+w-22,by-25)
    if h>44: win(x+w//2-5 if w<50 else x+10,y0+5);w>=50 and win(x+w-22,y0+5)
    if shop:
        for i in range(-3,w+3): [l.D(x+i,by-31+j,shop[(i+3)//5%2]) for j in range(6+(1 if (i+3)%5 in(1,2,3) else 0))];l.D(x+i,by-32,'#6b4226')
def lamp(l,x,by):
    l.R(x,by-34,2,34,'#3b3f4c');l.D(x,by-20,'#6d7484');l.R(x-1,by-3,4,3,'#2b2e39');l.R(x-3,by-43,8,9,'#3b3f4c');l.R(x-2,by-42,6,7,'#ffe08a');l.R(x-1,by-41,2,3,'#fff6c8');l.R(x-2,by-45,6,2,'#3b3f4c')
def fence(l,x,by,w,cs=('#e9d3a6','#c9a36f','#8a5f38')):
    for i in range(w):
        for j in(6,12): l.D(x+i,by-j,cs[1]);l.D(x+i,by-j+1,cs[2])
    for i in range(0,w,8):
        for j in range(15): [l.D(x+i+k,by-j,cs[0] if k==0 else cs[1] if k==1 else cs[2]) for k in range(3)]
        l.D(x+i+1,by-15,cs[0])
def bench(l,x,by):
    for j in(10,13,7): l.R(x,by-j,30,2,'#b9793f');l.R(x,by-j+1,30,1,'#82502a')
    for a in(2,26): l.R(x+a,by-14,2,14,'#4a4d59')
    l.R(x-1,by-6,32,2,'#c58849')
def rock(l,cx,by,w,h,cs,r):
    f=wave(97,r.random(),((3,1.2),(5,1.1),(9,.8)))
    for i in range(-w//2,w//2+1):
        q=1-(abs(i)/(w/2))**2.4;t=by-h*q+f(i+50)*(q>.1)
        for y in range(int(t),by):
            k=(i/w*1.5)+(y-t)/h*.9+(r.random()-.5)*.25
            l.D(cx+i,y,cs[0] if k<-.25 or y==int(t) and i<w*.2 else cs[1] if k<.45 else cs[2])
def path(l,r,top,grass,dirt,lip,stones=26,flowers=()):
    """脚下：参差的草边、土路、前景草"""
    a=wave(320,r.random(),((3,1.5),(7,1.1),(17,.8)));b=wave(320,r.random(),((2,2),(5,1.5),(13,1)))
    for x in range(320):
        t0=int(top+a(x)*.6);t1=int(124+a(x));t2=int(165+b(x))
        for y in range(t0,180):
            if y<t1 or y>=t2:
                k=r.random();c=grass[0] if y in(t0,t2) else grass[2] if y in(t1-1,) or k<.07 else grass[0] if k>.95 else grass[1]
            else:
                k=r.random();c=dirt[2] if y<t1+2 or k<.03 else dirt[0] if k>.96 or y==t2-1 else dirt[1]
            l.D(x,y,c)
        if r.random()<.4: [l.D(x,t1+j,grass[1 if j<1 else 2]) for j in range(r.randrange(1,4))]
    for _ in range(stones):
        x=r.randrange(320);y=r.randrange(131,161);w=r.randrange(2,6);[l.D(x+i,y,dirt[0]) for i in range(w)];[l.D(x+i,y+1,lip) for i in range(w)];w>3 and [l.D(x+i+1,y-1,dirt[0]) for i in range(w-2)]
    for _ in range(26): tuft(l,r.randrange(320),r.randrange(top+6,122),grass,r,4)
    for _ in range(34): tuft(l,r.randrange(320),r.randrange(170,181),grass,r,5)
    for _ in range(18 if flowers else 0): flower(l,r.randrange(320),r.choice((r.randrange(top+5,122),r.randrange(168,177))),r.choice(flowers),r)
GR=('#b4d96f','#84ba55','#5c9455');LEAF=('#c3e07a','#86bd55','#4f9250','#2f6a45')
GR=('#b4d96f','#84ba55','#5c9455');LEAF=('#c3e07a','#86bd55','#4f9250','#2f6a45')
DAY=('#6fb8e0','#93d3ea','#c4ecea','#eaf5d8');CL=('#ffffff','#e6f2f6','#bcd9e8')
W1=('#fff1d2','#efdcb4','#cfb68a');W2=('#e8f0ea','#cfe0dc','#a3bdbd');W3=('#f7d9c4','#eabfa6','#c5937c');W4=('#efe6f4','#d8cbe4','#ab9abf')
SHOPS=[(34,W3,('#f0a06a','#d97b45','#c66836','#96482a'),('#fff6dc','#d9584f')),(144,W2,('#8fa8d0','#6a86b8','#5c76a6','#435a86'),('#fff6dc','#4aa39a')),
 (254,W1,('#9cc27a','#6f9f58','#5f8d4b','#446a38'),('#fff6dc','#c98a3c')),(364,W4,('#b99adb','#9274bd','#8163ab','#5f4585'),('#fff6dc','#d9709a'))]
def street():
    r=random.Random(40);f,m,g=L(320),L(480),L(480)
    sky(f,DAY,120);[cloud(f,i*80+r.randrange(50),r.randrange(14,46),r.randrange(30,62),CL,r) for i in range(4)];hill(f,lambda x,w=wave(320,1,((2,7),(5,3),(9,1.5))):76+w(x),('#a9d08a','#8dbd7c','#76a874'),125,50,r)
    for x in range(4,320,40): # 远处的屋顶
        y=90+r.randrange(6);w=r.randrange(16,24);c=r.choice((('#d98a72','#b9604f'),('#8aa0c4','#667ba3'),('#d9a860','#b07c40')))
        f.R(x,y,w,26,'#e8dcc0');f.R(x+w-4,y,4,26,'#cdbd9d');[f.R(x-2+j*.6,y-j,w+4-j*1.2,1,c[j%3==0]) for j in range(11)];f.R(x+5,y+5,3,4,'#7a94a8');f.R(x+12,y+5,3,4,'#7a94a8')
    hill(f,lambda x,w=wave(320,2,((3,2),(8,1.5))):106+w(x),GR,125,30,r)
    for x,wall,roof,awn in SHOPS: house(m,x,113,66,44,wall,roof,r,awn)
    for x,h,c in((14,34,LEAF),(122,30,('#ffd9e4','#f7a8c0','#dd7a9c','#a84f78')),(343,32,('#ffd98a','#f0a850','#cc7038','#8f4a35')),(456,36,LEAF)): tree(m,x,114,h,16,15,c,r)
    lamp(m,110,115);lamp(m,238,115);lamp(m,440,115);bush(m,230,109,9,6,LEAF,r,extra=('#e2566f','#a83a4a'));bush(m,332,110,8,5,LEAF,r)
    for x,_,_,_ in SHOPS: # 招牌的木板，图标在网页里画
        for j in range(17):
            for i in range(25): m.D(x+31+i,65+j,'#5a3320' if i in(0,24) or j in(0,16) else '#e0b078' if j==1 else '#c58849' if (j*5+i//7)%6 else '#b0743c')
    a=wave(480,3,((3,1),(11,.8)))
    for x in range(480):
        for y in range(int(110+a(x)),124): g.D(x,y,GR[0] if y<int(111+a(x)) or r.random()>.95 else GR[2] if r.random()<.08 else GR[1])
    pts=[]
    for k in range(9): # 越近的石头越大
        y=126+k*6.2+k*k*.12;w=11+k*.7;cn=round(480/w)
        for i in range(cn): pts.append(((i+(k%2)*.5+(r.random()-.5)*.45)*480/cn,y+(r.random()-.5)*2.6,w,r.choice((('#e6d0ac','#d2b88f','#b89a70'),('#dcc6a4','#c9ae86','#ab8e68'),('#d8cab8','#c0ae9a','#a08e7c'),('#e2c8a0','#cba97a','#ab8a5e')))))
    for y in range(123,180):
        for x in range(480):
            q=sorted((math.hypot(((x-a+240)%480-240)/w*11,(y-b)*1.75),i) for i,(a,b,w,_) in enumerate(pts) if abs(y-b)<13 and abs((x-a+240)%480-240)<24)
            (d0,i),(d1,_)=q[0],q[1];a,b,w,c=pts[i];dx=(x-a+240)%480-240
            g.D(x,y,'#96805f' if d1-d0<1.7 else c[0] if dx*.4+(y-b)<-1.9 else c[2] if dx*.35+(y-b)>1.9 else c[1] if r.random()>.03 else c[2])
    for _ in range(22): tuft(g,r.randrange(480),r.randrange(114,123),GR,r,4)
    for _ in range(12): flower(g,r.randrange(480),r.randrange(112,119),r.choice(('#e2566f','#ffd34d','#f7f3ff')),r)
    for a,l in(('far',f),('mid',m),('near',g)): l.save('street-'+a)
def inside(n):
    """店里：右边一排货架，左边是柜台"""
    r=random.Random(7+n);l=L(320);A,B,D,E=((('#f7c9a0','#efb98c','#b5613f','#fff1d2')),(('#bfe0dc','#aed3cf','#3f8f8a','#f3fbf4')),(('#dfe3b8','#d2d8a6','#6b8a45','#fbf8e0')),(('#ecd3e6','#e2c4dc','#9a5f96','#fff4fb')))[n]
    for y in range(180):
        for x in range(320): l.D(x,y,A if x//10%2 else B)
    for y in range(8,84,14):
        for x in range(5+(y//14%2)*10,320,20): l.D(x,y,E);l.D(x+1,y,E);l.D(x,y+1,D);l.D(x-1,y,E);l.D(x,y-1,E)
    l.R(0,0,320,6,D);l.R(0,6,320,1,'#5a3320');l.R(0,92,320,28,'#9a6238');l.R(0,92,320,2,'#c08a55')
    for x in range(0,320,20): l.R(x+2,98,16,16,'#8a5531');l.R(x+3,113,15,1,'#b57e4b');l.R(x+2,98,16,1,'#6b3f24')
    for k,y in enumerate(range(120,180,10)):
        x=-r.randrange(40)
        while x<320:
            w=min(r.randrange(38,66),320-x);c=r.choice(('#b9793f','#c08146','#b27239','#c58849'))
            for i in range(max(0,-x),w): [l.D(x+i,y+j,'#d29a5c' if j==0 else '#82502a' if j==9 or i==0 else c) for j in range(10)]
            for _ in range(4): a=x+r.randrange(3,30);z=y+r.randrange(3,8);[l.D(a+i,z,'#a4672f') for i in range(r.randrange(3,9)) if 0<=a+i<320]
            x+=w
    # 货架
    X=122;l.R(X-3,22,186,92,'#5a3320');l.R(X-2,23,184,90,'#a86c3f');l.R(X,25,180,84,'#7b4a2b');l.R(X-2,23,184,1,'#d29a5c')
    for y,h in((25,24),(53,38),(95,14)): l.R(X,y,180,h,'#6b3f24' if y!=53 else '#8a5a38');l.R(X,y,180,3,'#4d2c1a');l.R(X-2,y+h,184,4,'#c08146');l.R(X-2,y+h,184,1,'#e0b078');l.R(X-2,y+h+3,184,1,'#5a3320')
    for i in range(1,4): l.R(X+i*45-1,53,2,38,'#5a3320')
    pal=('#d9584f','#f2b93c','#4aa39a','#6a86b8','#f7a8c0','#8cc063','#fff1d2')
    x=X+4
    while x<X+170: # 上层摆满瓶瓶罐罐，下层是纸箱和篮子
        w=r.randrange(7,13);h=r.randrange(9,19);c=r.choice(pal);k=r.randrange(3)
        if k==0: bush(l,x+w//2,48-h//2,w/2,h/2,(c,c,'#c9a36f','#8a5f38'),r)
        for j in range(h):
            e=1 if j in(0,h-1) else 0
            if k: [l.D(x+i,49-h+j,'#fff6dc' if i==e+1 and j>1 else '#5a3320' if j==h//3 and k==2 else c if i<w*.7 else pix.H and '#8a5f58') for i in range(e,w-e)]
        x+=w+r.randrange(2,5)
    for i in range(5):
        x=X+5+i*36;w=28;[l.R(x,98,w,11,'#c98a52'),l.R(x,98,w,2,'#e0b078'),l.R(x+w-5,100,5,9,'#a0642f')];[l.D(x+a,103+a%2,'#a0642f') for a in range(2,w-6,2)]
    # 柜台
    for j in range(32):
        for i in range(94): l.D(12+i,96+j,'#e0b078' if j<2 else '#c08146' if j<5 else '#5a3320' if j==5 or j==31 or i in(0,93) else '#8a5531' if i%16==0 else '#a86c3f' if (j*3+i//16)%9 else '#9a6238')
    l.R(8,94,102,4,'#c58849');l.R(8,94,102,1,'#f0c890');l.R(8,97,102,1,'#6b3f24')
    # 挂灯和门口的地垫
    for x in(60,212): l.R(x,7,1,9,'#5a3320');[l.R(x-1-j,16+j,3+j*2,1,'#ffe08a' if j>4 else D) for j in range(7)]
    for j in range(12): w=26-abs(j-5)//2;[l.D(50-w+i,164+j,D if j in(1,10) or i in(1,w*2-2) else E if (i+j)%7==0 else A) for i in range(w*2)]
    l.save(f'shop-{n}')
K='#33262f'
def icons():
    O=Image.new('RGBA',(16*20,20))
    def put(i,c): O.paste(c.img().crop((0,0,20,20)),(i*20,0))
    c=C();c.lay(poly([(15,7),(19,4),(18.4,10),(19,16),(15,12.6)]),('#f0b86a','#d08a3c','#9a5a28'),lo=1);c.lay(poly(spl([(1.5,10),(6,5.6),(12,6.4),(16,10),(12,13.8),(6,14.4)])),('#ffd894','#e9a04c','#b8682c'));c.d(4,8,K,1,2);[c.d(8+i*3,9,'#b8682c',1,3) for i in range(3)];put(0,c)
    c=C();c.lay(limb([(4,16),(15,5)],2.7,2.7),('#ffb3c8','#ee6a86','#b8405e'));c.lay(limb([(8,12),(11,9)],2.7,2.7),('#ffffff','#fff1d8','#d9c2a0'),sep=False);c.lay(limb([(15.4,4.6),(17,3)],2,1.4),('#ffe6c8','#f0b98c','#c98a5c'),lo=1);c.d(9,10,'#e9762c',2,2);put(1,c)
    c=C();c.lay(poly([(14,8),(19,4.5),(18,10),(19,16),(14,13)]),('#f0b060','#c67a34','#8f4f22'),lo=1);c.lay(poly(spl([(1,11),(4,6),(10,4.6),(16,9),(15,13),(9,16.4),(3,15)])),('#f8cc7c','#d99240','#9f5a26'));c.d(4,9,K,2,2);c.d(4,9,'#fff6dc');[c.d(a,b,'#9f5a26',1,2) for a,b in((8,8),(8,12),(11,7),(11,10),(11,13),(14,9))];c.d(5,13,'#7b3f1c',3,1);put(2,c)
    c=C();c.lay(poly([(2,6),(18,6),(18,15),(14,17),(6,17),(2,15)]),('#ff9a7c','#e2604a','#a83c30'));c.lay(poly(spl([(2,6),(6,4),(14,4),(18,6),(14,8.2),(6,8.2)])),('#f3f6f8','#c9d2da','#8d99a6'),lo=1);c.d(8,5,'#8d99a6',5,1);c.d(9,4,'#fffaf0',3,1);c.d(5,11,'#fff1d8',9,4);c.d(6,12,'#e9762c',5,2);c.d(11,11,'#e9762c',2,1);c.d(11,14,'#e9762c',2,1);put(3,c)
    BX=('#ecc08a','#cf9656','#96622f');c=C();c.lay(poly([(3,8),(17,8),(17,17.6),(3,17.6)]),BX);c.lay(poly([(4,8),(16,8),(15,5),(5,5)]),('#6b4426','#5a3820','#4a2c18'),lo=1);c.lay(poly([(3,8),(0,12),(0,14),(3,11)]),BX,lo=1);c.lay(poly([(17,8),(20,12),(20,14),(17,11)]),BX,lo=1);c.d(9,8,'#f3dcb4',2,10);put(4,c)
    c=C();c.lay(limb([(4,14),(1.4,12),(1.4,8)],1,.8),('#f0a09a','#d9807a','#a85a58'));c.lay(poly(spl([(3,14),(6,8.6),(12,8.6),(18.6,13.4),(17,16.4),(5,16.4)])),('#c4cdd8','#94a1b2','#657286'));c.lay(limb([(12,8.4)]*2,2.4,2.4),('#d9e0e8','#f0a09a','#b8706c'),lo=1);c.d(15,12,K,1,2);c.d(18,14,'#e2566f');c.d(8,4,'#f2bd55',1,5);c.d(6,3,'#f2bd55',2,3);c.d(9,3,'#f2bd55',2,3);[c.d(a,17,K,3,1) for a in(6,13)];put(5,c)
    c=C();c.lay(poly([(2,10),(13,10),(14,18),(1,18)]),('#8fe0d4','#4aa9a2','#2c7078'));c.lay(limb([(10,9),(13,6)],1.6,2.4),('#ffe08a','#f2b93c','#b9802a'),lo=1);c.d(4,13,'#ffe08a',3,3);c.d(9,13,'#e2566f',2,2)
    for a,b,q in((16,3,2.4),(18,9,1.4),(11,2,1.4)): c.lay(limb([(a,b)]*2,q,q),('#ffffff','#d8f3fa','#9cd0e4'),lo=1)
    put(6,c)
    c=C();c.lay(poly([(2,5),(18,5),(18,17),(2,17)]),('#e88a6a','#b8483c','#7f2c2c'));c.d(1,10,'#fffaf0',18,3);[c.d(a,10,K,1,2) for a in(3,5,8,10,12,15,17)];c.d(1,13,'#7f2c2c',18,1);c.d(6,6,'#fff1d8',7,3);c.d(8,7,K,1,1);c.d(10,7,K,1,1);[c.d(a,17,'#5a2424',2,2) for a in(3,15)];put(7,c)
    c=C()
    for i in range(20): c.d(i,4+int(4*math.sin(i/19*math.pi)),'#6b5a4a')
    for a,b,q in((3,9,'#ffe08a'),(9.6,13,'#ffb37a'),(16,9,'#ffe08a')):
        P=[(a+(3.7 if k%2==0 else 1.7)*math.sin(k*math.pi/5),b-(3.7 if k%2==0 else 1.7)*math.cos(k*math.pi/5)) for k in range(10)];c.lay(poly(P),('#fff6c8',q,'#d99a3c'),lo=1)
    put(8,c)
    c=C();c.lay(poly(spl([(1.5,15),(3,8),(8,3.6),(13,4.6),(17,9),(18.6,15),(14,17.8),(5,17.8)])),('#f7cf72','#e0a23c','#a8702a'));c.lay(poly(spl([(5,11),(10,9),(15,11),(14,14),(6,14)])),('#e0a23c','#c48a30','#a8702a'),sep=False,lo=1);c.d(9,4,'#a8702a',1,4);put(9,c)
    c=C();gl=limb([(10,11)]*2,8,8);c.lay({p for p in gl if p[1]>3},('#d8f3fa','#8fd0e8','#5aa3c8'));[c.d(a,6,'#e8fbff') for a in range(4,16)];c.d(4,16,'#e0c08a',12,2);c.d(6,18,'#c9a36f',8,1);c.d(9,10,'#f08a3c',5,3);c.d(14,9,'#f08a3c',1,5);c.d(10,10,K);c.d(6,12,'#4f9a5a',1,4);c.d(5,8,'#ffffff',1,3);put(10,c)
    c=C()
    for q,e in((9.4,('#6fa0cc','#3f6f9f','#2c4f78')),(7.8,('#fff1cc','#ecd6a2','#c9a86f')),(6.6,('#6f9ccc','#4a7fb4','#33608f')),(3.6,('#fff1cc','#ecd6a2','#c9a86f')),(2.6,('#8fb8dc','#5f93c4','#3f6f9f'))): c.lay({(x,y) for x in range(20) for y in range(20) if ((x+.5-10)/q)**2+((y+.5-11)/(q*.62))**2<=1},e,sep=False,lo=1)
    put(11,c)
    RD=('#ef7a68','#cc4a44','#96343c');c=C();c.lay(limb([(12,9),(14,13),(13,18)],2.6,2.2),RD);c.lay(poly(spl([(1.5,7),(6,3.6),(14,3.6),(18.5,7),(15,11.4),(5,11.4)])),RD);c.lay({(x,y) for x in range(5,16) for y in range(5,8) if abs(x-10)<5-abs(y-6)},('#96343c','#7a2830','#7a2830'),sep=False);c.d(12,17,'#ffd9c8',4,1);put(12,c)
    PK=('#ffc0d4','#ee7a9c','#b84a70');c=C();c.lay(poly(spl([(9,10),(3,4.6),(1,8),(1.4,14),(4,15.6)])),PK);c.lay(poly(spl([(11,10),(17,4.6),(19,8),(18.6,14),(16,15.6)])),PK);c.lay(limb([(10,10)]*2,2.4,2.4),PK,lo=1);put(13,c)
    ST=('#ffe9a8','#eabf62','#b5843a');c=C();c.lay({(x,y) for x in range(20) for y in range(20) if ((x+.5-10)/9.6)**2+((y+.5-13)/3.8)**2<=1},ST,lo=1);c.lay(poly(spl([(4.6,12.6),(5.4,6),(10,4),(14.6,6),(15.4,12.6),(10,14)])),ST);[c.d(a,11,'#cc4a44',1,2) for a in range(5,15)];[c.d(a,b,'#b5843a') for a in range(6,15,3) for b in(6,8)];put(14,c)
    c=C();[c.lay(poly(spl(q)),('#6a6386','#2b2835','#15131b'),lo=1) for q in([(1,7),(8.6,7),(8.4,11.6),(5,13.6),(1.6,11.6)],[(11.4,7),(19,7),(18.4,11.6),(15,13.6),(11.6,11.6)])];c.d(8,7,'#2b2835',4,1);[c.d(a+k,9-k,'#c4e2f2') for a in(3,13) for k in range(2)];put(15,c)
    O.save(os.path.join(OUT,'items.png'),optimize=True)
def big():
    def save(n,c,w,h): c.img().crop((0,0,w,h)).save(os.path.join(OUT,f'big-{n}.png'),optimize=True)
    BX=('#ecc08a','#cf9656','#96622f')
    c=C();c.lay(poly([(4,5),(28,5),(26,1),(6,1)]),('#6b4426','#5a3820','#4a2c18'),lo=1);c.lay(poly([(3,5),(29,5),(29,20),(3,20)]),BX);c.lay(poly([(3,5),(1,11),(1,13),(3,9)]),BX,lo=1);c.lay(poly([(29,5),(31,11),(31,13),(29,9)]),BX,lo=1);c.d(15,5,'#f3dcb4',3,15);c.d(6,14,'#96622f',1,4);c.d(5,15,'#96622f',3,1);c.d(9,14,'#96622f',1,4);c.d(8,15,'#96622f',3,1);save('box',c,33,22)
    RW=('#e88a6a','#b8483c','#7f2c2c');c=C();c.lay(poly([(3,1),(39,1),(39,21),(3,21)]),RW);c.lay(poly([(5,3),(37,3),(37,8),(5,8)]),('#d06a54','#a23c34','#7f2c2c'),lo=1);c.d(15,3,'#fff1d8',12,6);[c.d(17+i*3,5+i%2,K,1,2) for i in range(3)];c.lay(poly([(1,11),(41,11),(41,16),(1,16)]),('#fffaf0','#fffaf0','#c9b8a8'),lo=1);[c.d(3+i*2.6,11,K,1,3) for i in range(15) if i%7 not in(2,6)];c.d(1,16,'#7f2c2c',40,1);[c.d(a,21,'#5a2424',4,3) for a in(4,34)];save('piano',c,43,25)
    c=C();c.lay(poly([(3,20),(25,20),(25,30),(3,30)]),('#c98a52','#96602f','#6b4021'));c.d(2,19,'#e0b078',24,2);c.d(13,22,'#5a3320',1,7);c.lay(poly([(3,2),(25,2),(25,19),(3,19)]),('#c4ecf5','#6fbcdc','#4a93bc'),sep=False);c.d(4,4,'#e8fbff',20,1);c.d(4,16,'#e0c08a',21,3);c.d(4,18,'#c9a36f',21,1);[c.d(a,b,'#4f9a5a',1,17-b) for a,b in((6,9),(7,11),(21,8),(22,11),(20,12))];c.d(5,6,'#ffffff',1,6);c.d(12,14,'#b0a0b8',4,2);c.d(3,1,'#4d5a72',22,2);save('tank',c,28,32)
    SO=('#f7cf72','#e0a23c','#a8702a');c=C();c.lay(poly(spl([(2,20),(4,9),(11,2.6),(20,1.6),(30,4),(39,10),(45,18),(44,26),(34,29),(12,29),(3,26)])),SO,hi=2);c.lay(poly(spl([(9,14),(20,11),(34,13),(40,19),(32,23),(14,23),(7,19)])),('#e9b04c','#cf9234','#a8702a'),lo=1);[c.d(16+i,3+int(i*i*.04),'#a8702a') for i in range(14)];save('sofa',c,48,31)
if __name__=='__main__': street();[inside(i) for i in range(4)];icons();big()
