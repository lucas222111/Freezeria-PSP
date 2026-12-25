"""Pack the full, untrimmed Flash blending loops at half resolution."""
from PIL import Image
import numpy as np


def pack_mixing(declare, sprite):
    mixes = [4882, 4948, 4834, 4810, 4787, 4751, 4852, 4912]
    syrups = [2021, 2072, 2038, 2004, 2075, 2055]
    pixels = bytearray()
    palette = []
    frames = []
    first = []
    for symbol in mixes + syrups:
        if symbol in syrups:
            first.append(len(frames))
        count = 5 if symbol in mixes else 1 if symbol == 2075 else 16
        for frame in range(1, count + 1):
            im = sprite(symbol, frame, False)
            assert im.size == (200, 200), (symbol, frame, im.size)
            tile = im.resize((100, 100), Image.Resampling.LANCZOS)
            indexed = tile.quantize(256, Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
            indices = np.asarray(indexed).ravel()
            colors = np.zeros(256, np.uint32)
            colors[indices] = np.array(indexed.convert('RGBA')).view('<u4').ravel()
            frames.append((len(pixels), len(palette)))
            palette.extend(colors[:int(indices.max()) + 1])
            # Length/index pairs. Runs can span rows, but never cross frames.
            ends = np.flatnonzero(indices[1:] != indices[:-1]) + 1
            start = 0
            for end in [*ends.tolist(), len(indices)]:
                while start < end:
                    n = min(255, end - start)
                    pixels.extend((n, indices[start]))
                    start += n
    first.append(len(frames))
    frames.append((len(pixels), len(palette)))
    declare('static const unsigned char syrupFirst[] = {' + ','.join(map(str, first)) + '};')
    declare('static const unsigned mixFrames[][2] = {')
    for offset, base in frames:
        declare('{%d,%d},' % (offset, base))
    declare('};')
    for name, data in [('Color mixPalette', palette), ('unsigned char mixRuns', pixels)]:
        declare('static const ' + name + '[] = {')
        for i in range(0, len(data), 64):
            declare(','.join(map(str, data[i:i+64])) + ',')
        declare('};')
    print('Mixing frames:', len(frames)-1, 'bytes:', len(pixels)+4*len(palette))
