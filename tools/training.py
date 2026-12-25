"""Read the numbered training timeline, localized fields and control constants."""
import re,json
from rig import *
def training(declare,label,put,sprite,fit):
    frames=list(timeline(5070))
    assert len(frames)==42
    # Markers, blank transitions and mouse-only gestures get PSP button prompts.
    def field(j):
        raw=(root/'texts'/('%d.txt'%j)).read_text()
        return re.sub(r'\s+([.!?,])',r'\1',' '.join(raw.replace('--- RECORDSEPARATOR ---',' ').split()))
    prompts={
        6:"Take the customer's order.",
        8:"The ticket line stores orders. Square switches between your tickets.",
        10:"The side hook shows the current ticket. Read it from the bottom up.",
        11:"Watch the meter on the machine! Press X when the needle is centered.",
        14:"Press X in the middle to add strawberries.",
        17:"Press X in the middle to add vanilla syrup.",
        19:"Choose an empty blender and press X to put the sundae on it.",
        21:"The sundae is blended enough! Press X to move it to the Topping Station.",
        22:"Add toppings in the order shown on the ticket. Start with Whipped Cream.",
        23:"Keep holding X and move left and right until the cream stops spraying.",
        24:"Use Up or Down to choose Chocolate Syrup, then hold X to pour.",
        26:"Use Up or Down to choose Sprinkles, then hold X to pour.",
        28:"This order needs three cherries. Place one on the left, one in the center and one on the right.",
        29:"Press Select to finish the row of cherries.",
        30:"Match the ticket to the sundae and press X to deliver it!",
        35:"Hold Circle to boost the blender. "+field(5054),
        40:field(5066)+" Press Square to open your inventory and choose an item.",
    }
    declare('static const char *const lessons[]={ "",')
    for k,layers in enumerate(frames,1):
        texts=[field(j) for j,m,_ in layers if 4976<=j<=5069 and j not in sprites and (root/'texts'/('%d.txt'%j)).exists() and not re.match(r'^\d\.',field(j))]
        message=prompts.get(k,' '.join(texts))
        declare(json.dumps(message)+',')
    declare('};')
    label('GUIDE_BUBBLE')
    put(fit(sprite(5029),295,81))
    label('GUIDE_RING')
    put(fit(sprite(5000),42,42))
    label('GUIDE_WIDE')
    put(fit(sprite(4974),310,65))
    label('GUIDE_ARROW')
    put(fit(sprite(5011),31,21))
    # Store a settled speech balloon plus each frame's bounds instead of
    # putting 38 nearly identical textures on the PSP-1000 heap.
    label('SPEECH')
    for idx in [4708,4705]:
        put(fit(sprite(idx,19),112,80))
    declare('static const unsigned char balloon[2][19][4]={')
    for idx in [4708,4705]:
        boxes=[sprite(idx,f,False).getbbox() for f in range(1,20)]
        declare('{'+','.join('{%d,%d,%d,%d}'%b for b in boxes)+'},')
    declare('};')
    # Keep ten fill levels. The bounce scales this one texture about its base.
    label('JAR_FILL')
    jar=sprite(989)
    glass=np.asarray(jar).astype('i2')
    for f in range(1,11):
        coins=sprite(986,f,False)
        overlay=Image.new('RGBA',jar.size)
        overlay.alpha_composite(coins,(2,26))
        # Only the clear glass transmits the coin colour. Keep the paper label intact.
        alpha=np.asarray(overlay.getchannel('A')).astype('u2')
        alpha=np.where((glass[:,:,0]-glass[:,:,2]<12)&(glass[:,:,0]>160),alpha*135//255,0)
        overlay.putalpha(Image.fromarray(alpha.astype('u1')))
        put(fit(Image.alpha_composite(jar,overlay),49,67))
    # MixScreen runs the 40-frame colour changes on the rotating dial.
    label('DIAL')
    for f in range(1,41):
        put(fit(sprite(2127,f),12,12))
    declare('static const short dialAngles[72][2]={'+','.join(
        '{%d,%d}'%(round(256*np.cos(t)),round(256*np.sin(t)))
        for t in np.deg2rad(np.arange(0,360,5)))+'};')
    label('PUFF')
    put(fit(sprite(2165),24,27))
    declare('static const struct Puff {short x,y,size;} smoke[112][7]={')
    for layers in timeline(2166):
        row=[]
        for i,m,_ in layers:
            assert i==2165
            row.append('{%d,%d,%d}'%(round(m[0,2]*0.6),round(m[1,2]*0.6),
                      max(1,round(24*np.linalg.norm(m[:2,0])))))
        assert len(row)<=6
        declare('{'+','.join(row+['{0,0,0}'])+'},')
    declare('};')
    # Script values are resolved at build time. Abort on an incompatible export.
    for folder,stem,fields in [
        ('screens','BuildScreen','meterRange meterMaxSpeed meterMinSpeed meterSpeedFrameDecay'),
        ('screens','OrderScreen','orderLineTargetX orderLineTargetY waitLineTargetX waitLineTargetY leaveLineTargetX leaveLineTargetY customerSpacing offScreenX forceCustomerDelay clickForceCustomerDelay clicksToForce'),
        ('screens','GiveOrderScreen','idealWaitBeforeOrder idealWaitForOrderBuffer waitLookMax waitBubblesMax waitReactMax waitTipMax waitTipTotalMax waitEndingMax closerCutoff maxTip extraTipPerBadge extraTipForRibbon'),
        ('screens','TakeOrderScreen','seal0Spacing seal1Spacing seal2Spacing seal3Spacing shorterTimingSpacing'),
        ('models','Customer','walkSpeed'),
        ('screens','MixScreen','boostMax checkBurnoutFrame'),
        ('models','Cup','OFFSET_FILL_RANGE TARGET_FILL_SMALL TARGET_FILL_MEDIUM TARGET_FILL_LARGE TOTAL_TIME_BLENDING TIME_DIVISIONS'),
        ('managers','CustomerManager','firstSpawnTiming')]:
        src=(root/'scripts/iceGame'/folder/(stem+'.as')).read_text()
        for key in fields.split():
            value=re.search(r'\b'+key+r':Number = (\d+);',src)[1]
            declare('#define AS_'+key+' '+value)
    for i in [641,699]:
        pos=1
        for k,v in tags(entries[i][1],4):
            if k==43:
                name=v.rstrip(b'\0').decode().replace(' ','_')
                declare('#define '+('Guest_' if i==641 else 'Worker_')+name+' '+str(pos))
            if k==1:pos+=1
