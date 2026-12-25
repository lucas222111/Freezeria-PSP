"""Build the dispensing art and CupTopper movement tables from the local SWF export."""
import io
import re
import resvg_py
from rig import root, Image, timeline


def toppings(declare, label, put, sprite, fit, limit):
    scripts = root / 'scripts/iceGame/models/toppings'
    names = ('whippedcream chococream chocotop strawberrytop buttertop blueberrytop '
             'chips sprinkles mints nuts coconut').split()
    defaults = next((root / 'scripts/iceGame').rglob('Topping.as')).read_text()
    rows = []
    sauces = []
    for name in names:
        src = (scripts / ('Topping_' + name + '.as')).read_text()

        def field(key):
            match = re.search(r'this\.' + key + r'\s*=\s*(\d+)', src)
            if not match:
                match = re.search(r'var ' + key + r':Number\s*=\s*(\d+)', defaults)
            return int(match[1])

        rows.append(tuple(field(k) for k in ('capacity', 'dropRate', 'maxSpeed', 'nudgeAmount')))
        colors = re.search(r'this.sauceColors = \[(.*?)\]', src)
        if colors:
            rgb = list(map(int, colors[1].split(',')))
            sauces.append([0xff000000 | (c >> 16) | (c & 0xff00) | ((c & 255) << 16)
                           for c in (rgb[0], rgb[len(rgb)//2], rgb[-1])])
    assert len(sauces) == 4
    declare('static const struct { unsigned char capacity, rate, speed, nudge; } toppingSpec[] = {')
    for row in rows:
        declare('{%d,%d,%d,%d},' % row)
    declare('};\nstatic const Color sauceShades[][3] = {')
    for row in sauces:
        declare('{%d,%d,%d},' % tuple(row))
    declare('};')

    # cup_spoonanimation_151 has independent size tracks. The final
    # three poses tilt into the cream, so store just those and the upright.
    label('SERVING_SPOON')
    for f in (2, 13, 14, 15):
        a = sprite(600, f)
        put(fit(a, round(a.width*.5), round(a.height*.5)))
    declare('static const short spoonMotion[3][16][3] = {')
    for start, stop in ((31, 46), (16, 30), (2, 15)):
        _, y1, _, y2 = sprite(600, stop, False).getbbox()
        stop_y = (y1+y2)/2
        declare('{')
        for frame in range(start, start+16):
            f = min(frame, stop)
            left, top, right, bottom = sprite(600, f, False).getbbox()
            declare('{%d,%d,%d},' % (round((left+right-56)/4),
                                      round((bottom+top-2*stop_y)/4), max(0, f-stop+3)))
        declare('},')
    declare('};')

    label('SQUEEZE')
    for i in (542, 955, 548, 4694, 2248, 4702):
        a = sprite(i, 2)
        # The number under the bottle is a Flash field, not part of the bottle.
        put(limit(a.crop((0, 0, a.width, int(a.height*.81))), 24, 56))

    # Render the actual spoon bowl and handle without Flash's editor mask and
    # placeholder "99". Contents slide behind the front rim as the scoop empties.
    label('SCOOP')
    for i in (4388, 571, 4396, 570):
        path = root / 'shapes' / ('%d.svg' % i)
        a = Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_path=str(path)))).convert('RGBA')
        put(fit(a, round(a.width*.56), round(a.height*.56)))
    label('SCOOP_FILL')
    for f in (1, 2, 3, 5, 4):
        put(fit(sprite(4389, f, False), 28, 17))

    label('CRUMBS')
    starts = [0]
    for symbol in (4760, 4928, 4841, 4892, 4767):
        count = len(list(timeline(symbol)))
        for f in range(1, count+1):
            a = sprite(symbol, f, False)
            put(fit(a, round(a.width*.58), round(a.height*.58)))
        starts.append(starts[-1] + count)
    declare('static const int crumbFirst[] = {%s};' % ','.join(map(str, starts)))
    label('GARNISH_POSE')
    starts = [0]
    for symbol in (810, 4885, 4790, 4731, 4814):
        count = len(list(timeline(symbol)))
        for f in range(1, count+1):
            a = sprite(symbol, f, False)
            put(fit(a, round(a.width*.48), round(a.height*.48)))
        starts.append(starts[-1] + count)
    declare('static const int garnishFirst[] = {%s};' % ','.join(map(str, starts)))
