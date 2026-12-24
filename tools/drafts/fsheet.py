import sys,math,base64,io
from PIL import Image
S=sys.argv[1];I=lambda p:Image.open(f'{S}/{p}.png').convert('RGBA')
ART={(n,k):Image.open(f'web/art/trek-{n}-{k}.png').convert('RGBA') for n in range(6) for k in('far','mid','near')}
def scene(n,wx):
    f=Image.new('RGBA',(320,180))
    for k,sp in(('far',.12),('mid',.55),('near',1)):
        im=ART[n,k];x=-int(wx*sp%im.width)
        while x<320: f.alpha_composite(im.crop((max(0,-x),0,min(im.width,320-x),180)),(max(0,x),0));x+=im.width
    return f
def shade(f,x,y,w):
    o=Image.new('RGBA',f.size);q=o.load()
    for j in range(-3,4):
        k=int(w*math.sqrt(1-j*j/12));[q.__setitem__((x+i,y+j),(40,16,24,76)) for i in range(-k,k)]
    f.alpha_composite(o)
def at(f,im,x,y,ox,oy,sh=0): 
    if sh: shade(f,x,y,sh)
    L=Image.new('RGBA',(f.width+400,f.height+400));L.alpha_composite(im,(x-ox+200,y-oy+200));f.alpha_composite(L.crop((200,200,200+f.width,200+f.height)))
a=lambda f,n,x,y:at(f,I('fm/a_'+n),x,y,36,66,13);big=lambda f,n,x,y,w:at(f,I('fm/'+n),x,y,105,160,w);cat=lambda f,n,x,y:at(f,I('hu/'+n),x,y,42,65,13);fr=lambda f,i,x,y,s=8:at(f,I(f'fm/f{i}'),x,y,16,29,s)
A1=scene(1,40);cat(A1,'csit',80,152);a(A1,'wave',145,152);fr(A1,1,205,152)
A2=scene(3,150);a(A2,'fish',120,127);fr(A2,6,70,150)
cells=[]
for n in('w0','w1','dig','track','rain'):
    c=Image.new('RGBA',(62,58),(233,211,166,255));a(c,n,34,53);cells.append(c)
B1=scene(2,120);big(B1,'bwalk',150,160,50);fr(B1,3,180,99,0);fr(B1,4,136,131,0);cat(B1,'csit',262,156)
B2=scene(5,40);big(B2,'bloaf',150,160,60);fr(B2,11,86,160);fr(B2,5,171,107,0)
def crop(n,wx,im,x,y,ox,oy,box,sh=0): f=scene(n,wx);at(f,I(im),x,y,ox,oy,sh);return f.crop(box)
C1=scene(5,0);at(C1,I('fm/d_wing'),150,66,42,42);C1=C1.crop((70,0,230,120))
C2=scene(4,30);at(C2,I('fm/d_fish'),150,116,42,50);C2=C2.crop((70,40,230,160))
C3=scene(2,30);at(C3,I('fm/d_leaf'),150,150,42,65,13);C3=C3.crop((70,60,230,180))
def b(im,k): q=io.BytesIO();im.convert('RGB').resize((im.width*k,im.height*k),0).save(q,'PNG');return f'<img src="data:image/png;base64,{base64.b64encode(q.getvalue()).decode()}">'
o='''<meta charset=utf-8><style>body{margin:0;width:1360px;background:#fffaf0;color:#33241c;font:20px sans-serif;padding:28px;box-sizing:border-box}h2{margin:30px 0 12px;font-size:28px}h2:first-child{margin-top:0}.r{display:flex;gap:12px;margin-bottom:12px}img{display:block;border:3px solid #7b4a2b;image-rendering:pixelated}figure{margin:0}figcaption{margin-top:6px;text-align:center}</style>'''
o+=f'<h2>甲　站起来的猫</h2><div class=r>{b(A1,2)}{b(A2,2)}</div><div class=r>{"".join(b(c,4) for c in cells)}</div>'
o+=f'<h2>乙　变成大猫</h2><div class=r>{b(B1,2)}{b(B2,2)}</div>'
o+='<h2>丙　到哪儿变成哪儿的样子</h2><div class=r>'+''.join(f'<figure>{b(c,2)}<figcaption>{t}</figcaption></figure>' for c,t in((C1,'星星山：长翅膀'),(C2,'海滩：鱼尾巴'),(C3,'松林：树叶披风和橡果帽')))+'</div>'
open(S+'/forms.html','w').write(o)
