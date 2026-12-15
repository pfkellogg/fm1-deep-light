"""cpu.py: BIG SCREEN DEEP LIGHT's processor cost in Joakim Eriksson's FM-1 emulator (FM1_STRICT: real cycles), as
BIG SCREEN BIRDS OF THE WORLD's tools/cpu.py: four creatures at once over USB MIDI (a note plays the creature of that
key: note 53 + key; channels 1-4 each a player), the busiest ones (the Humboldt squid, the glowing-sucker octopus, the
plankton, the Atolla jelly), in the abyss (the longest reverb, the echo on); the clock lowered until the sound breaks
up. Prints the lowest clock that keeps up."""
import os, re, subprocess, tempfile
EMU = os.path.expanduser('~/claude-apps/ref/fm1-emu/target/release/fm1-live')
FW = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'app', 'build', 'big-screen-deep-light.fwsc')
import sys
KEYS = [int(a) for a in sys.argv[1:] if a.isdigit()] or ([12] if 'one' in sys.argv else [12, 9, 0, 5])   # keys given, or humboldt alone ('one'), or the busiest four
def run(mhz, ms):
    sends = [f'{3000 + 20 * i}:9{i:X}{53 + k:02X}64' for i, k in enumerate(KEYS)]
    with tempfile.TemporaryDirectory() as tmp:
        env = dict(os.environ, FM1_STRICT='1', FM1_NO_PLAY='1', FM1_USB_SEND=';'.join(sends), FM1_USB_WAV=f'{tmp}/u.raw',
                   FM1_BENCH_KEYS='500:e1:+1')      # ALGORITHM one click: midnight zone -> abyss
        r = subprocess.run([EMU, '--fwsc', FW, '--mhz', str(mhz), '--usb', '--shot', str(ms)], env=env, capture_output=True,
                           text=True, timeout=1200, cwd=tmp)
        m = re.search(r'starved: (\d+)', r.stdout)
        return int(m[1]) if m else None
def held(mhz):
    a, b = run(mhz, 3600), run(mhz, 9000)
    return None if a is None or b is None else b - a
h = held(240)
print(f'{len(KEYS)} creature(s), 240 MHz: breakups while playing {h}', flush=True)
lo, hi = 20, 240
if h is not None and h < 3:
    while hi - lo > 6:
        mid = (lo + hi) // 2
        h = held(mid)
        hi, lo = (mid, lo) if h is not None and h < 3 else (hi, mid)
    print(f'keeps up from {hi} MHz = {round(100 * hi / 240)}% of the FM-1')
