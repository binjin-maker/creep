#!/usr/bin/env python3
"""Copies the Windows build into release/ as Gloam.ex_ and writes release/manifest.txt
(version, exe and music entries with size + CRC32) that the in-game updater reads."""
import os, re, shutil, zlib
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ver = re.search(r'#define GAME_VERSION "([^"]+)"', open(os.path.join(root, 'src/gloam.h')).read()).group(1)
rel = os.path.join(root, 'release')
os.makedirs(rel, exist_ok=True)
shutil.copyfile(os.path.join(root, 'build/Gloam.exe'), os.path.join(rel, 'Gloam.ex_'))
def entry(kind, path):
    data = open(os.path.join(rel, path), 'rb').read()
    return '%s %s %d %08x' % (kind, path, len(data), zlib.crc32(data) & 0xffffffff)
lines = ['version ' + ver, entry('exe', 'Gloam.ex_')]
for f in sorted(os.listdir(os.path.join(rel, 'music'))):
    if f.endswith('.ogg'):
        lines.append(entry('asset', 'music/' + f))
open(os.path.join(rel, 'manifest.txt'), 'w').write('\n'.join(lines) + '\n')
print('\n'.join(lines))
