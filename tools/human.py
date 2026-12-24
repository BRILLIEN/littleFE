"""猫耳小人的样张（未接入程序）：python3 tools/human.py [目录]，每个动作一张透明 PNG。需要 Pillow"""
import math,os,sys
from PIL import Image
OUT=os.path.join(sys.argv[1] if len(sys.argv)>1 else 'build','hu','');os.makedirs(OUT,exist_ok=True)
H=lambda c:tuple(int(c[i:i+2],16) for i in(1,3,5))+(255,)
N=72;CX=36;FY=66
LINE='#1c1722'
HAIR=('#565070','#2b2835','#17151d');SKIN=('#ffe9d6','#fbd3b6','#e3a486');GOLD=('#ffe08a','#f2bd55','#c98a35');INN='#d98a94'
def spl(p,k=8):
    n=len(p);o=[]
    for i in range(n):
        a,b,c,d=p[i-1],p[i],p[(i+1)%n],p[(i+2)%n]
        for j in range(k):
            t=j/k;o.append(tuple(.5*(2*b[m]+(c[m]-a[m])*t+(2*a[m]-5*b[m]+4*c[m]-d[m])*t*t+(3*b[m]-a[m]-3*c[m]+d[m])*t**3) for m in(0,1)))
    return o
def poly(p):
    m=set()
    for y in range(N):
        for x in range(N):
            c=False;X=x+.5;Y=y+.5
            for i in range(len(p)):
                (x1,y1),(x2,y2)=p[i-1],p[i]
                if (y1>Y)!=(y2>Y) and X<(x2-x1)*(Y-y1)/(y2-y1)+x1: c=not c
            if c: m.add((x,y))
    return m
def limb(pts,r0,r1):
    m=set();L=[math.dist(a,b) for a,b in zip(pts,pts[1:])];T=sum(L) or 1;s=0
    for (a,b),l in zip(zip(pts,pts[1:]),L):
        for i in range(int(l*4)+1):
            u=i/(l*4+.01);cx=a[0]+(b[0]-a[0])*u;cy=a[1]+(b[1]-a[1])*u;r=r0+(r1-r0)*(s+l*u)/T
            for y in range(int(cy-r-1),int(cy+r+2)):
                for x in range(int(cx-r-1),int(cx+r+2)):
                    if math.hypot(x+.5-cx,y+.5-cy)<=r: m.add((x,y))
        s+=l
    return m
class C:
    def __init__(s): s.p={}
    def lay(s,m,ramp,hi=1,lo=2,sep=True):
        """一层：左上亮、右下暗，压在后面的部位上留一点暗边"""
        if sep:
            for (x,y) in m:
                for a,b in((1,0),(0,1),(1,1)):
                    q=(x+a,y+b)
                    if q not in m and q in s.p: s.p[q]=dark(s.p[q])
        for (x,y) in m:
            k=1
            if any((x-i,y-i) not in m for i in range(1,hi+1)) and (x+2,y+2) in m: k=0
            if any((x+i,y+j) not in m for i,j in((lo-1,lo),(lo,1))[:2]) : k=2 if k==1 else k
            s.p[x,y]=H(ramp[k]) if isinstance(ramp[k],str) else ramp[k]
    def d(s,x,y,c,w=1,h=1):
        for j in range(h):
            for i in range(w): s.p[int(x)+i,int(y)+j]=H(c)
    def img(s,ol=True):
        im=Image.new('RGBA',(N,N));q=im.load()
        if ol:
            for (x,y) in list(s.p):
                for a,b in((1,0),(-1,0),(0,1),(0,-1)):
                    if (x+a,y+b) not in s.p and 0<=x+a<N and 0<=y+b<N: q[x+a,y+b]=H(LINE)
        for (x,y),c in s.p.items():
            if 0<=x<N and 0<=y<N: q[x,y]=c
        return im
def dark(c): return tuple(int(v*.74) for v in c[:3])+(255,)
FITS={
 'track':dict(top=('#7fd3c4','#3f9f98','#2b7078'),trim='#fff6dc',leg=('#4d5a78','#36405c','#262d44'),shoe=('#fffaf0','#e8dcc8','#b9a892'),scarf=None,band='#e2566f'),
 'rain':dict(top=('#ffe28a','#f2b93c','#c98526'),trim='#fff1c0',leg=('#5c6f92','#435375','#303c58'),shoe=('#f08a6a','#cc5644','#933c38'),scarf=None,band=None),
 'scout':dict(top=('#fff6e2','#ecdcc0','#c4ac8c'),trim='#c49a6c',leg=('#8f7a5c','#6f5b44','#524232'),shoe=('#b57e4b','#84532f','#5a3721'),scarf=('#ef7a68','#cc4a44','#96343c'),band=None)}
