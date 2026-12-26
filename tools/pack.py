"""Build the PSP's texture, font, recipe and audio tables from the local export."""
from rig import *
import re, subprocess, sys
from PIL import ImageFont,ImageDraw
Path('build').mkdir(exist_ok=True)
out=Path('release/PSP/GAME/Freezeria')
out.mkdir(parents=True,exist_ok=True)
data=root/'scripts/iceGame/data'
header=open('build/data.h','w')
art=open(out/'shop.dat','wb')
table=[]
def declare(s): print(s,file=header)
def label(s):
    global compact
    if s in ("RAIL","DIALOGUE"):compact=True
    if s in ("PANORAMA","MIXROOM"):compact=False
    declare('#define '+s+' '+str(len(table)))
def put(im):
    if len(table)%250==0:print('Textures:',len(table),flush=True)
    table.append((art.tell(),*im.size))
    a=np.asarray(im,dtype=np.uint16)>>4
    art.write((a[:,:,0]|(a[:,:,1]<<4)|(a[:,:,2]<<8)|(a[:,:,3]<<12)).astype('<u2').tobytes())
    if art.tell()%4:art.write(bytes(2))
    return len(table)-1
compact=False
def add(im):
    if compact:return put(im)
    im=im.convert('RGBA')
    table.append((art.tell(),*im.size))
    art.write(im.tobytes())
def pic(i):return Image.open(next((root/'images').glob(str(i)+'.*'))).convert('RGBA')
def sprite(i,f=1,trim=True):
    a=Image.open(open_sprite(sprites[i]/('%d.png'%f))).convert('RGBA')
    return a.crop(a.getbbox()) if trim else a
def fit(a,x,y):return a.resize((x,y),Image.Resampling.LANCZOS)
def limit(a,x,y):
    k=min(x/a.width,y/a.height)
    return fit(a,max(1,round(a.width*k)),max(1,round(a.height*k)))
