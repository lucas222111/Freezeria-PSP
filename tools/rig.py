"""Read placement and registration data from the exported SWF library."""
from pathlib import Path
from functools import lru_cache
import numpy as np
from PIL import Image
root=Path("Papa's Freezeria")
sprites={int(p.name.split('_')[1]):p for p in (root/'sprites').iterdir() if p.name.startswith('DefineSprite_')}
import sys
if sys.platform=='emscripten':
    from browser import open_sprite, SPRITES
    def frame_exists(path):
        return str(path) in SPRITES
else:
    def open_sprite(path):
        return path
    def frame_exists(path):
        return path.exists()
def u(b,p=0): return int.from_bytes(b[p:p+2],'little')
def tags(b,p):
    while p<len(b):
        n=u(b,p);p+=2
        l=n&63
        if l==63:l=int.from_bytes(b[p:p+4],'little');p+=4
        yield n>>6,b[p:p+l]
        p+=l
class Bits:
    def __init__(self,b):
        self.s=''.join(format(n,'08b') for n in b[:40])
    def take(self,n=1,signed=False):
        a,self.s=self.s[:n],self.s[n:]
        return int(a or '0',2)-(1<<n if signed and a.startswith('1') else 0)
    def pair(self):
        n=self.take(5)
        return self.take(n,True),self.take(n,True)
    def mat(self):
        a,d=self.pair() if self.take() else (65536,65536)
        b,c=self.pair() if self.take() else (0,0)
        x,y=self.pair()
        return np.array([[a/65536,c/65536,x/20],[b/65536,d/65536,y/20],[0,0,1]])
swf=(root/'scripts/_assets/assets.swf').read_bytes()
entries={u(b):(k,b) for k,b in tags(swf,21) if k in [2,22,32,83,39,6,21,35,20,36,46,84]}
def timeline(i):
    k,b=entries[i]
    obj={}
    for code,v in tags(b,4):
        if code==1:
            yield [v for z,v in sorted(obj.items())]
        if code==28:obj.pop(u(v),None)
        if code not in (26,70):continue
        flags=v[0];p=1+(code==70)
        z=u(v,p);p+=2
        old,m,name=obj.get(z,(0,np.eye(3),''))
        if flags&2:old=u(v,p);p+=2
        if flags&4:m=Bits(v[p:]).mat()
        if flags&32:name=v.rstrip(b'\x00').split(b'\0')[-1]
        obj[z]=(old,m,name)
def children(i,frame=1):
    return next(v for k,v in enumerate(timeline(i),1) if k==frame)
@lru_cache(None)
def bounds(i):
    k,b=entries[i]
    if k==39:
        series=[]
        for f in range(1,u(b,2)+1):
            for j,m,_ in children(i,f):
                if not j:continue
                x,y,X,Y=bounds(j)
                series.extend((m@np.array([[x,X,x,X],[y,y,Y,Y],[1]*4]))[:2].T)
        if not series:return (0,0,0,0)
        return (*np.min(series,axis=0),*np.max(series,axis=0))
    bits=Bits(b[2:])
    n=bits.take(5)
    x,X,y,Y=[bits.take(n,True)/20 for _ in range(4)]
    return x,y,X,Y
parts={616:'back_hair',617:'upperarm',618:'forearm',619:'hand2',620:'foot',621:'body',622:'neck',624:'hand',625:'head',626:'eyes',627:'mouth',628:'hair'}
names={p.name.split('_',2)[2]:i for i,p in sprites.items() if p.name.count('_')>=2}
def customer(name,mood=0):
    out=Image.new('RGBA',(450,490))
    for j,m,_ in children(641,1):
        if j not in parts:continue
        key='customer_'+name+'_'+parts[j]
        if key not in names: continue
        i=names[key]
        f=[1,11,6][mood] if j==627 else 1
        p=sprites[i]/('%d.png'%f)
        if not p.exists():p=sprites[i]/'1.png'
        a=Image.open(p).convert('RGBA')
        x,y,X,Y=bounds(i)
        t=m.copy()
        t[:2,2]+=np.array([145,130])+m[:2,:2]@np.array([x,y])
        if j in (617,618,619) and t[0,1]:
            layer=a.transform(out.size,Image.Transform.AFFINE,np.linalg.inv(t)[:2].flatten(),Image.Resampling.BICUBIC)
            out.alpha_composite(layer)
        else:out.alpha_composite(a,tuple(np.rint(t[:2,2]).astype(int)))
    return out.crop(out.getbbox())
