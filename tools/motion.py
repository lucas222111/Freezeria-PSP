"""Extract animation tracks once, keeping the expensive display lists off the PSP."""
from rig import *

def motion(declare,label,put,sprite,fit,limit):
    def track(name, rows):
        declare('static const short %s[][%d]={'%(name,len(rows[0])))
        for row in rows:
            assert len(row)==len(rows[0]) and all(-32768<=x<=32767 for x in row)
            declare('{'+','.join(str(round(x)) for x in row)+'},')
        declare('};')

    # The moving white highlights are clipped to the logo by the Flash mask.
    rows=[]
    for display in timeline(4358):
        row=[round(m[0,2]*368/526) for i,m,_ in display if i==4355]
        assert len(row)<=3
        rows.append((row+[-100,-100,-100])[:3])
    track('shine',rows)
    track('daySlider',[[round((d[0][1][1,2]-10)*.64)] for d in timeline(4633)])
    track('announceMove',[[round(d[0][1][1,2]*.57) if d else -120] for d in timeline(2188)])
    track('chooseMove',[[round((d[0][1][0,2])*.65),round((d[1][1][0,2]-200)*.65)]
                        for d in list(timeline(4330))[:14]])

    # BuildScreen meter rewards and the end-of-day star clusters. These are
    # sprite positions from the library, relative to their authoring origin.
    def particles(symbol,key,name,x,y,scale,count,frames):
        rows=[]
        for display in list(timeline(symbol))[:frames]:
            row=[]
            for i,m,_ in display:
                if i!=key:continue
                row.extend([(m[0,2]-x)*scale,(m[1,2]-y)*scale,
                            20*scale*np.linalg.norm(m[:2,0])])
            assert len(row)<=count*3
            rows.append(row+[0]*(count*3-len(row)))
        track(name,rows)
    particles(431,430,'meterStars',30,15,1,30,18)
    particles(431,421,'meterCoins',30,15,.72,4,30)
    particles(787,430,'awardStars',436,128,.48,30,19)
    track('bonusSize',[[round(m[0,0]*100) for j,m,_ in d if j in (423,427)]
                       for d in list(timeline(431))[:32]])
    label('BONUS_SHAPE')
    put(sprite(423))
    for f in range(1,4):put(sprite(427,f,False))
    label('FLIP_COIN')
    for f in range(1,7):put(fit(sprite(421,f,False),19,20))
    label('BELL_RING')
    for f in range(1,22):put(fit(sprite(2151,f,False),23,20))
    label('STAR_TWEEN')
    for symbol,size in [(1030,18),(1034,40)]:
        for f in range(1,11):put(fit(sprite(symbol,f,False),size,size))

    # GiveOrderScreen selects a one-to-five coin clip from the customer grade.
    # Registration points are in the jar's local space. Zero pairs mean no coin.
    rows=[]
    for symbol in range(991,996):
        clip=list(timeline(symbol))
        assert len(clip)==26
        for display in clip:
            row=[]
            for i,m,_ in display:
                if i==421:row.extend([(m[0,2]-11)*.82,m[1,2]*.465])
            assert len(row)<=10
            rows.append(row+[0]*(10-len(row)))
    track('tipDrops',rows)
    track('jarBounce',[[m[0,0]*49,m[1,1]*67,(m[1,2]-95)*.7]
                       for display in timeline(990) for i,m,_ in display if i==989])
    track('tipBurst',[[0 if m[0,2]>200 else m[0,0]*100,
                        (m[0,2]+52*m[0,0]-52)*.76,(m[1,2]+37*m[1,1]-37)*.76]
                      for display in timeline(1002) for i,m,_ in display if i==999])

    # The score bubbles share a single reveal cue starting on frame 70.
    rows=[]
    for display in list(timeline(1020))[69:]:
        layers={i:m for i,m,_ in display}
        rows.append([(layers[i][1,2]-204)*.47 for i in (1019,1016,1013,1010)])
    track('scoreMotion',rows)
    for key,symbol in [('medalMotion',1043),('ribbonMotion',1046),('checkMotion',2237)]:
        rows=[]
        for d in timeline(symbol):
            m=d[0][1]
            rows.append([0 if m[0,2]>300 else round(100*m[0,0]),round(m[1,2])])
        track(key,rows)


    # Use the dispenser's original release, overshoot and settle motion.
    for symbol,key,first,last in [(320,'iceDrop',0,18),(373,'dispenserDrop',20,38)]:
        d=list(timeline(symbol))[first:last]
        y=d[-1][0][1][1,2]
        track(key,[[(f[0][1][1,2]-y)*.5] for f in d])
    label('FRESH_CREAM')
    for symbol in (4958,4752):
        for f in range(1,9):
            put(fit(sprite(symbol,f,False),21,20))
    from toppings import toppings
    toppings(declare,label,put,sprite,fit,limit)
    label('BIN_ACTIVE')
    for symbol in (515,510,461,467,473,492,487,504,499,480):
        for f in (19,20,21,25):
            put(limit(sprite(symbol,f),50,39))

    track('coasterMove',[[d[0][1][0,2]*.75] for d in timeline(2090)])