def human(fit='scout',lf=(-3,0),rf=(4,0),lh=(-9,-13),rh=(8,-13),lean=0,hy=0,hx=0,eyes='o',tail=0,look=1,bag=True,drop=0,kn=0,mouth='smile',turn=False):
    f=FITS[fit];c=C();X=CX;hip=FY-10+drop;sh=hip-11;hx=X+lean+hx;top=hy+drop
    # 尾巴
    t=[(X-2,hip-1),(X-10,hip+2),(X-17,hip-1-tail),(X-20,hip-7-tail),(X-19,hip-13-tail)]
    m=limb(t,2,1.7);c.lay(m,HAIR);c.lay(limb([t[-1],(t[-1][0]+1.6,t[-1][1]-3)],1.9,1)|{p for p in m if p[1]<hip-11-tail},GOLD,sep=False)
    # 背后的头发
    A,B=hx,sh-11+top-drop
    BK=poly([(A-12.5,B-4),(A+12.5,B-4),(A+13,B+2),(A+14.6,B+6.4),(A+11,B+5.6),(A+9.6,B+9),(A+6,B+7),(A-5,B+7.4),(A-8,B+10),(A-9.6,B+6.8),(A-15,B+7.6),(A-13,B+2)])
    c.lay(BK,HAIR)
    def leg(o,q,far):
        fx,fy=X+q[0],FY+q[1];k=((X+o+fx)/2+kn+(1 if q[1]<0 else 0),(hip+fy)/2)
        r=f['leg'];r=tuple(r[min(2,i+1)] for i in range(3)) if far else r
        c.lay(limb([(X+o,hip-1),k,(fx,fy-3)],3.1,2.5),r)
        s=f['shoe'];s=(s[1],s[2],s[2]) if far else s
        c.lay(poly(spl([(fx-2.6,fy-4.5),(fx+1.5,fy-4.5),(fx+4.6,fy-2.2),(fx+4.6,fy),(fx-2.8,fy)])),s,lo=1)
    def arm(o,q,far):
        a=(X+lean*.7+o,sh+2.6);b=(X+lean*.6+q[0],hip+11+q[1]+ (0));e=((a[0]+b[0])/2-1.2*(1 if far else .4),(a[1]+b[1])/2+1.4)
        r=f['top'];r=(r[1],r[2],r[2]) if far else r
        m=limb([a,e,(e[0]+(b[0]-e[0])*.72,e[1]+(b[1]-e[1])*.72)],2.9,2.5);c.lay(m,r)
        c.lay(limb([b,(b[0]+.1,b[1])],1.95,1.95),SKIN if not far else (SKIN[1],SKIN[2],SKIN[2]),lo=1)
    up=rh[1]<-22
    if not turn and not up: arm(4.6,rh,True)
    leg(2,rf,True);leg(-1.6,lf,False)
    L=lean
    body=poly(spl([(X+L*.8-4.6,sh),(X+L*.8+4.4,sh),(X+L*.4+6.2,hip-5),(X+7.2 if fit=='rain' else X+5.6,hip+(3 if fit=='rain' else 1)),(X,hip+(3.6 if fit=='rain' else 1.6)),(X-7.4 if fit=='rain' else X-5.8,hip+(3 if fit=='rain' else 1)),(X+L*.4-6.2,hip-5)]))
    c.lay(body,f['top'])
    ys=[y for x,y in body];y1=max(ys)
    for (x,y) in body:
        if fit=='rain' and y>=y1-1 and (x,y+1) not in body: c.p[x,y]=H(f['trim'])
        if fit=='track' and x==int(X+1+L*.6) : c.p[x,y]=H(f['trim'])
        if fit=='track' and y>=y1-1: c.p[x,y]=H(f['top'][2])
    if fit=='rain': [c.d(X+1+L*.6,sh+4+i*4,'#8a5a30',2,1) for i in range(3)]
    if fit=='scout':
        for i in range(2): c.d(X+2+L*.6,sh+5+i*4,'#8a5a35')
        c.d(X-5,hip-1,'#84532f',11,1);c.d(X+1,hip-1,'#f2bd55',2,1)
    if bag: # 斜挎小包
        for i in range(12): 
            q=(int(X+L*.7+4-i*.85),int(sh+1+i*.95));
            if q in body: c.p[q]=H('#6b3f24')
        c.lay(poly([(X-10,hip-5),(X-3,hip-5),(X-3,hip+2),(X-10,hip+2)]),('#c98a52','#a0642f','#6f4220'));c.d(X-10,hip-3,'#6f4220',7,1);c.d(X-7,hip-3,'#ffe08a',2,2)
    arm(-4.8,lh,False)
    if f['scarf']:
        c.lay(poly(spl([(X+L*.9-6.5,sh-2.5),(X+L*.9+6.5,sh-2.5),(X+L*.9+6,sh+2),(X+L*.9,sh+3.4),(X+L*.9-6.2,sh+2)])),f['scarf'],lo=1)
        c.lay(limb([(X+L*.9-5,sh+1),(X+L*.9-9,sh+3),(X+L*.9-12-abs(L),sh+2-abs(L)*.6)],2,1.5),f['scarf'],lo=1)
    # 耳朵（在头发后面长出来）
    for s in(-1,1):
        o=[(A+s*4.2,B-11.5),(A+s*7.6,B-17.5),(A+s*10.6,B-21),(A+s*12.4,B-16),(A+s*12.2,B-7)]
        if turn: o=[(x,y) for x,y in o]
        c.lay(poly(o),HAIR);
        if not turn: c.lay(poly([(A+s*6.6,B-11),(A+s*8.7,B-15.2),(A+s*10.4,B-17.6),(A+s*11,B-10)]),(INN,INN,'#a85f72'),sep=False)
    if turn:
        c.lay(poly(spl([(A-13,B-2),(A-11,B-11),(A,B-15),(A+11,B-11),(A+13,B-2),(A+11,B+5),(A+5,B+6),(A-5,B+6),(A-11,B+5)])),HAIR);[c.d(A+x,B+y,'#565070',w,1) for x,y,w in((-8,-9,5),(-6,-10,4),(5,-10,4))];[c.d(A+x,B+y+i,'#17151d') for x,y in((-7,0),(-2,1),(3,0),(8,-1)) for i in range(5)];return c.img()
    # 脸
    c.lay(poly(spl([(A-10,B-6),(A+10,B-6),(A+10.6,B+1),(A+7.8,B+6),(A+1.5,B+8.6),(A-5.6,B+7),(A-9.8,B+2)])),SKIN,lo=1)
    # 刘海：一缕一缕，尖角不一样长
    cap=poly(spl([(A-12.8,B-1),(A-12,B-8.4),(A-7,B-13.4),(A+.5,B-14.8),(A+7.6,B-13),(A+12,B-8),(A+12.8,B-1),(A+9,B-6),(A,B-7),(A-9,B-6)]))
    for p in ([(A-4,B-13.4),(A-4.6,B-17.6),(A-1,B-14)],[(A-1.6,B-13.6),(A+2.6,B-18.6),(A+3.4,B-13.4)],[(A-11.6,B-7),(A-15,B-3.4),(A-12,B-3)],[(A+11.4,B-6.6),(A+15,B-2.4),(A+12,B-2.4)]): cap|=poly(p)
    for p in ([(A-13,B-7),(A-13.6,B+3),(A-11.6,B+5.6),(A-10,B+1),(A-8,B-6)],[(A-9.5,B-8),(A-8,B-.8),(A-4,B-5),(A-3,B-9)],[(A-5,B-9),(A-2.8,B-1.4),(A+.4,B-5),(A+1,B-9)],[(A,B-9),(A+3,B-2.6),(A+5,B-6),(A+5,B-9)],[(A+3.6,B-9),(A+7.8,B-1),(A+9.4,B-5),(A+10,B-9)],[(A+8,B-7),(A+10,B+.6),(A+11.8,B+5),(A+13.4,B+2.6),(A+13,B-7)]): cap|=poly(p)
    c.lay(cap,HAIR)
    for x,y,n in((-9,-9,4),(-7,-10,4),(5,-11,4),(7,-10,3)): [c.d(A+x+i,B+y,'#6f688c') for i in range(n)] # 头发上的光
    c.lay(poly([(A-1.6,B-13.6),(A+2.2,B-12.8),(A+2.8,B-8.4),(A+.8,B-5),(A-2.8,B-2),(A-1.2,B-6),(A-2.4,B-9.4)]),GOLD,lo=1) # 额头一撮金毛
    if f['band']: [c.d(A-11+i,B-9+int(((i-11)/11)**2*2.4),f['band'],1,2) for i in range(23) if (int(A-11+i),int(B-9+int(((i-11)/11)**2*2.4))) in cap];
    if up: arm(6,rh,False)
    # 五官
    a,b=int(A)+look,int(B)
    for ex,s in((a-6,-1),(a+4,1)):
        if eyes in 'ow':
            h=7 if eyes=='o' else 8;y=b-2 if eyes=='o' else b-3;x=ex-1
            c.d(x,y,LINE,5,1);c.d(x-1 if s<0 else x+5,y+1,LINE);
            for k in range(1,h):
                for i in range(5):
                    if k==h-1 and i in(0,4): continue
                    edge=i in(0,4);c.d(x+i,y+k,LINE if edge and k<2 else '#3f7f3c' if k==1 else '#5fb045' if k<h*.55 else '#96dc62' if k<h-1 else '#c9f58e')
            if eyes=='o': c.d(x+1,y+2,'#16211a',3,3);c.d(x+1,y+1,'#ffffff',2,2);c.d(x+3,y+5,'#ffffff')
            else: c.d(x+2,y+3,'#16211a',1,2);c.d(x+1,y+1,'#ffffff')
        if eyes=='^': c.d(ex,b+1,LINE,3,1);c.d(ex-1,b+2,LINE);c.d(ex+3,b+2,LINE)
        if eyes=='-': c.d(ex-1,b+2,LINE);c.d(ex,b+3,LINE,3,1);c.d(ex+3,b+2,LINE)
    for ex in(a-8,a+6): c.d(ex,b+(5 if eyes in 'ow' else 4),'#f7a896',3,1)
    if mouth=='smile': c.d(a-1,b+5,'#a8544c');c.d(a,b+6,'#a8544c',2,1);c.d(a+2,b+5,'#a8544c')
    if mouth=='open': c.d(a-1,b+4,'#8a3a3c',4,1);c.d(a,b+5,'#e2756a',2,2)
    if mouth=='o': c.d(a,b+5,'#8a3a3c',2,2)
    if mouth=='-': c.d(a,b+6,'#a8544c',2,1)
    return c.img()
