"""List the code of a TTIMAZE.DLL by function, with data strings.  view.py DLL SEG [first last]   The activation check (the
function that reads the registration number) is never printed; its data words are reported only by offset."""
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(Path(__file__).resolve().parent), str(HERE)]
import nedis
from ne import NE

def functions(path, seg):
    rows = nedis.listing(path, seg); out = []; cur = []; far = 0; prev = ''
    for r in rows:
        if cur and (prev == 'retf' or (prev.startswith('dw') and not r[2].startswith('dw'))):
            if not r[2].startswith(('dw', 'db')) and r[0] > far: out.append(cur); cur = []
        cur.append(r); prev = r[2]
        m = re.match(r'j\w+ 0x([0-9a-f]+)$', prev)
        if m: far = max(far, int(m[1], 16))
    return out + [cur]

def secret(f): return any('BTURNO' in r[3].upper() for r in f)

def text(d, off):
    e = d.find(b'\0', off); s = d[off:e]
    if off and d[off - 1] and len(s) < 2: return ''
    return repr(s.decode('cp437')) if s and all(c in (9, 10, 13, 27) or 32 <= c < 127 for c in s) else ''

if __name__ == '__main__':
    dll, seg = sys.argv[1], int(sys.argv[2]); ne = NE(dll); fs = functions(dll, seg)
    a, b = (int(x) for x in sys.argv[3:5]) if len(sys.argv) > 4 else (0, len(fs) - 1)
    data = ne.segs[{2: 4, 3: 5}.get(seg, 4)]['data']
    for i, f in enumerate(fs[a:b + 1], a):
        print(f'---- {i} {f[0][0]:04x} n={len(f)}')
        if secret(f): print('   activation check: not shown'); continue
        for off, n, t, note in f:
            m = re.match(r'(mov \w\w|push|add \w\w|cmp \w\w),?\s?,?0x([0-9a-f]+)$', t); s = ''
            if m and int(m[2], 16) < len(data) and int(m[2], 16) > 0x40: s = text(data, int(m[2], 16))
            print(f'{off:04x} {t}' + (f'  ; {note}' if note else '') + (f'  {s}' if s else ''))
