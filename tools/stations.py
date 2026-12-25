"""Compile station art from the export."""
from PIL import Image,ImageDraw,ImageOps
def stations(add,label,fit,limit,sprite,pic,mount):
    # Interior: wallpaper and flooring behind the masked windows from the SWF.
    lobby=Image.new('RGBA',(480,272))
    a=sprite(2472,1,False)
    a=a.crop((137,628,845,917))
    for box in [(41,79,137,284),(217,72,488,284),(568,79,667,284)]:
        l,t,r,b=box
        patch=a.crop(box)
        # Keep frame bevel and glass, excluding blue mask.
        from numpy import array
        pixels=array(patch)
        pixels[(pixels[:,:,0].astype(int)+28<pixels[:,:,1].astype(int))&(pixels[:,:,2]>185),3]=0
        lobby.alpha_composite(fit(Image.fromarray(pixels),(r-l)*480//708,(b-t)*145//289),(l*480//708,t*145//289))
    d=ImageDraw.Draw(lobby)
    for y,c in enumerate(['#7531a1','#ecb9ff','#b872dc','#8436ba','#6d309d','#583074']):
        d.line((0,142+y,480,142+y),fill=c)
    for y,c in enumerate(['#909093','#fafafa','#fff','#dbdbdb','#bbb','#919194','#616166','#333']):
        d.line((0,225+y,480,225+y),fill=c,width=1)
    # Both layouts come from the Flash export. Draw a compact hanger for
    # the optional handheld layout, reusing its steel mixer and coaster.
    label('BACKGROUND')
    for a in [lobby,pic(275),pic(2076),pic(439)]:
        add(fit(a,480,272))
    rail=Image.new('RGBA',(480,38))
    d=ImageDraw.Draw(rail)
    d.rounded_rectangle((-4,-8,484,14),radius=8,fill='#313135',outline='#15151b',width=2)
    d.line((1,11,480,11),fill='#626266',width=2)
    label('RAIL');add(rail)
    label('MOTOR');add(fit(sprite(2132).crop((75,0,171,106)),66,41))
    label('BASE')
    for n in range(2):
        a=Image.new('RGBA',(68,56))
        d=ImageDraw.Draw(a)
        d.rounded_rectangle((1,10,66,53),12,fill='#aaaab1',outline='#36323b',width=2)
        d.ellipse((2,0,65,23),fill='#e9e9ec',outline='#64646c',width=2)
        d.ellipse((6,3,61,20),fill='#777782',outline='white')
        if n:d.rounded_rectangle((13,27,54,46),5,fill='#ffc029',outline='#713414',width=2)
        add(a)
    label('SWIRL')
    for f in [10,20,30]:add(fit(sprite(2127,f),12,12))
    label('OPEN_SIGN');add(limit(sprite(2445),55,79))
    label('TAKE');add(limit(sprite(2422),85,73))
    label('MIX_PANEL');add(fit(sprite(373),300,147))
    label('SAUCE_PANEL');add(fit(sprite(414),300,147))
    label('SYRUP_TUBE')
    for i in [410,390,405,395,400,385]:
        a=sprite(i)
        # Bright label artwork comes from the ticket at runtime.
        add(fit(a,27,64))
    label('METER');add(fit(sprite(316),118,23))
    label('BINS')
    for i in [515,510,461,467,473,492,487,504,499,480]:add(limit(sprite(i,18),61,47))
    label('BOTTLES')
    for i in [542,955,548,4694,2248,4702]:
        a=sprite(i);add(limit(a.crop((0,0,a.width,int(a.height*.81))),32,68))
    label('RIBBONS')
    for i in [4,5,2,6,3,7]:add(fit(sprite(1148,i),70,16))
    label('CREAM_BROWN');add(fit(sprite(4753,3),20,19))
    label('PLACED')
    for f in range(2,7):add(limit(sprite(1156,f),21,20))
    label('BOTTOM')
    for i in [1,2,3,4]:
        a=sprite(1120).crop((107+(i-1)*105,434,211+(i-1)*105,478))
        if i==1:a.paste(a.crop((29,0,35,44)).resize((29,44)))
        add(fit(a,86,36))
    label('TIPS_JAR');add(limit(sprite(989),54,67))
    label('RIBBON');add(limit(sprite(1045),39,58))
    label('CIRCLE_ICON')
    for j in [1176,1197]:
        for f in range(1,9 if j==1176 else 7):
            a=fit(sprite(j,f),35,35).crop((2,2,33,33))
            mask=Image.new('L',a.size)
            ImageDraw.Draw(mask).ellipse((0,0,30,30),fill=255)
            a.putalpha(mask);add(a)
