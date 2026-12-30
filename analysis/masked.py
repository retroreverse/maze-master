"""The activation check of ref/TTIMAZE.DLL by shape only: every number that is not a stack slot or an address becomes #."""
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(Path(__file__).resolve().parent), str(HERE)]
import view
for f in view.functions(sys.argv[1] if len(sys.argv) > 1 else HERE / 'ref/TTIMAZE.DLL', 3):
    if view.secret(f):
        for a, n, t, note in f:
            name, _, ops = t.partition(' ')
            ops = ','.join(p if '[' in p or name.startswith('j') or not re.search(r'0x', p) else '#' for p in ops.split(','))
            print(f'{a:04x} {name} {ops}' + (f'  ; {note}' if note else ''))
