"""Stage a static site from an explicit allowlist. Never copy the export or build directory."""
import hashlib
import json
import shutil
import urllib.request
import zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
version = (root/'src/menu.h').read_text(encoding='utf-8').split('#define FREEZERIA_VERSION "')[1].split('"')[0]
if f'<span class="version">{version}</span>' not in (root/'web/index.html').read_text(encoding='utf-8'):
    raise ValueError('Website version must match the PSP menu')
out = root / 'dist'
deps = root / 'node_modules'
vendor = out / 'vendor'
vendor.mkdir(parents=True, exist_ok=True)
for filename in ('index.html', 'app.js', 'style.css', 'worker.js', 'engine.zip', 'layout.json','mark.svg'):
    shutil.copyfile(root/'web'/filename, out/filename)
py = deps / 'pyodide'
for name in ('pyodide.js', 'pyodide.asm.js','pyodide.asm.wasm','pyodide-lock.json','python_stdlib.zip'):
    shutil.copyfile(py/name, vendor/name)
lock=json.loads((py/'pyodide-lock.json').read_text())
for name in ('pillow','numpy'):
    spec=lock['packages'][name]
    wheel=spec['file_name']
    path=py/wheel
    if not path.exists():
        url='https://cdn.jsdelivr.net/pyodide/v0.29.3/full/'+wheel
        path.write_bytes(urllib.request.urlopen(url,timeout=120).read())
    if hashlib.sha256(path.read_bytes()).hexdigest()!=spec['sha256']:
        raise ValueError('Wheel checksum mismatch: '+wheel)
    shutil.copyfile(path,vendor/wheel)
for name in ('index.min.js','index_bg.wasm'):
    shutil.copyfile(deps/'@resvg/resvg-wasm'/name,vendor/name)
shutil.copyfile(deps/'mpg123-decoder/dist/mpg123-decoder.min.js',vendor/'mpg123-decoder.min.js')
with zipfile.ZipFile(out/'tools.zip','w',zipfile.ZIP_DEFLATED) as z:
    for name in 'browser catalog interface mixing motion pack poses rig scenes stations tables toppings training'.split():
        z.write(root/'tools'/(name+'.py'),'tools/'+name+'.py')
# Version dependencies from the worker out to the entry point. A returning
# browser must load the matching packer, C program and table layout together.
def version_links(page, dependencies):
    path = out / page
    source = path.read_text(encoding='utf-8')
    for name in dependencies:
        digest = hashlib.sha256((out/name).read_bytes()).hexdigest()[:16]
        ref = '"' + name + '"' if page.endswith('.html') else "'" + name + "'"
        if page == 'worker.js':
            ref = 'resource(' + ref + ')'
        if source.count(ref) != 1:
            raise ValueError(f'Missing reference to {name} in {page}')
        source = source.replace(ref, ref.replace(name, name + '?v=' + digest))
    path.write_text(source, encoding='utf-8', newline='\n')

version_links('worker.js', ['tools.zip','layout.json','engine.zip'])
version_links('app.js', ['worker.js'])
version_links('index.html', ['app.js','style.css'])
print('Ready to serve dist/')
