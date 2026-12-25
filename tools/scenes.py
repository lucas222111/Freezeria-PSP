"""Selected stage layers and animation strips from the supplied Flash library."""
from rig import *
from PIL import ImageOps,ImageDraw
import base64,re,io
def scenes(declare,label,put,sprite,fit,limit,pic):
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
    label('DAY_GLASS')
    # Drop authoring-time text fields. The C renderer prints the current scores.
    for f in [14,43,70,92,110]:
        a=sprite(775,f,False).crop((28,445,292,871))
        if f>20:
            for y in range(247,367):
                dx=round(29+(y-247)*.163)
                if y>= {43:310,70:252,92:246,110:246}[f]:
                    a.paste((250,248,245,255),(dx,y,264-dx,y+1))
        put(fit(a,123,199))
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

