"""Shared Flash display lists. Store each cropped part once per character."""
from rig import *
import re,io,sys
sys.path.insert(0,'build/vendor')
import resvg_py
def poses(declare,put,fit,lineup):
    partsByFrame=[]
    frames=[0]
    source=(root/'scripts/customerMC.as').read_text()
    cues={int(n):dict(re.findall(r'this\.(\w+)\.getChildAt\(0\)\)\.gotoAndStop\((\d+)\)',b)) for n,b in re.findall(r'function frame(\d+)\(\)(.*?)(?=internal function|\Z)',source,re.S)}
    keys={}
    for model,base in [(641,'GUEST'),(699,'ALBERTO'),(745,'PENNY')]:
        declare('#define '+base+'_START '+str(len(frames)-1))
        seen={}
        for f,display in enumerate(timeline(model),1):
            if model==641:seen.update(cues.get(f,{}))
            foot=0
            for j,m,n in display:
                # Keep the real cupholder in the customer's tasting and reaction poses.
                if not j or (j==623 and not (435<=f<=816 or 1511<=f<=1570)):continue
                if j==620:foot+=1
                mode={620:'front_shoe' if foot==2 else 'back_shoe',624:'fronthand',619:'backhand',626:'eyes',627:'mouth'}.get(j)
                sub=int(seen.get(mode,1))
                if j in (647,667) and 446<=f<=524:sub=3
                if j in (647,667) and 525<=f<=550:sub=min(14,5+(f-525)//2)
                k=keys.setdefault((j,sub),len(keys))
                a,b,x,c,d,y=m[:2].flatten()
                row=(k,round(a*4096),round(b*4096),round(c*4096),round(d*4096),round(x*16),round(y*16))
                assert max(map(abs,row))<32768
                partsByFrame.append('{%d,%d,%d,%d,%d,%d,%d}'%row)
            frames.append(len(partsByFrame))
    assert frames[-1]<65536
    declare('#define CUP_ANCHOR '+str(keys[(623,1)]))
    declare('static const unsigned short offsets[]={'+','.join(map(str,frames))+'};')
    declare('static const struct Placement {short key,a,b,c,d,x,y;} placements[]={\n'+',\n'.join(partsByFrame)+'};')
    cache={}
    def piece(i,f):
        if not i:return 0
        if (i,f) in cache:return cache[i,f]
        if i in sprites:
            p=sprites[i]/('%d.png'%f)
            if not frame_exists(p):return piece(i,1)
            a=Image.open(open_sprite(p)).convert('RGBA')
        else:
            a=Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_path=str(root/'shapes'/('%d.svg'%i))))).convert('RGBA')
        crop=a.getbbox()
        if not crop:return 0
        x,y,_,_=bounds(i)
        a=a.crop(crop)
        ix=put(fit(a,max(1,round(a.width*.5)),max(1,round(a.height*.5))))
        info.append('{%d,%d,%d}'%(ix,round(x+crop[0]),round(y+crop[1])))
        cache[i,f]=len(info)-1
        return cache[i,f]
    info=['{0,0,0}']
    for i in (636,640):
        idx=[piece(i,f) for f in range(1,4)]
        declare('static const unsigned short prop%d[]={'%i+','.join(map(str,idx))+'};')
    lookup=[]
    for who in [n.replace('AlbertoOrPenny','Penny') for n in lineup]+['Alberto']:
        row=[]
        for j,f in keys:
            if j in parts:i=names.get('customer_'+who+'_'+parts[j])
            elif j in (623,647,667):i=None
            else:i=j
            row.append(piece(i,f))
        lookup.append(row)
    for hat in ['visor','sundaehat','strawhat','captainhat','chefhat','piratehat','viking','crown']:
        row=lookup[0][:]
        for (j,f),k in keys.items():
            if j in (647,667):row[k]=piece(names['hat_'+hat+('_back' if j==647 else '_front')],f)
        lookup.append(row)
    declare('static const struct Part {short image,x,y;} part[]={'+','.join(info)+'};')
    declare('static const unsigned short costumes[][%d]={'%len(keys)+',\n'.join('{'+','.join(map(str,v))+'}' for v in lookup)+'};')
    print('Animation placements',len(partsByFrame),'textures',len(info))
