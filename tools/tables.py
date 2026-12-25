"""Serialize the packer's declarative C tables for a little-endian, 32-bit PSP.
Never evaluate the export as code. Only known table shapes are accepted.
"""
import json
import math
import re
import struct
from pathlib import Path
import numpy as np

SIGNATURE = b"FreezeriaTables1"
TEXT = dict(recipes=['name'], upgrades=['name','effect'], decor=['name','effect'],
            badges=['name','desc'], ranks=[''], lessons=[''])
RESERVE = {'mixPalette': 32768, 'mixRuns': 660000, 'part': 3000}
WIDTH = {'Recipe': 18, 'Image': 3, 'Sound': 2, 'placements': 7, 'part': 3, 'smoke': 3, 'toppingSpec': 4}
DTYPE = {'unsigned char':'u1','short':'<i2','unsigned short':'<u2','Color':'<u4','unsigned':'<u4'}

def literals(text):
    return json.loads(re.sub(r',\s*\]',']',text.replace('{','[').replace('}',']')))

def convert(header):
    defines = dict(re.findall(r'^#define (\w+) (\d+)$',header,re.M))
    size = int(defines.pop('DATA_SIZE'))
    if not 0 < size < 16.80*1024*1024:
        raise ValueError('Unexpected shop.dat size')
    arrays = []
    strings = bytearray(b'\0')
    def pointer(value):
        if not isinstance(value,str) or '\0' in value:
            raise ValueError('Invalid game text')
        pos = len(strings)
        strings.extend(value.encode()+b'\0')
        return pos
    block = bytearray(SIGNATURE + struct.pack('<I',size))
    for decl in header.split('static const ')[1:]:
        label, values = decl.split('=',1)
        values = values.split('};',1)[0]+'}'
        kind, key, dims = re.fullmatch(r'(.+?)\s+(\w+)((?:\[\d*\])+)',label.strip()).groups()
        if key in TEXT:
            rows = literals(values)
            numbers = []
            for row in rows:
                if key in ('ranks','lessons'):
                    numbers.append(pointer(row))
                    continue
                if key=='recipes':
                    if len(row)!=9 or len(row[6])>4 or len(row[8])>6:
                        raise ValueError('Incompatible recipe')
                    row=row[:6]+row[6]+[0]*(4-len(row[6]))+[row[7]]+row[8]+[0]*(6-len(row[8]))
                for j in range(len(TEXT[key])):
                    row[j]=pointer(row[j])
                numbers.extend(row)
            data=np.asarray(numbers,dtype='<i4')
            width=len(numbers)//len(rows)
            if kind=='char *const':
                kind='const char *'
        else:
            width=WIDTH.get(key,WIDTH.get(kind,1))
            dtype = {'placements':'<i2','part':'<i2','smoke':'<i2','toppingSpec':'u1'}.get(key,DTYPE.get(kind,'<i4'))
            if key in ('morning','smoke'):
                rows = literals(values)
                n = 21 if key=='morning' else 7
                fill = 0 if key=='morning' else [0,0,0]
                values = json.dumps([r+[fill]*(n-len(r)) for r in rows]).replace('[','{').replace(']','}')
            flat=values.translate(str.maketrans('','','{} \t\r\n')).strip(',')
            if not re.fullmatch(r'[-0-9,]+',flat):
                raise ValueError('Invalid numeric initializer for '+key)
            data=np.fromstring(flat.replace(',,',','),sep=',',dtype=dtype)
        shape=re.findall(r'\[(\d*)\]',dims)
        stride=math.prod(map(int,shape[1:]))*width
        count, rem=divmod(len(data),stride)
        maximum=RESERVE.get(key, count)
        if rem or count>maximum or (shape[0] and count!=int(shape[0])):
            raise ValueError(f'Incompatible export in {key} ({len(data)} values, stride {stride})')
        shape[0]=str(maximum)
        arrays.append([kind,key,list(map(int,shape)),len(block)])
        block.extend(data.tobytes())
        block.extend(bytes((maximum-count)*stride*data.itemsize))
        block.extend(bytes(-len(block)%4))
    if len(strings)>32768 or len(arrays)!=44:
        raise ValueError(f'Unsupported layout with {len(arrays)} tables, {len(strings)} text bytes')
    layout=dict(defines=defines, arrays=arrays, pool=len(block))
    block.extend(strings)
    block.extend(bytes(32768-len(strings)))
    return layout,block

if __name__=='__main__':
    import sys
    layout,block=convert(Path(sys.argv[1]).read_text())
    print(len(block),[(k,d) for _,k,d,_ in layout['arrays']])
    Path('build/layout.json').write_text(json.dumps(layout,indent=1))
