#!/usr/bin/env python3
"""The screen for every creature, 1.8 s into its display, and the pages, the list, the credits, the quiz and the deep
sea, from the simulator (app/build/host): OUTDIR/kNN.png ... and OUTDIR/sheet.png (all of them, to look at)."""
import os, subprocess, sys
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..')
out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'work', 'shots'))
os.makedirs(out, exist_ok=True)
L = ['wait 700']
for k in range(19):
    L += [f'key {k} down', 'wait 40', f'key {k} up', 'wait 1800', f'shot k{k + 1:02d}.png']
L += ['key 5 down', 'wait 40', 'key 5 up', 'wait 600', 'turn SELECT 1', 'wait 300', 'shot page_means.png',
      'turn SELECT 2', 'wait 300', 'shot page_how.png', 'turn SELECT -3', 'tap HOME', 'wait 300', 'shot list.png',
      'tap HOME', 'wait 300', 'shot credits.png', 'tap HOME', 'tap GLO', 'wait 1500', 'shot quiz.png', 'tap GLO',
      'tap PLAY', 'wait 16000', 'shot deep.png', 'tap PLAY', 'wait 500']
open(os.path.join(out, 'shots.txt'), 'w').write('\n'.join(L) + '\n')
subprocess.run([os.path.join(ROOT, 'app', 'build', 'host', 'big-screen-deep-light_host'), 'shots.txt', '.'], cwd=out, check=True,
               capture_output=True)
names = [f'k{k:02d}' for k in range(1, 20)] + ['page_means', 'page_how', 'list', 'credits', 'quiz', 'deep']
sheet = Image.new('RGB', (6 * 245, 5 * 245), (255, 255, 255))
for i, n in enumerate(names):
    sheet.paste(Image.open(os.path.join(out, n + '.png')).convert('RGB'), ((i % 6) * 245, (i // 6) * 245))
sheet.save(os.path.join(out, 'sheet.png'))
print(len(names), 'screens and sheet.png in', out)
