#!/usr/bin/env python3
"""Every creature's display played in the simulator (app/build/host; run base/tools/build.py app --host first):
OUTDIR/cNN.wav (midnight zone, x1, MASTER at the simulator's default). Then tools/check_audio.py OUTDIR/*.wav."""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..')
sys.path.insert(0, HERE)
import json
out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'work', 'audio'))
os.makedirs(out, exist_ok=True)
src = os.environ.get('DEEP_LIGHT_SCORES', os.path.expanduser('~/claude-apps/deep-light/out/scores.json'))
sc = {s['id']: s for s in json.load(open(src))['scores']}
info = json.load(open(os.path.join(HERE, 'creatures.json')))['creatures']
lines = ['wait 600']
for k, c in enumerate(info):
    lines += [f'wav c{k + 1:02d}.wav', f'key {k} down', 'wait 60', f'key {k} up', f'wait {sc[c["id"]]["length"] + 4000}', 'wavstop']
open(os.path.join(out, 'render.txt'), 'w').write('\n'.join(lines) + '\n')
subprocess.run([os.path.join(ROOT, 'app', 'build', 'host', 'big-screen-deep-light_host'), 'render.txt', '.'], cwd=out, check=True,
               capture_output=True)
print(len([f for f in os.listdir(out) if f.endswith('.wav')]), 'WAVs in', out)
