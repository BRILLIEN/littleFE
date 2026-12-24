import sys,math
S=sys.argv[1];sys.path.insert(0,'tools/drafts');sys.dont_write_bytecode=True;sys.argv=['x',S+'/junk']
import human as h
from human import C,limb,poly,spl,H
from PIL import Image
FUR=('#4a4660','#26242d','#15131b');FAR=('#26242d','#1c1a23','#121017');PAW=('#6d6884','#514d64','#3a3648');GOLD=h.GOLD;RED=('#ef7a68','#cc4a44','#96343c')
def head(n): return Image.open(f'{S}/hu/{n}.png').convert('RGBA').crop((24,20,62,49)) # 头：底边 y=48，中心 x=42
def put(im,n,X,Y,ang=0): # X 中心，Y 头的底边
    q=head(n);im.alpha_composite(q,(int(X-18),int(Y-28)))
def upright(face='csit',lf=(-3.5,0),rf=(3.5,0),lh=(-8,-12),rh=(8,-12),lean=0,bob=0,drop=0,fit='scarf',tail=0,item=None):
    c=C();X=36;F=66;hip=F-8+drop;nk=F-25+drop+bob;L=lean
    t=[(X-3,hip),(X-10,hip+3),(X-17,hip-1),(X-17,hip-9-tail),(X-14,hip-14-tail)];m=limb(t,1.9,1.6);c.lay(m,FUR);c.lay({p for p in m if p[1]<hip-10-tail},GOLD,sep=False)
    top={'track':h.FITS['track']['top'],'rain':h.FITS['rain']['top']}.get(fit,FUR)
    def arm(o,q,far):
        a=(X+L*.8+o,nk+5);b=(X+L*.5+q[0],F+q[1]-2+drop*.4);r=top if not far else (top[1],top[2],top[2]) if fit!='scarf' else FAR
        c.lay(limb([a,((a[0]+b[0])/2-.8,(a[1]+b[1])/2+1),b],2.6,2.1),r,lo=1);c.lay(limb([b,b],2.1,2.1),PAW if not far else (PAW[1],PAW[2],PAW[2]),lo=1)
    def leg(o,q,far):
        a=(X+o,hip-1);b=(X+q[0],F+q[1]-2);c.lay(limb([a,b],3.4,2.5),FAR if far else FUR);c.lay(poly(spl([(b[0]-2.6,b[1]-1.4),(b[0]+2,b[1]-1.6),(b[0]+4.6,b[1]+.4),(b[0]+4.2,b[1]+2),(b[0]-2.4,b[1]+2)])),PAW if not far else (PAW[1],PAW[2],PAW[2]),lo=1)
    arm(3.6,rh,True);leg(2.2,rf,True);leg(-2.2,lf,False)
    body=poly(spl([(X+L-3.8,nk),(X+L+3.8,nk),(X+L*.5+6.4,nk+9),(X+6,hip+2),(X,hip+3.4),(X-6.4,hip+2),(X+L*.5-6.8,nk+9)]));c.lay(body,FUR)
    if fit!='scarf':
        co={p for p in body if p[1]<hip+(1 if fit=='track' else 3)};c.lay(co,top)
        for (x,y) in co:
            if (x,y+1) not in co: c.p[x,y]=H('#fff6dc' if fit=='rain' else top[2])
            if fit=='track' and x==int(X+1+L*.6): c.p[x,y]=H('#fff6dc')
    for i in range(16):
        q=(int(X+L*.8+4-i*.8),int(nk+2+i*.9))
        if q in body: c.p[q]=H('#a0642f')
    c.lay(poly([(X-10,hip-6),(X-3.4,hip-6),(X-3.4,hip+.6),(X-10,hip+.6)]),('#c98a52','#a0642f','#6f4220'),lo=1);c.d(X-7,hip-4,'#ffe08a',2,2)
    arm(-4,lh,False)
    if fit=='scarf':
        c.lay(poly(spl([(X+L-6,nk-1),(X+L+6,nk-1),(X+L+6.4,nk+3),(X+L,nk+4.6),(X+L-6.4,nk+3)])),RED,lo=1);c.lay(limb([(X+L-5,nk+2),(X+L-10,nk+4),(X+L-14,nk+2.4)],2,1.4),RED,lo=1)
    im=c.img(False);put(im,face,X+L*1.2,nk+1)
    q=im.load()
    if fit=='track': [q.__setitem__((int(X+L*1.2-9+i),int(nk-13+abs(i-9)//5)),H('#e2566f')) for i in range(20) if q[int(X+L*1.2-9+i),int(nk-13)][3]]
    if item=='rod':
        bx,by=X+L*.5+rh[0],F+rh[1]-2
        for i in range(22): x,y=int(bx+i*.75),int(by-i*.95);q[x,y]=H('#b57e4b');q[x,y+1]=H('#6f4220')
        [q.__setitem__((int(bx+16.5),int(by-20+i)),H('#fff6dc')) for i in range(0,24)];q[int(bx+16),int(by+4)]=H('#e2566f');q[int(bx+17),int(by+4)]=H('#e2566f')
    return im
W=[dict(lf=(-6,-1),rf=(6,0),lh=(4,-14),rh=(-5,-13)),dict(lf=(0,-3),rf=(1,0),bob=-1),dict(lf=(6,0),rf=(-6,-1),lh=(-10,-13),rh=(9,-15)),dict(lf=(1,0),rf=(0,-3),bob=-1)]
A={'stand':{},'w0':W[0],'w1':W[1],'w2':W[2],'w3':W[3],'wave':dict(rh=(13,-32),face='cclosed',tail=2),'dig':dict(lean=5,drop=3,lh=(9,-3),rh=(14,-3),lf=(-5,0),rf=(5,0)),'fish':dict(rh=(9,-16),lh=(6,-14),item='rod'),'track':dict(fit='track'),'rain':dict(fit='rain')}
for k,v in A.items(): upright(**v).save(f'{S}/fm/a_{k}.png')
# 场景变形：小翅膀、鱼尾、蘑菇
def onto(base,pre,post):
    im=Image.new('RGBA',(84,84));
    for l,(x,y) in pre: im.alpha_composite(l,(x,y))
    im.alpha_composite(base);
    for l,(x,y) in post: im.alpha_composite(l,(x,y))
    return im
def wing(ramp=('#ffffff','#e4ecff','#a9b4ec')):
    c=C();K=40
    c.lay(poly(spl([(K+2,K+1),(K-1,K-9),(K-8,K-17),(K-17,K-20),(K-15,K-13),(K-17,K-11),(K-13,K-7),(K-14,K-4),(K-9,K-2),(K-9,K+1),(K-3,K+3)])),ramp,lo=1)
    for a,b in(((-15,-13),(-6,-9)),((-13,-7),(-4,-5)),((-9,-2),(-2,-1))):
        for t in range(9): x=K+a[0]+(b[0]-a[0])*t/8;y=K+a[1]+(b[1]-a[1])*t/8;c.d(x,y,ramp[2])
    return c.img(False)
b=Image.open(S+'/fm/leap.png').convert('RGBA');onto(b,[(wing(('#e4ecff','#c3cdf4','#8f9ad8')),(5,1))],[(wing(),(-2,5))]).save(S+'/fm/d_wing.png')
c=C();SEA=('#9fe6dc','#4fb5b8','#2b7a94')
m=limb([(38,48),(35,57),(25,62),(14,59),(9,51)],7,2.4);c.lay(m,SEA)
for (x,y) in m:
    if (x+y*2)%5==0 and (x*2-y)%4==0: c.p[x,y]=H('#c9f6ec')
for p in ([(10,53),(1,51),(-0,42),(6,45)],[(9,53),(8,44),(14,37),(16,47)]): c.lay(poly(spl([(x+2,y) for x,y in p])),SEA,lo=1)
c.lay(poly(spl([(33,38),(41,38),(44,47),(43,53),(33,53),(31,47)])),FUR);c.lay(limb([(40,43),(46,46),(49,43)],2.4,2),FUR,lo=1);c.lay(limb([(49,43)]*2,2,2),PAW,lo=1)
[c.d(x,41+(x%2),'#ffd8e0') for x in range(33,43)]
im=c.img(False);put(im,'cclosed',37,39);r=Image.new('RGBA',(84,84));r.alpha_composite(im,(5,1));r.save(S+'/fm/d_fish.png')
c=C();LE=('#c3e07a','#6fa850','#3c7442') # 树叶披风和橡果帽
b=Image.open(S+'/hu/csit.png').convert('RGBA')
for i in(0,4,1,3,2): c.lay(poly(spl([(34+i*3,49),(37+i*3,49),(37.6+i*3.6-2,55+i%2*2),(33+i*3.6-2,60+i%2),(31+i*3.4-1,55)])),LE,lo=1)
c.lay(limb([(34,49.6),(47,49.6)],1.5,1.5),LE,lo=1);c.d(40,49,'#d9483f',2,2);c.d(43,49,'#d9483f',2,2)
AC=('#c98a52','#96602f','#6b4021');c.lay(poly(spl([(36.4,35),(37,31.6),(41.5,29.4),(46,31.6),(46.6,35),(41.5,35.8)])),AC,lo=1)
[c.d(x,y,'#6b4021') for y in range(30,36) for x in range(37,46) if (x+y)%3==0 and (x,y) in c.p];c.lay(limb([(41.5,30),(42.5,26)],1.2,.9),AC,lo=1)
onto(b,[],[(c.img(False),(0,0))]).save(S+'/fm/d_leaf.png')
