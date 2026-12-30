"""view.py's listing, shortened: segment loads and prologues dropped, imported names in the operands, pushes on one line.
brief.py DLL SEG [first last]"""
import re, subprocess, sys
from pathlib import Path
out = subprocess.run([sys.executable, '-B', str(Path(__file__).with_name('view.py')), *sys.argv[1:]], capture_output=True, text=True).stdout
push = []
def flush():
    if push: print('     push ' + ' | '.join(push)); push.clear()
targets = set(re.findall(r'^\w{4} (?:j\w+|dw) 0x(\w+)', out, re.M))
for l in out.splitlines():
    m = re.match(r'(\w{4}) (.*?)(?:  ; (.*?))?(?:  (\'.*))?$', l)
    if l.startswith('----') or not m: flush(); print(l); continue
    a, t, note, s = m.groups()
    if a.lstrip('0') in targets: flush(); print(a + ':')
    if t in ('nop', 'push cs', 'push bp', 'mov bp,sp', 'pop ds', 'pop bp', 'mov es,ax', 'mov es,dx', 'mov ds,ax') or note and (note.endswith(' seg') or note == 'seg S4' or note == 'seg S5') and not t.startswith('push'): continue
    t = re.sub(r'(WORD|DWORD|BYTE) PTR ', lambda x: {'WORD': '', 'DWORD': 'D ', 'BYTE': 'B '}[x[1]], t)
    if note:
        if t.startswith('call'): t = 'call ' + note
        else: t = re.sub(r'(es:)?0x0(?=$|,)', note, t, count=1)
    if s: t += ' ' + s
    if t.startswith('push '): push.append(t[5:]); continue
    flush(); print('     ' + t)
flush()
