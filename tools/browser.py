"""Browser-only input and output. The supplied scripts are parsed as text."""
import io, json, re, struct, sys, zipfile, runpy, types
from pathlib import Path
from js import renderShape, sendProgress
from pyodide.ffi import to_js
from tables import convert, SIGNATURE

ROOT = Path("Papa's Freezeria")
BUILD = Path("build")
OUTPUT = Path('release/PSP/GAME/Freezeria')
NEEDED = ('buttons', 'fonts', 'images', 'scripts', 'shapes', 'sounds', 'sprites', 'texts')
SPRITES = {}
archive = None

def read(item):
    if archive:
        return archive.read(item)
    return item.read_bytes()

def open_sprite(path):
    return io.BytesIO(read(SPRITES[str(path)]))

def prepare(paths):
    global archive
    BUILD.mkdir(exist_ok=True)
    if paths is None:
        archive = zipfile.ZipFile('/input/0')
        entries = [(info.filename,info,info.file_size) for info in archive.infolist() if not info.is_dir()]
    else:
        entries = [(name,Path('/input')/str(i),size) for i,(name,size) in enumerate(json.loads(paths))]
    if len(entries)>65000:
        raise ValueError('Select just one export folder with fewer than 65,000 files.')
    suffix = 'scripts/_assets/assets.swf'
    roots = [name[:-len(suffix)] for name,_,_ in entries if name==suffix or name.endswith('/'+suffix)]
    if len(roots)!=1:
        raise ValueError('Select one complete export containing scripts/_assets/assets.swf.')
    prefix = roots[0]
    groups = set()
    total=0
    dirs=set()
    for name,item,size in entries:
        if not name.startswith(prefix):
            continue
        rel=name[len(prefix):]
        components=rel.split('/')
        if components[0] not in NEEDED or len(components)<2:
            continue
        if any(v in ('','.','..') or '\\' in v or ':' in v for v in components):
            raise ValueError('Invalid path in export.')
        groups.add(components[0])
        total+=size
        if size>32*1024**2 or total>1500*1024**2:
            raise ValueError('Export exceeds the build limits. Use a single standard 1x export.')
        dest=ROOT/rel
        if components[0]=='sprites':
            if len(components)==3 and components[-1].endswith('.png'):
                dirs.add(dest.parent)
                SPRITES[str(dest)]=item
        elif re.fullmatch(r'(scripts/.*\.as|scripts/_assets/assets\.swf|shapes/\d+\.svg|texts/\d+\.txt|images/\d+\.(png|jpg)|fonts/(16|1021)_.*\.ttf|sounds/\d+_.*\.mp3|buttons/DefineButton2_\d+/1_up\.png)',rel):
            dest.parent.mkdir(exist_ok=True, parents=True)
            dest.write_bytes(read(item))
    missing=set(NEEDED)-groups
    if missing:
        raise ValueError('Missing export folders: '+', '.join(sorted(missing)))
    for directory in dirs:
        directory.mkdir(exist_ok=True,parents=True)
    for required in ('scripts/customerMC.as','scripts/iceGame/data/CustomerData.as','images/55.png'):
        if not (ROOT/required).exists():
            raise ValueError('Missing '+required+'. Select the full Freezeria Flash export.')
    if not any('DefineSprite_641_' in key for key in SPRITES):
        raise ValueError('Expected numbered DefineSprite folders with PNG frames.')
    from PIL import Image
    with Image.open(next((ROOT/'images').glob('48.*'))) as pic:
        if pic.width<480:
            raise ValueError('Use the original image dimensions.')
    return len(SPRITES)

def svg_to_bytes(svg_path):
    return bytes(renderShape(Path(svg_path).read_text()).to_py())

def build_game():
    mod=types.ModuleType('resvg_py')
    mod.svg_to_bytes=svg_to_bytes
    sys.modules['resvg_py']=mod
    runpy.run_path('tools/pack.py',run_name='__main__')
    sendProgress(88,'Linking PSP program')
    layout, block=convert((BUILD/'data.h').read_text())
    expected=json.loads(Path('layout.json').read_text())
    if layout!=expected:
        mismatches=[k for k,v in expected['defines'].items() if layout['defines'].get(k)!=v]
        raise ValueError('Incompatible Flash export. Check the version and export at 100% scale. '+', '.join(mismatches[:4]))
    with zipfile.ZipFile('engine.zip') as engine:
        sfo=engine.read('PARAM.SFO')
        prx=bytearray(engine.read('game.prx'))
    start=prx.index(SIGNATURE)
    if any(prx[start+16:start+len(block)]) or start+len(block)>len(prx):
        raise ValueError('Version mismatch. Reload the builder and try again.')
    prx[start:start+len(block)]=block
    icon=(BUILD/'icon.png').read_bytes()
    sections=[sfo,icon,b'',b'',b'',b'',prx,b'']
    offsets=[]
    body=bytearray()
    for section in sections:
        offsets.append(40+len(body))
        body.extend(section)
    pbp=struct.pack('<4s9I',b'\0PBP',0x10000,*offsets)+body
    (OUTPUT/'EBOOT.PBP').write_bytes(pbp)
    sendProgress(95,'Packaging and checking ZIP')
    with zipfile.ZipFile('Freezeria-PSP.zip','w',zipfile.ZIP_DEFLATED,compresslevel=3) as z:
        for name in ['EBOOT.PBP','shop.dat','intro.dat']:
            z.write(OUTPUT/name, 'PSP/GAME/Freezeria/'+name)
    with zipfile.ZipFile('Freezeria-PSP.zip') as z:
        if z.testzip() or not prx.startswith(b'\x7fELF') or b'MEMSIZE' in sfo:
            raise ValueError('The final package did not pass verification.')