W=[dict(lf=(-6,-1),rf=(6,0),lh=(-2,-11),rh=(2,-12),lean=1),dict(lf=(-1,-3),rf=(2,0),lh=(-6,-13),rh=(5,-13),lean=1,hy=-1),dict(lf=(6,0),rf=(-6,-1),lh=(-10,-11),rh=(9,-13),lean=1),dict(lf=(2,0),rf=(-1,-3),lh=(-6,-13),rh=(5,-13),lean=1,hy=-1)]
P={'stand':{},'wave':dict(rh=(17,-25),eyes='^',mouth='open'),'dig':dict(lf=(-6,0),rf=(5,0),drop=4,lean=4,lh=(9,-7),rh=(13,-7),hy=2,mouth='o'),
 'sit':dict(lf=(8,0),rf=(12,-1),drop=8,lh=(-6,-10),rh=(7,-15),eyes='^',tail=-5,kn=2),'wow':dict(eyes='w',mouth='o',lh=(-10,-19),rh=(10,-19),tail=5),'nap':dict(lf=(8,0),rf=(12,-1),drop=8,lean=1,lh=(0,-14),rh=(7,-15),eyes='-',mouth='-',hy=2,tail=-5,kn=2),
 'run':dict(lf=(-9,-5),rf=(8,-1),lean=4,lh=(-11,-17),rh=(10,-19),eyes='^',mouth='open',tail=2)}
for f in FITS: human(f).save(OUT+f+'.png')
for k,v in P.items(): human('scout',**v).save(OUT+k+'.png')
for i,v in enumerate(W): human('scout',**v).save(OUT+f'walk{i}.png')
human('scout',turn=True).save(OUT+'back.png')
