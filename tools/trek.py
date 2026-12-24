"""散步探险的六个地方：python3 tools/trek.py，生成 web/art/trek-<n>-{far,mid,near}.png。需要 Pillow
每个地方三层，都能左右无缝相接：far 天空和远景（320 宽，不透明），mid 树和房子（480 宽），near 脚下的路（320 宽）。
地平线约在 y=100，猫走在 y=150 附近。画法：轮廓用起伏的线和一簇簇叶子，不用整块的圆和方。光从左上来。"""
import math,random,sys,os
from PIL import Image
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
def make(n):
    r=random.Random(40+n);f,m,g=L(320),L(480),L(320)
    day=('#6fb8e0','#93d3ea','#c4ecea','#eaf5d8');C=('#ffffff','#e6f2f6','#bcd9e8')
    def clouds(k=4,cs=C,lo=14,hi=46):
        for i in range(k): cloud(f,i*320/k+r.randrange(50),r.randrange(lo,hi),r.randrange(30,62),cs,r)
    if n==0: # 小镇
        sky(f,day,120);clouds();hill(f,lambda x,w=wave(320,1,((2,7),(5,3),(9,1.5))):76+w(x),('#a9d08a','#8dbd7c','#76a874'),125,50,r)
        for x in range(4,320,40): # 远处的屋顶
            y=90+r.randrange(6);w=r.randrange(16,24);c=r.choice((('#d98a72','#b9604f'),('#8aa0c4','#667ba3'),('#d9a860','#b07c40')))
            f.R(x,y,w,26,'#e8dcc0');f.R(x+w-4,y,4,26,'#cdbd9d');[f.R(x-2+j*.6,y-j,w+4-j*1.2,1,c[j%3==0]) for j in range(11)];f.R(x+5,y+5,3,4,'#7a94a8');f.R(x+12,y+5,3,4,'#7a94a8')
        hill(f,lambda x,w=wave(320,2,((3,2),(8,1.5))):106+w(x),GR,125,30,r)
        W1=('#fff1d2','#efdcb4','#cfb68a');W2=('#e8f0ea','#cfe0dc','#a3bdbd');W3=('#f7d9c4','#eabfa6','#c5937c')
        house(m,14,117,62,48,W1,('#e88a6a','#c9604c','#b5513f','#8a3a34'),r);tree(m,98,118,30,19,17,LEAF,r);lamp(m,124,119)
        house(m,140,117,46,40,W2,('#8fa8d0','#6a86b8','#5c76a6','#435a86'),r,('#fff6dc','#4aa39a'));fence(m,192,112,44);tree(m,214,117,26,15,14,LEAF,r,('#e2566f','#a83a4a'))
        house(m,248,117,66,50,W3,('#f0c06a','#d99a45','#c68736','#96602a'),r,('#fff6dc','#c2524a'));lamp(m,326,119);bush(m,346,112,15,10,LEAF,r)
        house(m,368,117,48,46,W1,('#b99adb','#9274bd','#8163ab','#5f4585'),r);tree(m,446,118,32,21,18,('#ffd98a','#f0a850','#cc7038','#8f4a35'),r)
        for y in range(120,180): # 石板路
            for x in range(320): g.D(x,y,'#cdb592')
        a=wave(320,3,((3,1),(11,.8)))
        for x in range(320):
            for y in range(int(110+a(x)),124): g.D(x,y,GR[0] if y<int(111+a(x)) or r.random()>.95 else GR[2] if r.random()<.08 else GR[1])
        pts=[]
        for k in range(9): # 越近的石头越大
            y=126+k*6.2+k*k*.12;w=11+k*.7;cn=round(320/w)
            for i in range(cn): pts.append(((i+(k%2)*.5+(r.random()-.5)*.45)*320/cn,y+(r.random()-.5)*2.6,w,r.choice((('#e6d0ac','#d2b88f','#b89a70'),('#dcc6a4','#c9ae86','#ab8e68'),('#d8cab8','#c0ae9a','#a08e7c'),('#e2c8a0','#cba97a','#ab8a5e')))))
        for y in range(123,180):
            for x in range(320):
                q=sorted((math.hypot(((x-a+160)%320-160)/w*11,(y-b)*1.75),i) for i,(a,b,w,_) in enumerate(pts) if abs(y-b)<13 and abs((x-a+160)%320-160)<24)
                (d0,i),(d1,_)=q[0],q[1];a,b,w,c=pts[i];dx=(x-a+160)%320-160
                g.D(x,y,'#96805f' if d1-d0<1.7 else c[0] if dx*.4+(y-b)<-1.9 else c[2] if dx*.35+(y-b)>1.9 else c[1] if r.random()>.03 else c[2])
        for _ in range(22): tuft(g,r.randrange(320),r.randrange(114,123),GR,r,4)
        for _ in range(12): flower(g,r.randrange(320),r.randrange(112,119),r.choice(('#e2566f','#ffd34d','#f7f3ff')),r)
    if n==1: # 公园
        sky(f,day,120);clouds();hill(f,lambda x,w=wave(320,4,((1,6),(4,4),(9,2))):80+w(x),('#9fd0b0','#86bda2','#72aa98'),125)
        for i in range(17): bush(f,i*19+r.randrange(8),101+r.randrange(4),15,10,('#a8d47e','#82bb6c','#66a366','#548f62'),r)
        hill(f,lambda x,w=wave(320,5,((2,2),(7,1))):108+w(x),GR,125,20,r)
        PK=('#ffd9e4','#f7a8c0','#dd7a9c','#a84f78')
        tree(m,40,118,38,30,24,LEAF,r,w=8);bench(m,84,110);tree(m,150,118,34,26,21,PK,r,w=7);bush(m,196,112,18,9,LEAF,r,extra=('#f7f3ff','#c9d0e8'));lamp(m,222,111)
        tree(m,268,118,42,32,25,LEAF,r,w=8);fence(m,308,111,48);bush(m,330,113,14,8,LEAF,r,extra=('#ffd34d','#d99a2c'));tree(m,392,118,32,24,20,('#ffe59a','#f5b85a','#d9823f','#9a5538'),r,w=7);bush(m,440,111,22,11,LEAF,r,extra=('#e2566f','#a83a4a'))
        path(g,r,109,GR,('#efd6a4','#dcb981','#b98f5a'),'#a87f4e',22,('#e2566f','#ffd34d','#f7f3ff','#b99adb'))
    if n==2: # 松林
        sky(f,('#a8d8d8','#c4e8d8','#e0f2d4','#eef7d8'),125);P1=('#a3cfb4','#93c2a9','#86b7a0','#7dae9a');P2=('#7db18f','#6ba383','#5a9276','#4f866d')
        for i in range(20): pine(f,i*16+r.randrange(8),112,r.randrange(52,84),24,P1,r)
        for i in range(14): pine(f,i*23+r.randrange(9),117,r.randrange(48,78),28,P2,r)
        for x in range(320): f.R(x,113+int(1.5*math.sin(x*2*math.pi/80)),1,14,'#5f9668')
        PN=('#9cc26a','#5c9a55','#357549','#1f5240')
        for x,h,w in((30,104,50),(92,78,38),(150,112,54),(214,86,42),(262,100,48),(330,82,40),(384,110,52),(444,90,44)): pine(m,x,118,h,w,PN,r)
        for x in(62,186,300,418): bush(m,x,113,13,7,('#a8cf62','#6fa850','#417f49','#2a5f42'),r)
        for x,c in((118,'#d9483f'),(238,'#d9483f'),(358,'#e0a050')): m.R(x+2,107,3,6,'#f3e6c4');m.R(x+4,107,1,6,'#cdb58c');[m.D(x+i,107-j,'#fff6dc' if (i*3+j*5)%7==0 else c) for j in range(4) for i in range(-1+j,8-j)]
        G2=('#9cc26a','#6b9f50','#44784a');path(g,r,110,G2,('#c9a070','#a67c50','#7b5838'),'#6b4a30',30,('#f7f3ff','#b99adb'))
        for _ in range(30): x=r.randrange(320);y=r.randrange(130,162);[g.D(x+i,y-i//2,'#c8743a') for i in range(3)]
    if n==3: # 河边
        sky(f,day,120);clouds(3,lo=12,hi=34)
        pk=wave(320,6,((3,13),(5,8),(11,3)))
        for x in range(320):
            t=int(58+pk(x));s=pk(x+2)-pk(x-2)
            for y in range(t,100):
                sn=y<66+3*math.sin(x*.7)+2*math.sin(x*1.9) and y<t+16;k=s>0
                f.D(x,y,('#d5e4f0' if k else '#ffffff') if sn else ('#7f9cc0' if k else '#9db8d4') if (y-t)/40<dith(x,y)+.3 else '#8fb0b8')
        for i in range(24): pine(f,i*14+r.randrange(6),101,r.randrange(14,26),12,('#8fc08a','#6fa67c','#5a9276','#4a8069'),r)
        hill(f,lambda x:98,GR,102)
        for y in range(101,125):
            for x in range(320):
                q=math.sin(x*.2+y*1.7)+math.sin(x*2*math.pi*7/320+y*.9);f.D(x,y,'#e8f8fa' if q>1.75 else '#7cc4de' if q>.5 else '#5aabd0' if y<112 else '#4a98c4')
        for x,h in((44,30),(300,34)): tree(m,x,118,h,24,19,LEAF,r,w=7)
        for _ in range(3): 
            X=(130,214,400)[_]
            for i in range(9):
                a=X+i*4+r.randrange(3);h=r.randrange(16,32);[m.D(a+math.sin(j*.09)*2,118-j,'#5c9455' if j%4 else '#84ba55') for j in range(h)];[m.R(a+math.sin(h*.09)*2,118-h-j,2,1,'#8a5a35') for j in range(6)]
        rock(m,176,119,28,13,('#d0d6da','#a3acb5','#747e8c'),r);rock(m,372,119,34,16,('#d0d6da','#a3acb5','#747e8c'),r);rock(m,252,119,16,8,('#d0d6da','#a3acb5','#747e8c'),r)
        X=430 # 小木桥
        for i in range(-34,35):
            y=104+int(i*i/70);[m.D(X+i,y+j,('#c58849','#b9793f','#82502a','#5a3320')[j]) for j in range(4)]
            if i%4==0: [m.D(X+i,y+j,'#5a3320') for j in range(3)]
            if i%11==0: m.R(X+i,y-11,2,11,'#a86c3f');m.D(X+i,y-11,'#e0b078')
            m.D(X+i,y-10,'#c58849');m.D(X+i,y-9,'#82502a')
        path(g,r,114,GR,('#e8dcc0','#cdbd9d','#a89878'),'#8d7f66',46,('#ffd34d','#f7f3ff','#8fb8e8'))
    if n==4: # 海滩
        sky(f,('#5cb4e4','#86d0ee','#b8e8f0','#e8f7ea'),88);clouds(4,lo=16,hi=62)
        for y in range(84,125):
            for x in range(320):
                q=math.sin(x*2*math.pi*9/320+y*2.1)+math.sin(x*2*math.pi*4/320-y*.8);f.D(x,y,'#d8f6f6' if q>1.82 else '#3a9cc8' if y<92 else '#52b8d2' if y<104 else '#7cd6d8')
        for cx,w,h in((70,34,15),(250,46,20)): # 小岛
            for i in range(-w//2,w//2): t=int(h*(1-(abs(i)*2/w)**1.8)+math.sin(i)*1.2);[f.D(cx+i,84-j,'#a3cc7c' if j>t-3 else '#7fb06a' if i<w*.15 else '#5c9455') for j in range(max(0,t))]
        f.R(160,79,14,3,'#a35a48');[f.R(166,66+j,j*.7+1,1,'#fff6ea') for j in range(12)];[f.R(165-j*.5,68+j,j*.5,1,'#f0c8b0') for j in range(10)]
        palm(m,46,119,56,16,r);palm(m,74,119,40,-12,r);rock(m,140,119,26,11,('#e8d8c4','#bfa890','#8d7868'),r);palm(m,320,119,60,-20,r);palm(m,422,119,48,14,r)
        X=216 # 遮阳伞和沙滩巾
        m.R(X,78,2,41,'#f3e6c4');m.R(X+1,78,1,41,'#b9a27a')
        for i in range(-23,24):
            t=int(62+i*i/34);b=77+int(1.6*abs(math.sin((i+23)*.41)));[m.D(X+i+1,y,(('#f28a7a','#d9584f') if (i+23)//8%2 else ('#ffffff','#e6dcd0'))[i>6]) for y in range(t,b)]
        [m.R(X+16+i,117-(i//9),1,2,('#4aa3df','#fff6dc')[i//4%2]) for i in range(34)]
        # 沙堡
        for a,w,h in((270,10,14),(280,12,9),(292,10,16)): m.R(a,119-h,w,h,'#e9cf98');m.R(a+w-3,119-h,3,h,'#cfae72');[m.R(a+i,117-h,2,2,'#e9cf98') for i in range(0,w,4)]
        m.R(296,95,1,7,'#8a5a35');m.R(297,95,5,3,'#e2566f')
        bush(m,376,113,16,7,LEAF,r)
        a=wave(320,8,((2,1.5),(6,1.2)))
        for x in range(320):
            t=int(115+a(x))
            for y in range(t,180): k=r.random();g.D(x,y,'#f3f8ee' if y<t+2 else '#cdb27c' if y<t+5 else '#d9bd84' if k<.05 else '#fff0c4' if k>.955 else '#efd9a2')
        for _ in range(40): x=r.randrange(320);y=r.randrange(126,178);w=r.randrange(5,15);[g.D(x+i,y+(1.2*math.sin(i*.5)),'#dcc188') for i in range(w)]
        for _ in range(11): x=r.randrange(320);y=r.choice((r.randrange(124,130),r.randrange(166,176)));c=r.choice(('#f58eac','#fff6ea','#e9a04c'));g.R(x,y,4,2,c);g.R(x+1,y-1,2,1,c);g.D(x+1,y,'#c9705c');g.D(x+3,y+1,'#c9705c')
        for _ in range(9): tuft(g,r.randrange(320),r.randrange(172,181),('#c3d98a','#9cb868','#7b9a58'),r,5)
    if n==5: # 星星山：这里总是傍晚到夜里
        sky(f,('#1f2558','#3a3a7c','#6a559c','#b0789f','#eba78f'),118)
        for _ in range(120): x=r.randrange(320);y=int(r.random()**1.6*72);c=r.choice(('#ffffff','#cfd8ff','#ffeec0','#8f9ad8'));f.D(x,y,c);r.random()<.13 and [f.D(x+a,y+b,'#a9b4ec') for a,b in((1,0),(-1,0),(0,1),(0,-1))]
        for i in range(-9,10):
            for j in range(-9,10):
                if i*i+j*j<76 and (i-4)**2+(j+3)**2>=62: f.D(262+i,26+j,'#fff0b8' if i<-3 else '#ffe08a')
        for k,(base,am,c) in enumerate(((78,15,('#a88fc0','#7d6ba8','#665896','#e8c4cc')),(94,10,('#7f74ae','#5a5490','#4a467e',None)))):
            pk=wave(320,9+k,((3,am),(5,am*.6),(11,am*.25)))
            for x in range(320):
                t=int(base+pk(x));s=pk(x+2)-pk(x-2)
                for y in range(t,125): f.D(x,y,c[3] if c[3] and y<t+7+2*math.sin(x*.9) and s<1 else c[0] if s<0 and (y-t)/26<dith(x,y) else c[2] if s>0 else c[1])
        clouds(4,('#d8a8b8','#b08ab4','#8f78ac'),108,118)
        PN=('#6f9a9a','#3f6f80','#2b5068','#1e3a54');RK=('#a9a4c4','#77729c','#4f4b76')
        pine(m,34,118,74,38,PN,r);pine(m,62,118,50,28,PN,r);rock(m,112,119,44,24,RK,r);pine(m,262,118,84,42,PN,r);rock(m,312,119,30,14,RK,r);pine(m,400,118,62,34,PN,r);rock(m,446,119,52,28,RK,r);bush(m,348,113,14,7,('#7fa89a','#4f8088','#37607a','#27466a'),r)
        X=184 # 亮着灯的帐篷
        for j in range(34):
            w=int(3+j*.78+1.6*math.sin(j*.2));
            for i in range(-w,w+1): l=(i+w)/(2*w+1);m.D(X+i,85+j,'#ffe9a8' if abs(i-1)<j*.24-1 else '#ffd070' if abs(i-1)<j*.3 else '#f09a5c' if l<.3 else '#d9704c' if l<.72 else '#a84f4c')
        m.R(X,81,1,5,'#6b4226')
        tx=222;[m.D(tx-i*.5,118-i,'#8f8ab0') for i in range(22)];[m.D(tx+8+i*.5-11,118-22+i,'#5c5884') for i in range(22)];[m.R(tx-14+i,97-int((i)*.6),3,5,'#e8e4f0' if i<16 else '#b0a8cc') for i in range(20)] # 望远镜
        path(g,r,111,('#8fb89a','#5a8a80','#3f6a70'),('#b8a4b8','#8d7a9c','#6a5a82'),'#54476c',44,('#fff0b8','#a9b4ec'))
    for a,l in(('far',f),('mid',m),('near',g)): l.save(f'trek-{n}-{a}')
if __name__=='__main__':
    for n in(map(int,sys.argv[1:]) if len(sys.argv)>1 else range(6)): make(n)
