"""像素画小工具：平滑曲线、粗细渐变的线条，按左上打光一层层叠"""
import math
from PIL import Image
H=lambda c:tuple(int(c[i:i+2],16) for i in(1,3,5))+(255,)
N=72;LINE='#33262f'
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
