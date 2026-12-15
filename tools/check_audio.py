#!/usr/bin/env python3
"""Check rendered WAVs (the host simulator's): not silent, no clipping, no clicks. A click: a sample whose high-passed
value (second difference) stands far out of its neighbourhood (more than 6x the RMS of the 20 ms around it, and
loud enough to hear). Prints one line a file; exit 1 if any fails."""
import sys, numpy as np, soundfile as sf
bad = 0
for f in sys.argv[1:]:
    x, sr = sf.read(f)
    m = x.mean(axis=1) if x.ndim > 1 else x
    pk = np.abs(x).max()
    rms = np.sqrt((m ** 2).mean())
    hp = np.diff(m, 2)
    w = int(0.02 * sr)
    loc = np.sqrt(np.convolve(hp ** 2, np.ones(w) / w, 'same')) + 1e-9
    clicks = np.where((np.abs(hp) > 6 * loc) & (np.abs(hp) > 0.002))[0]
    clipped = int((np.abs(x) >= 0.999).sum())
    ok = pk > 0.003 and clipped == 0 and len(clicks) == 0
    bad += not ok
    print(f"{f}: {len(m) / sr:5.1f} s  peak {20 * np.log10(pk + 1e-12):6.1f} dBFS  rms {20 * np.log10(rms + 1e-12):6.1f} dB"
          f"  clipped {clipped}  clicks {len(clicks)}{' at %.3f s' % (clicks[0] / sr) if len(clicks) else ''}  {'OK' if ok else 'FAIL'}")
sys.exit(1 if bad else 0)
