"""Selected stage layers and animation strips from the supplied Flash library."""
from rig import *
from PIL import ImageOps,ImageDraw
import base64,re,io
def scenes(declare,label,put,sprite,fit,limit,pic,delta):
    label('ANNOUNCE')
    for i in [2178,2193,2227]:
        raw=(root/'shapes'/('%d.svg'%i)).read_text()
        a=Image.open(io.BytesIO(base64.b64decode(re.search('base64,([^"]+)',raw)[1]))).convert('RGBA')
        a=fit(a,320,181)
        d=ImageDraw.Draw(a)
        d.ellipse((86,16,234,164),fill='white')
        d.ellipse((129,130,191,142),fill='#cbcbcb')
        put(a)
    label('ANNOUNCE_TITLE')
    for i in [2187,2223,2240]:put(limit(sprite(i),290,42))
    label('UNLOCK_ICON')
    labels=[v.rstrip(b'\0').decode() for k,v in tags(entries[2215][1],4) if k==43]
    data=(root/'scripts/iceGame/data/UserData.as').read_text()
    for key in re.findall(r'"([a-z]+)"',re.search(r'this.toppingIndexes = \[(.*?)\]',data)[1])[13:]:
        a=sprite(2215,1+labels.index(key),False).crop((0,3600,324,3866))
        put(limit(a.crop(a.getbbox()),112,112))
    label('SEALS')
    for f in [1,2,3]:put(limit(sprite(1042,f),47,47))
    label('SPARKS')
    # Trim transparent margins. Retain the registration point for each frame.
    declare('static const unsigned char perfectOffset[32][2]={')
    for f in range(1,33):
        a=fit(sprite(1007,f,False),81,78)
        box=a.getbbox() or (0,0,1,1)
        declare('{%d,%d},'%box[:2])
        put(a.crop(box))
    declare('};')
    # Keep the authoring canvas and registration for the seven falling poses.
    label('FALL')
    for i in [4871,4937,4823,4799,4776,4740,4862,4901]:
        for f in range(1,8):
            a=sprite(i,f,False)
            put(fit(a,round(a.width/2),round(a.height/2)))
    # MixSyrup switches from "fall" to "land" at frame five. Center-crop
    # to the cup and keep the original baseline, dropping unused transparent rows.
    label('SQUIRT')
    for i in [4467,4443,4490,4420,4542,4518]:
        for f in range(1,25):
            a=sprite(i,f,False)
            box=a.getbbox()
            w=min(60,max(130-box[0],box[2]-130,2)) if box else 2
            a=a.crop((130-w,box[1] if box else 108,130+w,110))
            put(fit(a,w,max(1,round(a.height/2))))
    label('ICE_FLOW')
    for f in range(1,49,2):
        a=sprite(814,f,False).crop((4,197,38,412))
        put(fit(a,17,108))
    label('GULL')
    for f in range(1,62):put(fit(sprite(4564,f,False),16,7))
    label('FRONDS')
    for f in range(1,37,3):put(fit(ImageOps.mirror(sprite(4352,f,False)),104,61))
    label('OPEN_LIGHT')
    for f in [1,60]:put(limit(sprite(4626,f),38,19))
    label('SURF')
    for i in (4585,4602,4615):put(limit(sprite(i),23,42))
    # endofday_taco_holder: keep the Flash pour, toppings, and cherry bounce.
    # Save just the changed pixel spans, in display order, after removing
    # the authoring text fields. The player draws their actual daily scores.
    report=list(timeline(775))
    assert len(report)==191
    declare('static const short reportMotion[][3]={')
    for display in report:
        fields={j:m for j,m,_ in display}
        dx=round((fields[646][0,2]-234)*.466)
        count=sum(fields[j][0,2]<500 for j in (748,750,752,754,756,758))
        dy=round((fields[758][1,2]-65)*.466)
        declare('{%d,%d,%d},'%(dx,count,dy))
    declare('};')
    label('DAY_GLASS')
    last=np.zeros(123*199,dtype='u2')
    quality=sprite(775,113,False).crop((90,598,230,680))
    for f in range(14,141):
        a=sprite(775,f,False).crop((28,445,292,871))
        if f>=114:a.paste(quality,(62,153))
        for cue,y in [(35,355),(44,330),(55,306),(65,282),(75,258)]:
            if f<cue:break
            for v in range(y-12,y+12):
                inset=round(29+(v-247)*.163)
                a.paste((250,248,245,255),(inset,v,264-inset,v+1))
        rgba=np.asarray(fit(a,123,199),dtype='u2')>>4
        now=(rgba[:,:,0]|(rgba[:,:,1]<<4)|(rgba[:,:,2]<<8)|(rgba[:,:,3]<<12)).ravel()
        now[now<4096]=0
        # Ignore low-bit shimmer in unchanged glass, retaining 4-bit colours.
        changed=np.flatnonzero((now^last)&0xfeee)
        words=[]
        if len(changed):
            cuts=np.flatnonzero(np.diff(changed)>3)
            starts=np.r_[changed[0],changed[cuts+1]]
            ends=np.r_[changed[cuts]+1,changed[-1]+1]
            for start,end in zip(starts.tolist(),ends.tolist()):
                words.extend([start,end-start])
                words.extend(now[start:end].tolist())
                last[start:end]=now[start:end]
        delta(words)
    # ToppingScreen.showBins / hideBins. Keep every other animation frame
    # at 4 bits per pixel with a local palette. The resting art stays full size.
    label('BIN_CLOSED')
    put(fit(sprite(515,38),50,24))
    label('BIN_LIDS')
    for symbol in (515,510,461,467,473,492,487,504,499,480):
        box=sprite(symbol,18,False).getbbox()
        for f in (*range(2,18,2),*range(26,39,2)):
            frame=fit(sprite(symbol,f,False).crop(box),36,28)
            indexed=frame.quantize(colors=16,method=Image.Quantize.FASTOCTREE)
            keys=np.asarray(indexed).ravel().astype('u2')
            a=np.asarray(indexed.convert('RGBA'),dtype='u2').reshape(-1,4)>>4
            palette=np.zeros(16,dtype='u2')
            palette[keys]=a[:,0]|(a[:,1]<<4)|(a[:,2]<<8)|(a[:,3]<<12)
            body=keys[0::4]|(keys[1::4]<<4)|(keys[2::4]<<8)|(keys[3::4]<<12)
            delta(np.concatenate((palette,body)))
    label('DAY_BACK')
    put(fit(sprite(645),120,50))
    label('CLOSING')
    for f in [1,5,9,12,14,16,17,18,19,20]:put(fit(sprite(2446,f),55,79))
    label('CLOSER_SIGN')
    for f in (1,2):put(limit(sprite(1676,f),90,18))
    label('MOLDING')
    for f in range(1,20):
        a=sprite(2470,f,False)
        put(fit(a,240,53))
    declare('static const short morning[][21]={')
    for display in timeline(4635):
        row=[]
        for i,m,n in display:
            if i not in [4564,699,641]:continue
            x,y=(m@np.array([79,323,1]))[:2] if i!=4564 else m[:2,2]
            row.extend([round(x*.75),round(y*272/480),round(m[0,0]*187)])
        declare('{'+','.join(map(str,row))+'},')
    declare('};')

