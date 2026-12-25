"""Build the asset-free PSP program and SFO used by the browser packer."""
import json
import os
import subprocess as sp
import zipfile
from pathlib import Path

from tables import SIGNATURE, TEXT

ROOT = Path(__file__).resolve().parent.parent
os.chdir(ROOT)
psp = Path(os.environ['PSPDEV']).resolve()
os.environ['PATH'] = str(psp/'bin') + os.pathsep + os.environ['PATH']
lib = (psp/'psp/sdk/lib').as_posix()
build = Path('build')
build.mkdir(exist_ok=True)
layout = json.loads(Path('web/layout.json').read_text())
fields = []
checks = []
bind = []
defines = [f'#define {k} {v}' for k,v in layout['defines'].items()]
for kind, key, shape, offset in layout['arrays']:
    dims = ''.join(f'[{n}]' for n in shape)
    fields.append(f'    {kind} table_{key}{dims} __attribute__((aligned(4)));')
    checks.append(f'_Static_assert(__builtin_offsetof(struct WebTables,table_{key})=={offset},"{key}");')
    defines.append(f'#define {key} (webData.table_{key})')
    if key in TEXT:
        for name in TEXT[key]:
            access = key + '[i]' + ('.' + name if name else '')
            bind.append(f'    for(int i=0;i<{shape[0]};i++) {access}=webData.pool+(uintptr_t){access};')
(build/'data.h').write_text('\n'.join([
    '#define WEB_TABLES 1',
    'struct WebTables { char signature[16]; uint32_t size;',
    *fields, '    char pool[32768];', '};',
    f'_Static_assert(__builtin_offsetof(struct WebTables,pool)=={layout["pool"]},"pool");',
    'struct WebTables webData={.signature={'+','.join(map(str,SIGNATURE))+'}};',
    *checks, *defines, '#define DATA_SIZE (webData.size)',
    'static void bindWebTables(void){',
    '    __asm__ volatile("" : "+m"(webData));',
    *bind, '}','']))
(build/'linkfile.prx').write_text(Path(lib+'/linkfile.prx').read_text().replace('*(.lib.ent)','KEEP(*(.lib.ent))'))
def run(*args):
    sp.run(args, check=True)
run('psp-gcc','-std=gnu11','-G0','-O2','-Wall','-Wextra','-Wno-unused-parameter',
    '-D__PSP__','-D_PSP_FW_VERSION=600','-ffunction-sections','-fdata-sections',
    '-Ibuild','-I'+lib+'/../include','-c','src/main.c','-o','build/game.o')
run('psp-gcc','-G0','-L'+lib,'-specs='+lib+'/prxspecs',
    '-Wl,-q,-Tbuild/linkfile.prx,--gc-sections,-zmax-page-size=128,-Map=build/game.map',
    'build/game.o',lib+'/prxexports.o','-Wl,--start-group','-lpspaudio','-lpsppower',
    '-lpspdebug','-lpspdisplay','-lpspge','-lpspctrl','-lpspsdk','-lm',
    '-Wl,--end-group','-o','build/game.elf')
run('psp-size','build/game.elf')
run('psp-fixup-imports','build/game.elf')
run('psp-prxgen','build/game.elf','build/game.prx')
run('mksfoex',"Papa's Freezeria",'build/PARAM.SFO')
prx = (build/'game.prx').read_bytes()
at = prx.index(SIGNATURE)
assert prx.count(SIGNATURE)==1
assert not any(prx[at+16:at+layout['pool']+32768])
assert b'MEMSIZE' not in (build/'PARAM.SFO').read_bytes()
with zipfile.ZipFile('web/engine.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    for filename in ('game.prx','PARAM.SFO'):
        info=zipfile.ZipInfo(filename)
        z.writestr(info,(build/filename).read_bytes(),compress_type=zipfile.ZIP_DEFLATED)
print('Verified blank runtime. Game tables and icon are supplied by the visitor.')