def mount(bg,a,x,y):bg.alpha_composite(a,(x-a.width//2,y-a.height//2))
logo=pic(55)
bg=pic(48)
bg.alpha_composite(pic(4566))
label('BEACH'); add(fit(bg,480,272))
icon=fit(bg,144,80)
mount(icon,limit(logo,140,58),72,32)
icon.convert('RGB').save('build/icon.png')
label('LOGO');add(fit(logo,368,105))
from stations import stations
stations(add,label,fit,limit,sprite,pic,mount)
compact=True
label('PAPER');add(fit(pic(1139),118,215))
label('MACHINE');add(fit(sprite(317),70,87))
label('TICKET_HOLDER');add(limit(sprite(435),54,79))
label('COIN');add(limit(sprite(421),21,22))
label('STAR');add(limit(sprite(430),18,18))
label('CREAM');add(limit(sprite(4957),20,20))
label('GLASS')
for i,h in zip([289,294,299],[62,83,108]): add(fit(sprite(i),68,h))
label('MIXIN')
for n in range(1,9):add(fit(sprite(1176,n),32,31))
label('SYRUP')
for n in range(1,7):add(fit(sprite(1197,n),32,31))
label('LAYER')
for i in [4864,4930,4816,4792,4769,4733,4854,4894]:add(fit(sprite(i),64,32))
label('TOP')
for i in [542,955,548,4694,2248,4702,514,509,460,466,472,810,4885,4790,4731,4814]:
    a=sprite(i)
    if i in [542,955,548,4694,2248,4702]:a=a.crop((0,0,a.width,int(a.height*.81)))
    add(limit(a,34,34))
label('BITS')
for i in [4760,4928,4841,4892,4767]:add(limit(sprite(i),6,6))
compact=False
from interface import interface
interface(add,label,fit,limit,sprite,pic,mount)
label('CAST')
cs=(data/'CustomerData.as').read_text()
lineup=re.search(r'customersIncluded = \[(.*?)\]',cs)[1].replace('Customer','').split(',')
def recipe(c):
    s=(data/'customers'/('Customer'+c+'.as')).read_text()
    def idx(key,li,default=0):
        v=re.search('CustomerOrder.'+key+r'_([A-Z_]+)',s)
        return li.split().index(v[1]) if v else default
    name=re.search('customerName = "(.*?)"',s)[1].replace('AlbertoOrPenny','Penny')
    size=idx('SIZE','SMALL MEDIUM LARGE')
    mix=idx('MIXABLE','PBCUPS STRAWBERRIES MARSHMALLOWS OREOBITS COOKIEDOUGH BLUEBERRIES MNMS PINEAPPLE')
    syrup=idx('SYRUP','CHOCOLATE STRAWBERRY MINT BANANA VANILLA RAINBOW')
    blend=idx('MIX','CHUNKY MEDIUM SMOOTH',1)
    toppings='WHIPPEDCREAM CHOCOLATECREAM CHOCOLATE_SAUCE STRAWBERRY_SAUCE BUTTERSCOTCH_SAUCE BLUEBERRY_SAUCE CHIPS SPRINKLES MINTS NUTS COCONUT'.split()
    row=sorted([toppings.index(t) for t in re.findall('CustomerOrder.TOPPING_([A-Z_]+)',s)],key=lambda v: v//2 if v<2 else 1 if v<6 else 2)
    place=[]
    for g in re.findall(r'addPlaceables\((.*?)\)',s):
        for item in g.split(','):
            place.append(-1 if item=='""' else 11+'CHERRY OREO COOKIE BANANA GUMMIES'.split().index(item.split('_')[-1]))
    assert len(place)<=6 and len(row)<=4
    return '{"%s",%d,%d,%d,%d,%d,{%s},%d,{%s}}'%(name,size,mix,syrup,blend,len(row),','.join(map(str,row)),len(place),','.join(map(str,place or [-1])))
declare('static const Recipe recipes[] = {\n'+',\n'.join(map(recipe,lineup))+',\n'+recipe(lineup[7]).replace('Penny','Alberto')+'};')
from catalog import catalog
from poses import poses
print('Base',art.tell())
catalog(declare,label,put,sprite,fit,limit,pic)
print('Decor',art.tell())
poses(declare,put,fit,lineup)
from scenes import scenes
def delta(words):
    # Each entry reuses Image.offset. Width is the count of 16-bit words.
    table.append((art.tell(),len(words),1))
    art.write(np.asarray(words,dtype='<u2').tobytes())
    if art.tell()%4:art.write(bytes(2))
scenes(declare,label,put,sprite,fit,limit,pic,delta)
print('Textures',art.tell())
ranks=re.search(r'this.rankTitles = (\[.*?\])',(data/'UserData.as').read_text())[1]
declare('static const char *const ranks[] = {'+ranks[1:-1]+'};')
from training import training
training(declare,label,put,sprite,fit)
from motion import motion
motion(declare,label,put,sprite,fit,limit)
label('FONT')
for face,sz in [(16,12),(1021,14),(1021,20),(16,11)]:
    font=ImageFont.truetype(str(next((root/'fonts').glob(str(face)+'_*.ttf'))),sz)
    for i in range(32,127):
        c=chr(i)
        tile=Image.new('RGBA',(max(2,round(font.getlength(c))),sz+5))
        ImageDraw.Draw(tile).text((0,sz),c,fill='white',font=font,anchor='ls')
        table.append((art.tell(),*tile.size))
        art.write(tile.getchannel('A').tobytes())
if art.tell()%4:art.write(bytes(4-art.tell()%4))
declare('static const Image images[] = {'+','.join('{%d,%d,%d}'%r for r in table)+'};')
audio=[5162,5281,5169,5277,5272,5282,5170,5268,5298,5289,5278,5283,5292,5167,5297,5270,5217,5262,5260,5271,5280,5295,5293,5166,5291,5284,5165,5163,5168,5273,5299,5300,5301,5274,5261,5263,5294,5296,5269,5164,5216,5290]
declare('static const Sound sounds[] = {')
print('Audio',flush=True)
for i in audio:
    p=next((root/'sounds').glob(str(i)+'_*.mp3'))
    if sys.platform == 'emscripten':
        pcm=Path('build/%d.pcm'%i).read_bytes()
    else:
        pcm=subprocess.check_output(['ffmpeg','-v','error','-i',str(p),'-ar','11025','-ac','1','-f','s16le','-'])
    declare('{%d,%d},'%(art.tell(),len(pcm)//2))
    art.write(pcm)
declare('};')
declare('#define DATA_SIZE '+str(art.tell()))
print('Total resident pack',art.tell())
assert art.tell()<16.80*1024*1024, "Export exceeds the PSP-1000 memory budget"
art.close()
from mixing import pack_mixing
print('Blend',flush=True)
pack_mixing(declare, sprite)
# Capture the original camera timeline. Only one panel needs to be resident.
scenes=[1386,1399,1402,1408,1415,1426,1434,1441,1445,1449,1453,1457,1459,1461,1464,1468]
declare("static const short camera[][5] = {")
last=None
for layers in timeline(1471):
    for j,m,name in layers:
        if j not in scenes:continue
        a,b,c,d=bounds(j)
        last=(scenes.index(j),round((m[0,2]+a*m[0,0])*362/640),round((m[1,2]+b*m[1,1])*272/480),
              round((c-a)*m[0,0]*362/640),round((d-b)*m[1,1]*272/480))
    declare("{%d,%d,%d,%d,%d},"%(last or (0,0,0,362,244)))
declare("};")
print('Intro',flush=True)
with open(out/'intro.dat','wb') as f:
    for j in scenes:
        for worker in [2,1]:
            f.write(fit(sprite(j,worker,False),362,272).tobytes())
header.close()
