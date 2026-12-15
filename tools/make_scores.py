#!/usr/bin/env python3
"""BIG SCREEN DEEP LIGHT: the light scores (~/claude-apps/deep-light/out/scores.json, made by deep-light/score.py from
published research) and tools/creatures.json (the order on the keys and the info pages) -> app/scores.c, app/scores.h.
Each creature: its flashes (when, which of the 24 lights round the ring, colour, level, rise / hold / decay in ms), its
notes (a flash = a note: brighter = louder, bluer = higher, round the ring = up the D minor pentatonic), and its light
letters (tools/letters.py) with the time each appears."""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(HERE, '..')
sys.path.insert(0, HERE)
from letters import letters
SRC = os.environ.get('DEEP_LIGHT_SCORES', os.path.expanduser('~/claude-apps/deep-light/out/scores.json'))
KINDS = ['plankton', 'crust', 'jelly', 'fish', 'angler', 'octopus', 'squid', 'bobtail', 'vampire', 'machine']
HOWS = ['MEASURED', 'PARTLY MEASURED', 'ESTIMATED']
SCALE, ROOT_NOTE, N = [0, 3, 5, 7, 10], 62, 24

def pitch(nm, led):                      # deep-light/score.py's, to find which light a note belongs to
    base = 72 - (nm - 470) * 0.15
    step = int(round(led / N * 7))
    deg = int(round((base - ROOT_NOTE) / 12 * 5)) + step
    octv, k = divmod(deg, 5)
    return max(24, min(100, ROOT_NOTE + 12 * octv + SCALE[k]))

def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

def main():
    sc = {s['id']: s for s in json.load(open(SRC))['scores']}
    info = json.load(open(os.path.join(HERE, 'creatures.json')))['creatures']
    cols = []                            # the colours used, by wavelength
    for c in info:
        for f in sc[c['id']]['flashes']:
            if f['nm'] not in [x[0] for x in cols]:
                cols.append((f['nm'], f['rgb']))
    cols.sort()
    ci = {nm: i for i, (nm, _) in enumerate(cols)}
    out = ['/* SPDX-License-Identifier: MIT', ' * Copyright (C) 2026 Patrick Kellogg (aikellogg.com) */',
           '/* BIG SCREEN DEEP LIGHT: the creatures\' light scores, songs, letters and notes (tools/make_scores.py, from',
           ' * deep-light/out/scores.json and tools/creatures.json). Do not edit: run the tool. */',
           '#include "scores.h"', '']
    out.append('const uint8_t COL_RGB[NCOL][3] = {' + ', '.join('{%d, %d, %d}' % tuple(rgb) for _, rgb in cols) + '};')
    out.append('const uint16_t COL_NM[NCOL] = {' + ', '.join(str(nm) for nm, _ in cols) + '};')
    entries, total = [], 0
    for k, c in enumerate(info):
        s = sc[c['id']]
        fl = sorted(s['flashes'], key=lambda f: f['t'])
        out.append(f'static const flash_t FL{k}[{len(fl)}] = {{')
        rows = []
        for f in fl:
            assert f['t'] < 65536 and f['hold'] < 65536 and f['decay'] < 65536
            rows.append('{%d,%d,%d,%d,%d,%d,%d}' % (f['t'], f['rise'], f['hold'], f['decay'], f['led'], ci[f['nm']],
                                                   max(1, min(255, round(255 * f['level'])))))
        out += ['    ' + ','.join(rows[i:i + 6]) + ',' for i in range(0, len(rows), 6)] + ['};']
        notes = sorted(s['notes'], key=lambda n: n['t'])
        nrows = []
        for n in notes:
            led = next((f['led'] for f in fl if f['t'] == n['t'] and pitch(f['nm'], f['led']) == n['p']), 0)
            nrows.append('{%d,%d,%d,%d,%d}' % (n['t'], min(n['d'], 65535), n['p'], n['v'], led))
        out.append(f'static const note_t NO{k}[{len(notes)}] = {{')
        out += ['    ' + ','.join(nrows[i:i + 8]) + ',' for i in range(0, len(nrows), 8)] + ['};']
        L = letters(fl)
        out.append(f'static const char LE{k}[] = {cstr("".join(ch for _, ch in L))};')
        out.append(f'static const uint16_t LT{k}[{len(L)}] = {{' + ','.join(str(t) for t, _ in L) + '};')
        main_col = max(set(f['nm'] for f in fl), key=lambda nm: sum(f['level'] for f in fl if f['nm'] == nm))
        if c['id'] == 'giant-squid':     # its own colour is the lure's blue (the far red is the camera's)
            main_col = 470
        assert s['length'] < 65536
        entries.append('    {FL%d, NO%d, LE%d, LT%d, %d, %d, %d, %d, %d, %d, %d, %s, %s, %s, %s, %s, %s}' % (
            k, k, k, k, len(fl), len(notes), len(L), s['length'], KINDS.index(c['kind']), HOWS.index(c['how']),
            ci[main_col], cstr(c['short']), cstr(c['latin']), cstr(c['light']), cstr(c['where']), cstr(c['howlong']),
            cstr(c['source'])))
        total += len(fl) * 12 + len(notes) * 8 + len(L) * 3
    out.append(f'const creature_t CRE[NCRE] = {{\n' + ',\n'.join(entries) + '\n};')
    open(os.path.join(ROOT, 'app', 'scores.c'), 'w').write('\n'.join(out) + '\n')
    h = f'''/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Patrick Kellogg (aikellogg.com) */
/* BIG SCREEN DEEP LIGHT: the creatures (scores.c, tools/make_scores.py), in key order. */
#pragma once
#include <stdint.h>
#define NCRE {len(info)}u                       /* creatures, one a key from the lowest */
#define NCOL {len(cols)}u                        /* the colours they glow in */
#define NLED 24u                        /* lights round the ring */
enum {{ {', '.join('K_' + k.upper() for k in KINDS)}, NKIND }};
enum {{ HOW_MEASURED, HOW_PARTLY, HOW_ESTIMATED }};
typedef struct {{ uint16_t t, rise, hold, decay; uint8_t led, col, level; }} flash_t;     /* ms; level 1..255 */
typedef struct {{ uint16_t t, d; uint8_t p, v, led; }} note_t;                            /* ms; MIDI note, velocity */
typedef struct {{
    const flash_t *fl;
    const note_t *no;
    const char *let;                    /* the light letters: i a O U X, spaces, / */
    const uint16_t *let_t;              /* when each appears (ms) */
    uint16_t nfl, nno, nlet, len;       /* len: the whole display, ms */
    uint8_t kind, how, col;             /* K_*, HOW_*, its own colour (COL_RGB) */
    const char *name, *latin, *light, *where, *howlong, *source;
}} creature_t;
extern const creature_t CRE[NCRE];
extern const uint8_t COL_RGB[NCOL][3];
extern const uint16_t COL_NM[NCOL];
'''
    open(os.path.join(ROOT, 'app', 'scores.h'), 'w').write(h)
    print(len(info), 'creatures,', len(cols), 'colours, about', total // 1024, 'KB of scores')

if __name__ == '__main__':
    main()
