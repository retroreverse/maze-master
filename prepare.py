"""Stage the inputs of the TTIMAZE.DLL (Maze Master of 1995-02-23, The Major BBS 6 DOS) build in obj/ and ref/.

The sources come from SRC/.  Compiler options are those of the Major BBS 6.2 SDK's MAKDLL.CFG, link options those of
its link step.  Every other input is a genuine vendor file that DOS reads from the build kit (K:, see dos.py).
"""
import subprocess
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ, REF = HERE / 'SRC', HERE / 'obj', HERE / 'ref'
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Maze Master/'
               'Maze Master unknown (1995-02-23) DOS.zip')
DLL, MSGFILE = 'TTIMAZE.DLL', 'TTIMAZE.MSG'
SHA = '8e267d76380f80e025eb089b9ed4e2813ae0228bbb317a61ac0584f6e29c4e47'
OBJECTS = ['TTIMAZE', 'MAZENTER']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-O -DTSC_C -DPHARLAP -K -c', '-O -Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-I.;K:\BBSV6\SRC;K:\BC31\INCLUDE;K:\RUN286\INC']
START = r'K:\RUN286\BC3\LIB\C0PHDLL'
LIBS = [r'K:\RUN286\BC3\LIB\PHAPI', r'K:\BBSV6\DLIB\GALIMP', r'K:\BBSV6\DLIB\GSBLIMP']


def member(name):
    """One file straight from the release archive (read only).  Python cannot unpack its method 1 (Shrunk); unzip can."""
    return subprocess.run(['unzip', '-p', str(ARCHIVE), name], check=True, stdout=subprocess.PIPE).stdout


def put(name, lines):
    (OBJ / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def main():
    """Fill ref/ and obj/: the original, sources with DOS line ends, the release's message file, batch files."""
    REF.mkdir(exist_ok=True)
    original = member(DLL)
    assert sha256(original).hexdigest() == SHA, 'not the 1995-02-23 DLL'
    (REF / DLL).write_bytes(original)
    (OBJ / MSGFILE).write_bytes(member(MSGFILE))         # BBSMSX makes the message numbers, TTIMAZE.H, of it
    for f in SRC.iterdir(): (OBJ / f.name).write_bytes(f.read_text('utf-8').replace('\n', '\r\n').encode('cp437'))
    put('CC.CFG', CFG)
    put('BUILD.LNK', [START + ' +'] + [o + ' +' for o in OBJECTS[:-1]] + [
        OBJECTS[-1], DLL, 'TTIMAZE.MAP', ' '.join(LIBS) + ' /Twd /s /n', 'TTIMAZE.DEF'])
    put('RUN.BAT', ['@echo off', r'path k:\bc31\bin', r'k:\bbsv6\bbsmsx TTIMAZE > MSX.LOG'] +
        [f'bcc +CC.CFG {o}.C > {o}.LOG' for o in OBJECTS] +
        ['tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done', 'echo ok > LINK.OK', ':done', 'exit'])
