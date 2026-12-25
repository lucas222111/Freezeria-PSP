"""Compile the shop, badges and their gameplay metadata from the local AS export."""
from rig import *
import csv,json,re
def catalog(declare,label,put,sprite,fit,limit,pic):
    base=root/'scripts/iceGame'
    src=(base/'data/GameData.as').read_text()
    def records(key):
        for row in re.findall('new '+key+r'\((.*?)\)',src,re.S):
            yield next(csv.reader([re.sub(r'\s*\n\s*','',row).replace("\\'","'")]))
    upgrades=list(records('Upgrade'))
    assert len(upgrades)==16
    declare('static const struct {const char *name,*effect; int price;} upgrades[]={')
    for tag,name,cost,effect,*_ in upgrades:
        declare('{%s,%s,%s},'%(json.dumps(name),json.dumps(effect),cost))
    declare('};')
    toppings=json.loads(re.search(r'this.toppingIndexes = (\[.*?\])',(base/'data/UserData.as').read_text())[1])
    def ingredient(x): return (toppings+['chunky','mediumblend','smooth','romano']).index(x)
    label('DECOR')
    declare('static const struct {const char *name,*effect; int price,type,w,h,wait,bonus;} decor[]={')
    items=list(records('FurniData'))
    assert len(items)==102
    for idx,(tag,name,price,effect,desc,kind,*params) in enumerate(items):
        k=['POSTER','FURNI','WALLPAPER','FLOORING'].index(kind.split('_')[-1])
        if k<2:
            w,h,wait=map(int,params[:3])
            a=limit(sprite(names[tag]),w*30,h*20 if k==0 else 130)
        else:
            w,h,wait=1,1,0
            a=fit(sprite(1551 if k==2 else 1566,int(re.search(r'\d+',tag)[0])),62,148 if k==2 else 128)
        bonus=ingredient(params[-1]) if len(params)>4 else -1
        put(a)
        declare('{%s,%s,%s,%d,%d,%d,%d,%d},'%(json.dumps(name),json.dumps(effect),price,k,w,h,wait,bonus))
    declare('};')
    src=(base/'managers/ChallengeManager.as').read_text()
    rows=re.findall(r'new Challenge\(Challenge.(\w+),(\{.*?\})\)',src,re.S)
    assert len(rows)==80
    label('BADGE')
    declare('static const struct {const char *name,*desc;int goal,money,ingredient;} badges[]={')
    for i,(key,line) in enumerate(rows):
        b=json.loads(line.replace("\\'","'"))
        put(fit(pic(1217+2*i),36,36))
        declare('{%s,%s,%d,%d,%d},'%(json.dumps(b['title']),json.dumps(b['description']),b['targetAmount'],b.get('rewardMoney',0),ingredient(b['topping']) if 'topping' in b else -1))
    declare('};')
    label('FLAGS')
    for f in range(1,17):put(fit(sprite(4351,f,False),33,47))
    label('SPINDLE')
    for f in range(1,15):put(fit(sprite(2109,f,False),15,111))
    label('HATICON')
    for tag in ['visor']+[v[0] for v in upgrades[9:]]:
        put(limit(sprite(names['hat_'+tag+'_front']),52,40))
